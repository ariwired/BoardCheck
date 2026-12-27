/// @file
/// boardcheck-calibrate: measures a Linux board and writes its config. Runs ON THE BOARD, once.
///
///   ./boardcheck-calibrate "Raspberry Pi 4 (4 GB)"
///   ./boardcheck-calibrate --check raspberry-pi-4-4-gb.yaml MODEL.onnx ...
///
/// The second form compares the config's prediction with the real time of your own models.
///
/// The calibration:
/// 1. Runs random networks and times each operation.
/// 2. Fits one time predictor per kind of operation.
/// 3. Runs other networks, left out of the fit, and measures how far the prediction misses.
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "calibrate/measurement.hpp"
#include "calibrate/synthetic_network.hpp"
#include "core/board.hpp"
#include "onnx/onnx_session.hpp"

namespace {

using namespace boardcheck;

constexpr std::uint32_t RANDOM_SEED = 2026;
/// With 30 training networks, Lasso is already close to its best (Li et al., 2024).
constexpr int TRAINING_NETWORKS = 40;
constexpr int INTERVAL_NETWORKS = 30;
/// High on purpose: real models stray a little from the random networks, and the conformal
/// interval's guarantee only holds for cases similar to those of the calibration.
constexpr double CONFIDENCE = 0.95;
constexpr std::int64_t FIXED_SIZE = 0;            ///< The random networks have no variable size.
constexpr std::int64_t DEFAULT_IMAGE_SIZE = 224;  ///< Only for models of variable size.

struct TrainingData {
    std::map<KernelType, std::vector<Sample>> samples;
    std::vector<double> overheadSeconds;
};

/// Treats subnormal numbers as zero, so that a random weight does not slow the measurement.
Ort::SessionOptions ignoringSubnormals(Ort::SessionOptions options) {
    options.AddConfigEntry("session.set_denormal_as_zero", "1");
    return options;
}

ModelDescription describeNetwork(const Ort::Env& environment, const Ort::Model& network) {
    Ort::Session session(environment, network, describingOptions());
    return describeSession(session, FIXED_SIZE);
}

std::vector<ProfiledLayer> profileNetwork(const Ort::Env& environment, const Ort::Model& network) {
    Ort::Session session(environment, network, ignoringSubnormals(profilingOptions()));
    repeatRuns(session, readInputs(session, FIXED_SIZE));
    return takeProfile(session);
}

/// The total time is measured without the profiler, which delays every operation and weighs on
/// small networks.
double measureTotalSeconds(const Ort::Env& environment, const Ort::Model& network) {
    Ort::Session session(environment, network, ignoringSubnormals(cpuSessionOptions()));
    return median(repeatRuns(session, readInputs(session, FIXED_SIZE)));
}

/// Skips operations timed as zero, because ONNX Runtime's clock counts whole microseconds.
TrainingData measureOperations(const Ort::Env& environment, std::mt19937& random) {
    TrainingData data;
    for (int index = 0; index < TRAINING_NETWORKS; ++index) {
        std::cout << "\rMedindo operações: rede " << index + 1 << " de " << TRAINING_NETWORKS
                  << std::flush;
        const Ort::Model network = randomNetwork(random);
        const std::vector<Layer> layers = describeNetwork(environment, network).layers;
        const std::vector<ProfiledLayer> profile = profileNetwork(environment, network);
        double operationsTotal = 0;
        for (std::size_t position = 0; position < layers.size(); ++position) {
            const double seconds = median(profile.at(position).seconds);
            operationsTotal += seconds;
            const bool isTooFastToMeasure = seconds == 0;
            if (isTooFastToMeasure) continue;
            const Layer& layer = layers[position];
            data.samples[layer.kernel].push_back({layerFeatures(layer), seconds});
        }
        data.overheadSeconds.push_back(measureTotalSeconds(environment, network) - operationsTotal);
    }
    std::cout << '\n';
    return data;
}

CalibratedSpeed fitSpeed(const TrainingData& data) {
    CalibratedSpeed speed;
    speed.overheadSeconds = std::max(0.0, median(data.overheadSeconds));
    for (const KernelType type : ALL_KERNEL_TYPES) {
        const auto samples = data.samples.find(type);
        speed.secondsPerFeature[type] = samples == data.samples.end()
                                            ? std::vector<double>(FEATURE_KEYS.size(), 0.0)
                                            : fitNonNegativeLasso(samples->second);
    }
    return speed;
}

/// Prediction error on new networks, as the ratio between the real and the predicted time.
std::vector<double> measureErrors(const Ort::Env& environment, std::mt19937& random,
                                  const CalibratedSpeed& speed) {
    std::vector<double> errors;
    for (int index = 0; index < INTERVAL_NETWORKS; ++index) {
        std::cout << "\rConferindo a previsão: rede " << index + 1 << " de " << INTERVAL_NETWORKS
                  << std::flush;
        const Ort::Model network = randomNetwork(random);
        const double expected =
            speed.estimate(describeNetwork(environment, network)).expectedSeconds;
        const double measured = measureTotalSeconds(environment, network);
        errors.push_back(std::abs(std::log(measured / expected)));
    }
    std::cout << '\n';
    return errors;
}

std::map<std::string, int> readMemoryMb() {
    std::ifstream file("/proc/meminfo");
    std::map<std::string, int> memory;
    for (std::string line; std::getline(file, line);) {
        std::istringstream fields(line);
        std::string name;
        long kilobytes = 0;
        fields >> name >> kilobytes;
        memory[name] = static_cast<int>(kilobytes / 1024);
    }
    return memory;
}

/// Boards with two kinds of core may run the model on either, so the simpler one is used.
/// EMULATED_CPUS is in that order.
std::string detectCpu() {
    std::ifstream file("/proc/cpuinfo");
    std::vector<int> parts;
    for (std::string line; std::getline(file, line);) {
        if (line.starts_with("CPU part")) {
            parts.push_back(std::stoi(line.substr(line.find(':') + 1), nullptr, 16));
        }
    }
    for (const EmulatedCpu& cpu : EMULATED_CPUS) {
        if (std::ranges::find(parts, cpu.part) != parts.end()) return cpu.name;
    }
    std::cout
        << "O QEMU não imita este processador. Usei cortex-a53, o mais comum entre os\n"
           "simples: o que roda nele roda nos mais novos. A velocidade medida continua valendo.\n";
    return "cortex-a53";
}

std::string today() {
    const std::time_t now = std::time(nullptr);
    char text[11];
    std::strftime(text, sizeof text, "%Y-%m-%d", std::localtime(&now));
    return text;
}

void calibrate(const std::string& boardName) {
    const auto memory = readMemoryMb();
    const Ort::Env environment(ORT_LOGGING_LEVEL_ERROR, "boardcheck");
    std::mt19937 random(RANDOM_SEED);

    CalibratedSpeed speed = fitSpeed(measureOperations(environment, random));
    const std::vector<double> errors = measureErrors(environment, random, speed);
    speed.confidence = CONFIDENCE;
    speed.intervalFactor = std::exp(conformalQuantile(errors, CONFIDENCE).value());
    speed.intervalNetworks = INTERVAL_NETWORKS;
    speed.source = "boardcheck-calibrate na própria placa em " + today() + ", ONNX Runtime " +
                   Ort::GetVersionString();

    const int totalMb = memory.at("MemTotal:");
    const int inUseMb = totalMb - memory.at("MemAvailable:");
    const Board board{boardName, LinuxSpec{detectCpu(), {totalMb}, inUseMb}, speed};
    const std::string fileName = boardFileName(boardName);
    std::ofstream(fileName) << writeBoard(board);

    std::cout << "Em " << std::lround(CONFIDENCE * 100)
              << "% das redes de teste, o tempo real e o previsto diferem em até "
              << std::setprecision(3) << speed.intervalFactor << " vezes.\n"
              << "Config gravada em " << fileName << '\n';
}

/// Compares the config's prediction with the time measured on real models.
void check(const std::string& configPath, const std::vector<std::string>& modelPaths) {
    std::ifstream file(configPath);
    std::ostringstream config;
    config << file.rdbuf();
    const Board board = parseBoard(config.str());
    if (!board.speed) throw std::runtime_error("a config não tem medições de velocidade");

    const Ort::Env environment(ORT_LOGGING_LEVEL_ERROR, "boardcheck");
    std::cout << std::fixed << std::setprecision(1);
    for (const std::string& path : modelPaths) {
        Ort::Session describing(environment, path.c_str(), describingOptions());
        const TimeEstimate estimate =
            estimateTime(*board.speed, describeSession(describing, DEFAULT_IMAGE_SIZE));
        Ort::Session session(environment, path.c_str(), cpuSessionOptions());
        const double measured =
            median(repeatRuns(session, readInputs(session, DEFAULT_IMAGE_SIZE)));

        const bool isInside =
            estimate.fastestSeconds <= measured && measured <= estimate.slowestSeconds;
        std::cout << std::filesystem::path(path).stem().string() << ": medido " << measured * 1e3
                  << " ms, previsto " << estimate.expectedSeconds * 1e3 << " ms (de "
                  << estimate.fastestSeconds * 1e3 << " a " << estimate.slowestSeconds * 1e3 << ") "
                  << (isInside ? "dentro" : "FORA") << " da faixa" << std::endl;
    }
}

int runCommand(const std::vector<std::string>& arguments) {
    if (arguments.size() == 1 && !arguments[0].starts_with("-")) {
        calibrate(arguments[0]);
        return 0;
    }
    if (arguments.size() >= 3 && arguments[0] == "--check") {
        check(arguments[1], {arguments.begin() + 2, arguments.end()});
        return 0;
    }
    std::cerr << "Uso: boardcheck-calibrate \"Nome da placa\"\n"
                 "     boardcheck-calibrate --check CONFIG.yaml MODELO.onnx ...\n";
    return 2;
}

}

int main(int count, char** arguments) {
    try {
        return runCommand({arguments + 1, arguments + count});
    } catch (const std::exception& error) {
        std::cerr << "\nNão consegui terminar: " << error.what() << '\n';
        return 1;
    }
}

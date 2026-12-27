/// @file
/// boardcheck-probe: runs an ONNX model and reports what it saw.
///
/// The same code is compiled for the PC and for ARM64. It is separate from the window so that a
/// broken model crashes only the probe, and not the whole BoardCheck. On Windows, the entry point
/// is wmain, which receives paths with accents undamaged.
///
///   boardcheck-probe describe MODEL IMAGE_SIDE          -> layers, as JSON
///   boardcheck-probe run      MODEL IMAGE_SIDE FILE     -> memory, as JSON; answers, in FILE
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include "onnx/onnx_session.hpp"

#ifdef _WIN32
#include <windows.h>

#include <psapi.h>
#endif

namespace {

using namespace boardcheck;

constexpr std::uint32_t SAMPLE_COUNT = 3;

/// Reads /proc on Linux because getrusage inherits the peak of whoever opened this program.
double peakMemoryMb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof counters);
    return static_cast<double>(counters.PeakWorkingSetSize) / (1024.0 * 1024.0);
#else
    std::ifstream status("/proc/self/status");
    for (std::string field; status >> field;) {
        double kilobytes = 0;
        if (field == "VmHWM:" && status >> kilobytes) return kilobytes / 1024.0;
    }
    throw std::runtime_error("The system did not report the memory used.");
#endif
}

/// The processor's code (0xD08 is Cortex-A72), to confirm which CPU QEMU imitated.
int cpuPart() {
#if defined(__aarch64__) && defined(__linux__)
    std::uint64_t identification = 0;
    asm("mrs %0, MIDR_EL1" : "=r"(identification));
    return static_cast<int>((identification >> 4) & 0xFFF);
#else
    return 0;
#endif
}

template <typename Number>
void writeAsDouble(std::ofstream& file, const Ort::Value& value) {
    const std::size_t count = value.GetTensorTypeAndShapeInfo().GetElementCount();
    const Number* numbers = value.GetTensorData<Number>();
    for (std::size_t i = 0; i < count; ++i) {
        const double number = static_cast<double>(numbers[i]);
        file.write(reinterpret_cast<const char*>(&number), sizeof number);
    }
}

/// Returns how many values it wrote. Outputs of unusual types stay out of the comparison.
std::size_t writeOutput(std::ofstream& file, const Ort::Value& value) {
    if (!value.IsTensor()) return 0;
    const auto information = value.GetTensorTypeAndShapeInfo();
    switch (information.GetElementType()) {
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT: writeAsDouble<float>(file, value); break;
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE: writeAsDouble<double>(file, value); break;
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_UINT8: writeAsDouble<std::uint8_t>(file, value); break;
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT8: writeAsDouble<std::int8_t>(file, value); break;
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32: writeAsDouble<std::int32_t>(file, value); break;
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64: writeAsDouble<std::int64_t>(file, value); break;
        default: return 0;
    }
    return information.GetElementCount();
}

nlohmann::json describe(const Ort::Env& environment, const std::filesystem::path& model,
                        std::int64_t imageSize) {
    Ort::Session session(environment, model.c_str(), describingOptions());
    const std::vector<ModelInput> inputs = readInputs(session, imageSize);
    run(session, inputs, randomValues(inputs, 0));

    nlohmann::json description = {{"inputs", nlohmann::json::array()},
                                  {"layers", nlohmann::json::array()}};
    for (const ModelInput& input : inputs) description["inputs"].push_back(input.shape);
    for (const ProfiledLayer& layer : takeProfile(session)) {
        description["layers"].push_back(layer.description);
    }
    return description;
}

/// Counts only the memory that the model added. What was already loaded depends on the PC (drivers,
/// system libraries), and not on the model.
nlohmann::json measure(const Ort::Env& environment, const std::filesystem::path& model,
                       std::int64_t imageSize, const std::filesystem::path& outputPath) {
    const double memoryBeforeModelMb = peakMemoryMb();
    Ort::Session session(environment, model.c_str(), cpuSessionOptions());
    const std::vector<ModelInput> inputs = readInputs(session, imageSize);

    std::ofstream file(outputPath, std::ios::binary);
    nlohmann::json outputSizes = nlohmann::json::array();
    for (std::uint32_t sample = 0; sample < SAMPLE_COUNT; ++sample) {
        for (const Ort::Value& output : run(session, inputs, randomValues(inputs, sample))) {
            outputSizes.push_back(writeOutput(file, output));
        }
    }
    return {{"model_memory_mb", peakMemoryMb() - memoryBeforeModelMb},
            {"cpu_part", cpuPart()},
            {"output_sizes", outputSizes}};
}

int runCommand(const std::vector<std::filesystem::path>& arguments) {
    if (arguments.size() < 4) {
        std::cerr << "Usage: boardcheck-probe describe MODEL IMAGE_SIDE\n"
                     "       boardcheck-probe run MODEL IMAGE_SIDE OUTPUT_FILE\n";
        return 2;
    }
    const std::filesystem::path& model = arguments[2];
    const std::int64_t imageSize = std::stoll(arguments[3].string());
    const Ort::Env environment(ORT_LOGGING_LEVEL_ERROR, "boardcheck");
    if (arguments[1] == "describe") {
        std::cout << describe(environment, model, imageSize).dump();
    } else {
        std::cout << measure(environment, model, imageSize, arguments.at(4)).dump();
    }
    return 0;
}

}

#ifdef _WIN32
int wmain(int count, wchar_t** arguments) {
#else
int main(int count, char** arguments) {
#endif
    try {
        return runCommand({arguments, arguments + count});
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

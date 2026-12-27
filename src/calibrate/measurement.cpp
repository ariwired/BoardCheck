#include "calibrate/measurement.hpp"

#include <chrono>

namespace boardcheck {

namespace {

constexpr std::uint32_t RANDOM_SEED = 1;
constexpr std::size_t MINIMUM_RUNS = 10;
constexpr double MINIMUM_SECONDS = 0.5;

}

std::vector<double> repeatRuns(Ort::Session& session, const std::vector<ModelInput>& inputs) {
    const std::vector<Ort::Value> values = randomValues(inputs, RANDOM_SEED);
    run(session, inputs, values);

    std::vector<double> seconds;
    double total = 0;
    while (seconds.size() < MINIMUM_RUNS || total < MINIMUM_SECONDS) {
        const auto start = std::chrono::steady_clock::now();
        run(session, inputs, values);
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
        seconds.push_back(elapsed.count());
        total += elapsed.count();
    }
    return seconds;
}

ModelDescription describeSession(Ort::Session& session, std::int64_t imageSize) {
    const std::vector<ModelInput> inputs = readInputs(session, imageSize);
    run(session, inputs, randomValues(inputs, RANDOM_SEED));

    ModelDescription description;
    for (const ModelInput& input : inputs) description.inputShapes.push_back(input.shape);
    for (const ProfiledLayer& layer : takeProfile(session)) {
        description.layers.push_back(parseLayer(layer.description));
    }
    return description;
}

}

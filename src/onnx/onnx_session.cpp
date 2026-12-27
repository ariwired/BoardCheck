#include "onnx/onnx_session.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <random>
#include <stdexcept>

#include "core/temporary.hpp"

namespace boardcheck {

namespace {

constexpr std::uint32_t LARGEST_INTEGER_INPUT = 100;
constexpr double RANDOM_RANGE = 4294967296.0;
constexpr double MICROSECONDS_PER_SECOND = 1e6;

std::size_t valueCount(const Shape& shape) {
    std::size_t count = 1;
    for (const std::int64_t size : shape) count *= static_cast<std::size_t>(size);
    return count;
}

/// Avoids the standard library's distributions, which differ between compilers. std::mt19937
/// returns integers below RANDOM_RANGE, so the division gives numbers from 0 to 1.
template <typename Number>
Ort::Value fill(const Shape& shape, std::mt19937& random) {
    Ort::AllocatorWithDefaultOptions allocator;
    Ort::Value value = Ort::Value::CreateTensor<Number>(allocator, shape.data(), shape.size());
    Number* numbers = value.GetTensorMutableData<Number>();
    for (std::size_t i = 0; i < valueCount(shape); ++i) {
        if constexpr (std::is_floating_point_v<Number>) {
            numbers[i] = static_cast<Number>(random() / RANDOM_RANGE);
        } else {
            numbers[i] = static_cast<Number>(random() % LARGEST_INTEGER_INPUT);
        }
    }
    return value;
}

Ort::Value randomValue(const ModelInput& input, std::mt19937& random) {
    switch (input.type) {
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT: return fill<float>(input.shape, random);
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE: return fill<double>(input.shape, random);
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_UINT8: return fill<std::uint8_t>(input.shape, random);
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT8: return fill<std::int8_t>(input.shape, random);
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32: return fill<std::int32_t>(input.shape, random);
        case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64: return fill<std::int64_t>(input.shape, random);
        default:
            throw std::runtime_error("The input \"" + input.name +
                                     "\" uses a type of number that BoardCheck does not generate. "
                                     "Accepted: float, double, int8, uint8, int32 and int64.");
    }
}

/// Each tensor comes as {"float": [1, 3, 224, 224]}. Missing optional inputs come empty.
Shape profiledShape(const nlohmann::json& tensor) {
    return tensor.empty() ? Shape{} : tensor.begin().value().get<Shape>();
}

nlohmann::json describeNode(const nlohmann::json& arguments) {
    nlohmann::json inputShapes = nlohmann::json::array();
    for (const auto& tensor : arguments.at("input_type_shape")) {
        inputShapes.push_back(profiledShape(tensor));
    }
    const auto& outputs = arguments.at("output_type_shape");
    const auto bytes = [&](const char* field) {
        return std::stoll(arguments.at(field).get<std::string>());
    };
    return {
        {"operation", arguments.at("op_name")},
        {"input_shapes", inputShapes},
        {"output_shape", outputs.empty() ? Shape{} : profiledShape(outputs.front())},
        {"activation_bytes", bytes("activation_size")},
        {"weight_bytes", bytes("parameter_size")},
        {"output_bytes", bytes("output_size")},
    };
}

std::vector<ProfiledLayer> parseProfile(const nlohmann::json& events) {
    std::vector<nlohmann::json> executions;
    for (const auto& event : events) {
        if (event.value("cat", "") == "Node") executions.push_back(event);
    }
    std::ranges::stable_sort(executions, {}, [](const nlohmann::json& event) {
        return event.at("ts").get<std::int64_t>();
    });

    std::vector<ProfiledLayer> layers;
    std::map<std::string, std::size_t> positionByNode;
    for (const auto& event : executions) {
        const auto& arguments = event.at("args");
        const std::string node = arguments.at("node_index");
        const auto [entry, isFirstRun] = positionByNode.try_emplace(node, layers.size());
        if (isFirstRun) layers.push_back({describeNode(arguments), {}});
        const double seconds = event.at("dur").get<double>() / MICROSECONDS_PER_SECOND;
        layers[entry->second].seconds.push_back(seconds);
    }
    return layers;
}

}

Ort::SessionOptions cpuSessionOptions() {
    Ort::SessionOptions options;
    options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);
    options.SetLogSeverityLevel(ORT_LOGGING_LEVEL_ERROR);
    return options;
}

Ort::SessionOptions profilingOptions() {
    Ort::SessionOptions options = cpuSessionOptions();
    options.EnableProfiling(uniqueTemporaryPath().c_str());
    return options;
}

Ort::SessionOptions describingOptions() {
    Ort::SessionOptions options = profilingOptions();
    options.AddConfigEntry("session.disable_prepacking", "1");
    return options;
}

std::vector<ModelInput> readInputs(const Ort::Session& session, std::int64_t imageSize) {
    Ort::AllocatorWithDefaultOptions allocator;
    std::vector<ModelInput> inputs;
    for (std::size_t index = 0; index < session.GetInputCount(); ++index) {
        const Ort::TypeInfo typeInfo = session.GetInputTypeInfo(index);
        const auto tensorInfo = typeInfo.GetTensorTypeAndShapeInfo();
        Shape shape = tensorInfo.GetShape();
        for (std::size_t position = 0; position < shape.size(); ++position) {
            const bool isVariable = shape[position] < 0;
            if (isVariable) shape[position] = position == 0 ? 1 : imageSize;
        }
        inputs.push_back({session.GetInputNameAllocated(index, allocator).get(),
                          tensorInfo.GetElementType(), shape});
    }
    return inputs;
}

std::vector<Ort::Value> randomValues(const std::vector<ModelInput>& inputs, std::uint32_t seed) {
    std::mt19937 random(seed);
    std::vector<Ort::Value> values;
    for (const ModelInput& input : inputs) values.push_back(randomValue(input, random));
    return values;
}

std::vector<Ort::Value> run(Ort::Session& session, const std::vector<ModelInput>& inputs,
                            const std::vector<Ort::Value>& values) {
    std::vector<const char*> inputNames;
    for (const ModelInput& input : inputs) inputNames.push_back(input.name.c_str());

    const std::vector<std::string> outputs = session.GetOutputNames();
    std::vector<const char*> outputNames;
    for (const std::string& name : outputs) outputNames.push_back(name.c_str());

    return session.Run(Ort::RunOptions{nullptr}, inputNames.data(), values.data(), values.size(),
                       outputNames.data(), outputNames.size());
}

std::vector<ProfiledLayer> takeProfile(Ort::Session& session) {
    Ort::AllocatorWithDefaultOptions allocator;
    const std::filesystem::path path = session.EndProfilingAllocated(allocator).get();
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Could not read the measurements in " + path.string());
    const nlohmann::json events = nlohmann::json::parse(file);
    file.close();
    std::filesystem::remove(path);
    return parseProfile(events);
}

}

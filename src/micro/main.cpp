/// @file
/// boardcheck-micro: runs a .tflite model on TensorFlow Lite Micro, the library used on the chip.
///
///   boardcheck-micro MODEL   -> layers and memory, as JSON
///
/// The Windows package ships this program in 32 bits, like the microcontrollers. Pointers then have
/// the same size, and the memory measured here is what the chip will need. On Windows, the entry
/// point is wmain, which receives paths with accents undamaged.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "micro/all_operations.hpp"
#include "tensorflow/lite/micro/arena_allocator/single_arena_buffer_allocator.h"
#include "tensorflow/lite/micro/memory_planner/greedy_memory_planner.h"
#include "tensorflow/lite/micro/micro_allocator.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/schema/schema_generated.h"

namespace {

using nlohmann::json;

constexpr std::size_t ARENA_BYTES = 64 * 1024 * 1024;
constexpr std::align_val_t ARENA_ALIGNMENT{16};
constexpr int SAMPLE_COUNT = 3;
constexpr double RANDOM_RANGE = 4294967296.0;

/// Memory the model took. The persistent part is taken the whole time. The other holds the inputs
/// and outputs of the layers, and is reused from one layer to the next.
struct ArenaUse {
    std::size_t persistentBytes;
    std::size_t nonPersistentBytes;
};

std::vector<std::uint8_t> readModel(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Could not open the model.");
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};

    flatbuffers::Verifier verifier(bytes.data(), bytes.size());
    if (!tflite::VerifyModelBuffer(verifier)) {
        throw std::runtime_error("The file is not a valid .tflite model.");
    }
    return bytes;
}

std::vector<std::int64_t> tensorShape(const tflite::Tensor& tensor) {
    if (tensor.shape() == nullptr) return {};
    return {tensor.shape()->begin(), tensor.shape()->end()};
}

std::int64_t bytesPerValue(tflite::TensorType type) {
    switch (type) {
        case tflite::TensorType_INT8:
        case tflite::TensorType_UINT8:
        case tflite::TensorType_BOOL: return 1;
        case tflite::TensorType_INT16:
        case tflite::TensorType_FLOAT16: return 2;
        case tflite::TensorType_INT64:
        case tflite::TensorType_FLOAT64: return 8;
        default: return 4;
    }
}

std::int64_t tensorBytes(const tflite::Tensor& tensor) {
    std::int64_t bytes = bytesPerValue(tensor.type());
    for (const std::int64_t size : tensorShape(tensor)) bytes *= size;
    return bytes;
}

/// Weights have values stored in the file; activations do not.
bool isWeight(const tflite::Model& model, const tflite::Tensor& tensor) {
    const auto* buffer = model.buffers()->Get(tensor.buffer());
    return buffer->data() != nullptr && buffer->data()->size() > 0;
}

/// Old files store the operation's code in another field; the larger of the two is valid.
std::string operationName(const tflite::Model& model, const tflite::Operator& operation) {
    const auto* code = model.operator_codes()->Get(operation.opcode_index());
    const auto oldCode = static_cast<tflite::BuiltinOperator>(code->deprecated_builtin_code());
    return tflite::EnumNameBuiltinOperator(std::max(code->builtin_code(), oldCode));
}

json describeLayer(const tflite::Model& model, const tflite::Operator& operation) {
    const auto& tensors = *model.subgraphs()->Get(0)->tensors();
    json layer = {{"operation", operationName(model, operation)},
                  {"input_shapes", json::array()},
                  {"output_shape", json::array()}};
    std::int64_t activationBytes = 0, weightBytes = 0, outputBytes = 0;
    for (const std::int32_t index : *operation.inputs()) {
        const bool isMissingOptional = index < 0;
        if (isMissingOptional) continue;
        const tflite::Tensor& tensor = *tensors.Get(index);
        layer["input_shapes"].push_back(tensorShape(tensor));
        (isWeight(model, tensor) ? weightBytes : activationBytes) += tensorBytes(tensor);
    }
    for (const std::int32_t index : *operation.outputs()) {
        outputBytes += tensorBytes(*tensors.Get(index));
    }
    if (operation.outputs()->size() > 0) {
        layer["output_shape"] = tensorShape(*tensors.Get(operation.outputs()->Get(0)));
    }
    layer["activation_bytes"] = activationBytes;
    layer["weight_bytes"] = weightBytes;
    layer["output_bytes"] = outputBytes;
    return layer;
}

bool usesInt8(const tflite::Model& model) {
    const auto& tensors = *model.subgraphs()->Get(0)->tensors();
    return std::any_of(tensors.begin(), tensors.end(), [](const tflite::Tensor* tensor) {
        return tensor->type() == tflite::TensorType_INT8;
    });
}

/// std::mt19937 returns integers below RANDOM_RANGE, so the division gives numbers from 0 to 1.
void fillInputs(tflite::MicroInterpreter& interpreter, std::mt19937& random) {
    for (std::size_t index = 0; index < interpreter.inputs_size(); ++index) {
        TfLiteTensor* input = interpreter.input(index);
        if (input->type == kTfLiteFloat32) {
            std::generate_n(input->data.f, input->bytes / sizeof(float),
                            [&] { return static_cast<float>(random() / RANDOM_RANGE); });
        } else {
            std::generate_n(input->data.uint8, input->bytes,
                            [&] { return static_cast<std::uint8_t>(random()); });
        }
    }
}

/// The arena is far larger than the RAM of any microcontroller, so a failure here never means lack
/// of memory.
ArenaUse runModel(const tflite::Model& model) {
    boardcheck::OperationResolver resolver;
    boardcheck::registerAllOperations(resolver);

    const auto release = [](std::uint8_t* bytes) { operator delete[](bytes, ARENA_ALIGNMENT); };
    const std::unique_ptr<std::uint8_t[], decltype(release)> arena(
        new (ARENA_ALIGNMENT) std::uint8_t[ARENA_BYTES], release);
    auto* buffer = tflite::SingleArenaBufferAllocator::Create(arena.get(), ARENA_BYTES);
    tflite::GreedyMemoryPlanner planner;
    auto* allocator = tflite::MicroAllocator::Create(buffer, &planner);

    tflite::MicroInterpreter interpreter(&model, resolver, allocator);
    if (interpreter.AllocateTensors() != kTfLiteOk) {
        throw std::runtime_error("TensorFlow Lite Micro did not accept the model.");
    }
    std::mt19937 random(0);
    for (int sample = 0; sample < SAMPLE_COUNT; ++sample) {
        fillInputs(interpreter, random);
        if (interpreter.Invoke() != kTfLiteOk) {
            throw std::runtime_error("The model loaded, but failed to run.");
        }
    }
    return {buffer->GetPersistentUsedBytes(), buffer->GetNonPersistentUsedBytes()};
}

json describeModel(const std::filesystem::path& path) {
    const std::vector<std::uint8_t> bytes = readModel(path);
    const tflite::Model& model = *tflite::GetModel(bytes.data());
    const ArenaUse use = runModel(model);

    const tflite::SubGraph& graph = *model.subgraphs()->Get(0);
    json description = {{"inputs", json::array()},
                        {"layers", json::array()},
                        {"uses_int8", usesInt8(model)},
                        {"persistent_bytes", use.persistentBytes},
                        {"non_persistent_bytes", use.nonPersistentBytes}};
    for (const std::int32_t index : *graph.inputs()) {
        description["inputs"].push_back(tensorShape(*graph.tensors()->Get(index)));
    }
    for (const tflite::Operator* operation : *graph.operators()) {
        description["layers"].push_back(describeLayer(model, *operation));
    }
    return description;
}

int runCommand(const std::vector<std::filesystem::path>& arguments) {
    if (arguments.size() != 2) {
        std::cerr << "Usage: boardcheck-micro MODEL.tflite\n";
        return 2;
    }
    std::cout << describeModel(arguments[1]).dump();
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

#include "core/model.hpp"

#include <algorithm>
#include <functional>
#include <numeric>
#include <unordered_map>
#include <unordered_set>

namespace boardcheck {

namespace {

std::int64_t product(const Shape& shape, std::size_t first = 0) {
    return std::accumulate(
        shape.begin() + static_cast<std::ptrdiff_t>(std::min(first, shape.size())), shape.end(),
        std::int64_t{1}, std::multiplies<>());
}

const std::unordered_map<std::string, std::size_t> CONVOLUTION_WEIGHT_POSITION = {
    {"Conv", 1}, {"FusedConv", 1}, {"NhwcFusedConv", 1}, {"ConvInteger", 1}, {"QLinearConv", 3},
};
const std::unordered_map<std::string, std::size_t> MATRIX_RIGHT_POSITION = {
    {"MatMul", 1},        {"FusedMatMul", 1}, {"Gemm", 1},          {"FusedGemm", 1},
    {"MatMulInteger", 1}, {"QGemm", 3},       {"QLinearMatMul", 3},
};

const std::unordered_set<std::string> ACTIVATIONS = {
    "Sigmoid",
    "HardSigmoid",
    "HardSwish",
    "Tanh",
    "Erf",
    "Gelu",
    "FastGelu",
    "BiasGelu",
    "Elu",
    "Exp",
    "Log",
    "Pow",
    "Sqrt",
    "Softmax",
    "LogSoftmax",
    "LayerNormalization",
    "QuickGelu",
    "SkipLayerNormalization",
    "BatchNormalization",
    "InstanceNormalization",
    "Mish",
    "QLinearSigmoid",
    "QLinearSoftmax",
    "LOGISTIC",
    "SOFTMAX",
    "TANH",
    "HARD_SWISH",
    "ELU",
};

struct Work {
    KernelType kernel;
    std::int64_t macs;
};

KernelType convolutionType(std::int64_t kernelArea, bool isDepthwise) {
    if (isDepthwise) return KernelType::DepthwiseConvolution;
    return kernelArea == 1 ? KernelType::PointwiseConvolution : KernelType::StandardConvolution;
}

/// ONNX: activation [batch, channels, ...], weight [outputs, inputs / groups, ...].
Work onnxConvolution(const Shape& input, const Shape& weight, const Shape& output) {
    const std::int64_t inputsPerGroup = std::max<std::int64_t>(weight.at(1), 1);
    const std::int64_t groups = input.at(1) / inputsPerGroup;
    const bool isDepthwise = groups > 1 && inputsPerGroup == 1;
    return {convolutionType(product(weight, 2), isDepthwise), product(output) * product(weight, 1)};
}

/// Each value of the left matrix is multiplied once per output column, and each value of the
/// right one, once per row. Both counts agree unless one of the matrices is reused across the
/// batch. In that case, the larger count is the right one.
Work onnxMatrix(const Shape& left, const Shape& right, const Shape& output) {
    const std::int64_t columns = output.empty() ? 1 : output.back();
    const std::int64_t rows = output.size() < 2 ? 1 : output[output.size() - 2];
    return {KernelType::MatrixMultiplication,
            std::max(product(left) * columns, product(right) * rows)};
}

/// TensorFlow Lite: weight [outputs, height, width, inputs] in the second input.
Work tfliteConvolution(const Shape& weight, const Shape& output, bool isDepthwise) {
    const std::int64_t kernelArea = weight.at(1) * weight.at(2);
    const std::int64_t macsPerOutput = kernelArea * (isDepthwise ? 1 : weight.at(3));
    return {convolutionType(kernelArea, isDepthwise), product(output) * macsPerOutput};
}

/// The position maps say which input of each operation is the weight. Their "Fused" names are the
/// ones that ONNX Runtime creates when it joins an operation and its activation. ACTIVATIONS
/// compute a function of each value, and the operations in no list only copy, add or rearrange
/// values.
Work describeWork(const std::string& operation, const std::vector<Shape>& inputs,
                  const Shape& output) {
    if (const auto position = CONVOLUTION_WEIGHT_POSITION.find(operation);
        position != CONVOLUTION_WEIGHT_POSITION.end()) {
        return onnxConvolution(inputs.at(0), inputs.at(position->second), output);
    }
    if (const auto position = MATRIX_RIGHT_POSITION.find(operation);
        position != MATRIX_RIGHT_POSITION.end()) {
        return onnxMatrix(inputs.at(0), inputs.at(position->second), output);
    }
    if (operation == "ConvTranspose") {
        return {KernelType::StandardConvolution, product(inputs.at(0)) * product(inputs.at(1), 1)};
    }
    if (operation == "CONV_2D") return tfliteConvolution(inputs.at(1), output, false);
    if (operation == "DEPTHWISE_CONV_2D") return tfliteConvolution(inputs.at(1), output, true);
    if (operation == "FULLY_CONNECTED") {
        return {KernelType::MatrixMultiplication, product(output) * inputs.at(1).back()};
    }
    const bool isActivation = ACTIVATIONS.contains(operation);
    return {isActivation ? KernelType::Activation : KernelType::DataMovement, 0};
}

}

std::string kernelKey(KernelType type) {
    switch (type) {
        case KernelType::StandardConvolution: return "standard_convolution";
        case KernelType::PointwiseConvolution: return "pointwise_convolution";
        case KernelType::DepthwiseConvolution: return "depthwise_convolution";
        case KernelType::MatrixMultiplication: return "matrix_multiplication";
        case KernelType::Activation: return "activation";
        case KernelType::DataMovement: return "data_movement";
    }
    return "";
}

std::string kernelLabel(KernelType type) {
    switch (type) {
        case KernelType::StandardConvolution: return "Convolution";
        case KernelType::PointwiseConvolution: return "1x1 convolution";
        case KernelType::DepthwiseConvolution: return "Depthwise conv.";
        case KernelType::MatrixMultiplication: return "Matrix";
        case KernelType::Activation: return "Activation";
        case KernelType::DataMovement: return "Add and copy";
    }
    return "";
}

std::int64_t ModelDescription::macs() const {
    std::int64_t total = 0;
    for (const Layer& layer : layers) total += layer.macs;
    return total;
}

std::int64_t ModelDescription::weightBytes() const {
    std::int64_t total = 0;
    for (const Layer& layer : layers) total += layer.weightBytes;
    return total;
}

const Layer* ModelDescription::heaviestLayer() const {
    const auto heaviest = std::ranges::max_element(layers, {}, &Layer::workingBytes);
    return heaviest == layers.end() ? nullptr : &*heaviest;
}

Layer parseLayer(const nlohmann::json& entry) {
    Layer layer;
    layer.operation = entry.at("operation");
    layer.outputShape = entry.at("output_shape").get<Shape>();
    layer.activationBytes = entry.at("activation_bytes");
    layer.weightBytes = entry.at("weight_bytes");
    layer.outputBytes = entry.at("output_bytes");

    const auto inputShapes = entry.at("input_shapes").get<std::vector<Shape>>();
    const Work work = describeWork(layer.operation, inputShapes, layer.outputShape);
    layer.kernel = work.kernel;
    layer.macs = work.macs;
    return layer;
}

ModelDescription parseModelDescription(const nlohmann::json& description) {
    ModelDescription model;
    model.inputShapes = description.at("inputs").get<std::vector<Shape>>();
    for (const auto& entry : description.at("layers")) model.layers.push_back(parseLayer(entry));
    return model;
}

std::string formatShape(const Shape& shape) {
    std::string text;
    for (const std::int64_t size : shape) {
        if (!text.empty()) text += " x ";
        text += std::to_string(size);
    }
    return text;
}

}

#include "calibrate/synthetic_network.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "core/model.hpp"

namespace boardcheck {

namespace {

/// Larger networks do not improve the prediction and would keep a slow board busy for long.
constexpr std::int64_t LARGEST_NETWORK_MACS = 500'000'000;
/// The first version with LayerNormalization.
constexpr int ONNX_OPSET = 17;
constexpr bool DATA_IS_EXTERNAL = false;
constexpr std::int64_t CLASSES = 1000;

/// Adds operations one after another and keeps the name and shape of the last result.
class NetworkBuilder {
public:
    NetworkBuilder(Shape inputShape, std::mt19937& random)
        : random_(random), current_{"input", std::move(inputShape)}, input_(current_) {}

    struct Tensor {
        std::string name;
        Shape shape;
    };

    const Tensor& current() const { return current_; }
    std::int64_t macs() const { return macs_; }
    void continueFrom(const Tensor& tensor) { current_ = tensor; }

    void convolution(std::int64_t channels, std::int64_t kernel, std::int64_t stride = 1,
                     std::int64_t groups = 1) {
        const std::int64_t inputChannels = current_.shape[1];
        const Shape weightShape{channels, inputChannels / groups, kernel, kernel};
        const std::string weight = addWeight(weightShape, weightShape[1] * kernel * kernel);
        const std::string bias = addWeight({channels}, channels);

        const std::int64_t padding = kernel / 2;
        const auto reduced = [&](std::int64_t side) {
            return (side + 2 * padding - kernel) / stride + 1;
        };
        addNode("Conv", {current_.name, weight, bias},
                {1, channels, reduced(current_.shape[2]), reduced(current_.shape[3])},
                attributes(integers("pads", {padding, padding, padding, padding}),
                           integers("strides", {stride, stride}), integer("group", groups)));
        macs_ += valueCount(current_.shape) * weightShape[1] * kernel * kernel;
    }

    void relu() { addNode("Relu", {current_.name}, current_.shape); }

    /// Sigmoid times its own input: the SiLU activation, common in YOLO and EfficientNet.
    void silu() {
        const Tensor input = current_;
        addNode("Sigmoid", {input.name}, input.shape);
        addNode("Mul", {input.name, current_.name}, input.shape);
    }

    void sigmoid() { addNode("Sigmoid", {current_.name}, current_.shape); }

    void globalAveragePool() {
        addNode("GlobalAveragePool", {current_.name}, {1, current_.shape[1], 1, 1});
    }

    void maxPool(std::int64_t kernel) {
        const std::int64_t padding = kernel / 2;
        addNode("MaxPool", {current_.name}, current_.shape,
                attributes(integers("kernel_shape", {kernel, kernel}),
                           integers("pads", {padding, padding, padding, padding}),
                           integers("strides", {1, 1})));
    }

    void add(const Tensor& other) { addNode("Add", {current_.name, other.name}, current_.shape); }

    void multiply(const Tensor& other) {
        const bool otherIsLarger = other.shape.back() > current_.shape.back();
        addNode("Mul", {other.name, current_.name}, otherIsLarger ? other.shape : current_.shape);
    }

    void concatenateChannels(const Tensor& other) {
        Shape shape = current_.shape;
        shape[1] += other.shape[1];
        addNode("Concat", {current_.name, other.name}, shape, attributes(integer("axis", 1)));
    }

    void dense(std::int64_t features) {
        const std::int64_t inputFeatures = current_.shape.back();
        const std::string weight = addWeight({inputFeatures, features}, inputFeatures);
        Shape shape = current_.shape;
        shape.back() = features;
        addNode("MatMul", {current_.name, weight}, shape);
        macs_ += valueCount(shape) * inputFeatures;
    }

    void layerNormalization() {
        const std::string scale = addWeight({current_.shape.back()}, 1);
        addNode("LayerNormalization", {current_.name, scale}, current_.shape);
    }

    void swapLastDimensions() {
        const Shape& shape = current_.shape;
        addNode("Transpose", {current_.name}, {shape[0], shape[2], shape[1]},
                attributes(integers("perm", {0, 2, 1})));
    }

    void matrixProduct(const Tensor& left, const Tensor& right) {
        addNode("MatMul", {left.name, right.name}, {1, left.shape[1], right.shape[2]});
        macs_ += valueCount(left.shape) * right.shape[2];
    }

    void softmax() { addNode("Softmax", {current_.name}, current_.shape); }

    /// Declares a second domain, com.microsoft, for the operations that ONNX Runtime creates when
    /// it fuses others.
    Ort::Model build() {
        std::vector<Ort::ValueInfo> inputs, outputs;
        inputs.push_back(valueInfo(input_));
        outputs.push_back(valueInfo(current_));
        graph_.SetInputs(inputs);
        graph_.SetOutputs(outputs);

        Ort::Model model({{"", ONNX_OPSET}, {"com.microsoft", 1}});
        model.AddGraph(graph_);
        return model;
    }

private:
    static std::int64_t valueCount(const Shape& shape) {
        return std::accumulate(shape.begin(), shape.end(), std::int64_t{1}, std::multiplies<>());
    }

    static Ort::OpAttr integers(const char* name, std::vector<std::int64_t> values) {
        return {name, values.data(), static_cast<int>(values.size()), ORT_OP_ATTR_INTS};
    }

    static Ort::OpAttr integer(const char* name, std::int64_t value) {
        return {name, &value, 1, ORT_OP_ATTR_INT};
    }

    /// OpAttr cannot be copied, so a braced list cannot be used to create the vector.
    template <typename... Attributes>
    static std::vector<Ort::OpAttr> attributes(Attributes... each) {
        std::vector<Ort::OpAttr> list;
        (list.push_back(std::move(each)), ...);
        return list;
    }

    static Ort::ValueInfo valueInfo(const Tensor& tensor) {
        const Ort::TensorTypeAndShapeInfo information(ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,
                                                      tensor.shape);
        const Ort::TypeInfo type = Ort::TypeInfo::CreateTensorInfo(information.GetConst());
        return Ort::ValueInfo(tensor.name, type.GetConst());
    }

    std::string nextName(const char* prefix) { return prefix + std::to_string(nameCount_++); }

    /// Weights scaled to keep values about the same size from one layer to the next. Values that
    /// shrink too much become subnormal numbers, which are far slower to compute.
    std::string addWeight(const Shape& shape, std::int64_t inputsPerOutput) {
        Ort::AllocatorWithDefaultOptions allocator;
        Ort::Value weight = Ort::Value::CreateTensor<float>(allocator, shape.data(), shape.size());
        const std::size_t count = weight.GetTensorTypeAndShapeInfo().GetElementCount();
        std::normal_distribution<float> distribution(
            0.0F, 1.0F / std::sqrt(static_cast<float>(inputsPerOutput)));
        float* numbers = weight.GetTensorMutableData<float>();
        std::generate_n(numbers, count, [&] { return distribution(random_); });

        const std::string name = nextName("weight");
        graph_.AddInitializer(name, weight, DATA_IS_EXTERNAL);
        return name;
    }

    void addNode(const std::string& operation, const std::vector<std::string>& inputs,
                 Shape outputShape, std::vector<Ort::OpAttr> attributes = {}) {
        const std::string output = nextName("tensor");
        Ort::Node node(operation, "", output, inputs, {output}, attributes);
        graph_.AddNode(node);
        current_ = {output, std::move(outputShape)};
    }

    std::mt19937& random_;
    Tensor current_;
    Tensor input_;
    Ort::Graph graph_;
    int nameCount_ = 0;
    std::int64_t macs_ = 0;
};

std::int64_t pick(std::mt19937& random, const std::vector<std::int64_t>& options) {
    return options[random() % options.size()];
}

bool flipCoin(std::mt19937& random) { return random() % 2 == 0; }

void residualBlock(NetworkBuilder& network, std::int64_t channels) {
    const auto shortcut = network.current();
    network.convolution(channels, 3);
    network.relu();
    network.convolution(channels, 3);
    network.add(shortcut);
    network.relu();
}

void bottleneckBlock(NetworkBuilder& network, std::int64_t channels) {
    const auto shortcut = network.current();
    network.convolution(channels / 4, 1);
    network.relu();
    network.convolution(channels / 4, 3);
    network.relu();
    network.convolution(channels, 1);
    network.add(shortcut);
    network.relu();
}

/// Squeeze and excitation: one weight per channel, computed from each channel's average.
void channelAttention(NetworkBuilder& network) {
    const auto features = network.current();
    const std::int64_t channels = features.shape[1];
    network.globalAveragePool();
    network.convolution(std::max<std::int64_t>(channels / 16, 8), 1);
    network.silu();
    network.convolution(channels, 1);
    network.sigmoid();
    network.multiply(features);
}

void mobileBlock(NetworkBuilder& network, std::int64_t channels, std::int64_t kernel,
                 bool hasAttention) {
    const auto shortcut = network.current();
    const std::int64_t expanded = channels * 4;
    network.convolution(expanded, 1);
    hasAttention ? network.silu() : network.relu();
    network.convolution(expanded, kernel, 1, expanded);
    hasAttention ? network.silu() : network.relu();
    if (hasAttention) channelAttention(network);
    network.convolution(channels, 1);
    network.add(shortcut);
}

void detectorBlock(NetworkBuilder& network, std::int64_t channels) {
    network.convolution(channels / 2, 1);
    network.silu();
    const auto half = network.current();
    network.convolution(channels / 2, 3);
    network.silu();
    network.convolution(channels / 2, 3);
    network.silu();
    if (network.current().shape[2] <= 20) network.maxPool(5);
    network.concatenateChannels(half);
    network.convolution(channels, 1);
    network.silu();
}

enum class ConvolutionalFamily { Residual, Mobile, Detector };

/// Choices made once per network. Each family uses only the ones that apply to it.
struct BlockStyle {
    ConvolutionalFamily family;
    bool hasAttention;
    bool isBottleneck;
};

void addBlock(NetworkBuilder& network, std::int64_t channels, const BlockStyle& style,
              std::mt19937& random) {
    switch (style.family) {
        case ConvolutionalFamily::Mobile:
            return mobileBlock(network, channels, pick(random, {3, 5}), style.hasAttention);
        case ConvolutionalFamily::Detector: return detectorBlock(network, channels);
        case ConvolutionalFamily::Residual:
            return style.isBottleneck ? bottleneckBlock(network, channels)
                                      : residualBlock(network, channels);
    }
}

/// Starts with a stride 2 layer over the whole image, as almost every vision network does, and ends
/// with a classifier.
NetworkBuilder convolutionalNetwork(std::mt19937& random, ConvolutionalFamily family) {
    const std::int64_t side = pick(random, {96, 128, 160, 224, 320});
    NetworkBuilder network({1, 3, side, side}, random);
    std::int64_t channels = pick(random, {16, 24, 32, 48, 64});
    network.convolution(channels, pick(random, {3, 3, 7}), 2);
    family == ConvolutionalFamily::Residual ? network.relu() : network.silu();

    const bool hasAttention = flipCoin(random);
    const bool isBottleneck = flipCoin(random);
    const BlockStyle style{family, hasAttention, isBottleneck};
    const std::int64_t stages = pick(random, {2, 3, 4});
    for (std::int64_t stage = 0; stage < stages; ++stage) {
        channels = std::min<std::int64_t>(channels * 2, 512);
        network.convolution(channels, 3, 2);
        network.relu();
        const std::int64_t blocks = pick(random, {1, 2});
        for (std::int64_t block = 0; block < blocks; ++block) {
            addBlock(network, channels, style, random);
        }
    }
    network.globalAveragePool();
    network.convolution(CLASSES, 1);
    return network;
}

void selfAttention(NetworkBuilder& network, std::int64_t features) {
    const auto input = network.current();
    network.dense(features);
    const auto queries = network.current();
    network.continueFrom(input);
    network.dense(features);
    network.swapLastDimensions();
    const auto keys = network.current();
    network.continueFrom(input);
    network.dense(features);
    const auto values = network.current();

    network.matrixProduct(queries, keys);
    network.softmax();
    network.matrixProduct(network.current(), values);
    network.dense(features);
}

void feedForward(NetworkBuilder& network, std::int64_t features) {
    network.dense(features * 4);
    network.silu();
    network.dense(features);
}

/// The largest matrices do not fit in the cache, which changes the time of a ViT a lot.
NetworkBuilder transformerNetwork(std::mt19937& random) {
    const std::int64_t tokens = pick(random, {16, 49, 64, 128, 197});
    const std::int64_t features = pick(random, {128, 192, 256, 384, 512, 768});
    NetworkBuilder network({1, tokens, features}, random);
    const std::int64_t blocks = pick(random, {1, 2, 3});
    for (std::int64_t block = 0; block < blocks; ++block) {
        const auto input = network.current();
        network.layerNormalization();
        selfAttention(network, features);
        network.add(input);

        const auto attended = network.current();
        network.layerNormalization();
        feedForward(network, features);
        network.add(attended);
    }
    return network;
}

NetworkBuilder networkOfAnySize(std::mt19937& random) {
    switch (random() % 4) {
        case 0: return convolutionalNetwork(random, ConvolutionalFamily::Residual);
        case 1: return convolutionalNetwork(random, ConvolutionalFamily::Mobile);
        case 2: return convolutionalNetwork(random, ConvolutionalFamily::Detector);
        default: return transformerNetwork(random);
    }
}

}

Ort::Model randomNetwork(std::mt19937& random) {
    while (true) {
        NetworkBuilder network = networkOfAnySize(random);
        if (network.macs() <= LARGEST_NETWORK_MACS) return network.build();
    }
}

}

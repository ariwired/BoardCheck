#include <doctest/doctest.h>

#include "core/model.hpp"

using namespace boardcheck;
using nlohmann::json;

namespace {

json layer(const std::string& operation, const json& inputShapes, const json& outputShape) {
    return {{"operation", operation},  {"input_shapes", inputShapes}, {"output_shape", outputShape},
            {"activation_bytes", 100}, {"weight_bytes", 40},          {"output_bytes", 60}};
}

}

TEST_CASE("standard convolution") {
    const Layer parsed =
        parseLayer(layer("Conv", {{1, 3, 224, 224}, {64, 3, 7, 7}, {64}}, {1, 64, 112, 112}));

    CHECK(parsed.kernel == KernelType::StandardConvolution);
    CHECK(parsed.macs == 64LL * 112 * 112 * 3 * 7 * 7);
    CHECK(parsed.workingBytes() == 160);
}

TEST_CASE("depthwise convolution fused with its activation") {
    const Layer parsed =
        parseLayer(layer("FusedConv", {{1, 32, 56, 56}, {32, 1, 3, 3}, {32}}, {1, 32, 56, 56}));

    CHECK(parsed.kernel == KernelType::DepthwiseConvolution);
    CHECK(parsed.macs == 32LL * 56 * 56 * 9);
}

TEST_CASE("a single input channel does not make a convolution depthwise") {
    const Layer parsed = parseLayer(layer("Conv", {{1, 1, 28, 28}, {8, 1, 3, 3}}, {1, 8, 28, 28}));

    CHECK(parsed.kernel == KernelType::StandardConvolution);
}

TEST_CASE("weight matrix") {
    CHECK(parseLayer(layer("MatMul", {{1, 197, 768}, {768, 3072}}, {1, 197, 3072})).macs ==
          197LL * 768 * 3072);
}

TEST_CASE("weight matrix reused by every item of a batch") {
    CHECK(parseLayer(layer("MatMul", {{8, 197, 768}, {768, 3072}}, {8, 197, 3072})).macs ==
          8LL * 197 * 768 * 3072);
}

TEST_CASE("attention of a real ViT, where the fusion transposes the batch") {
    CHECK(parseLayer(layer("FusedMatMul", {{1, 12, 197, 197}, {197, 1, 12, 64}}, {1, 12, 197, 64}))
              .macs == 12LL * 197 * 197 * 64);
}

TEST_CASE("TensorFlow Lite layers") {
    const Layer convolution =
        parseLayer(layer("CONV_2D", {{1, 96, 96, 1}, {8, 3, 3, 1}, {8}}, {1, 48, 48, 8}));
    CHECK(convolution.macs == 48LL * 48 * 8 * 9);

    const Layer depthwise =
        parseLayer(layer("DEPTHWISE_CONV_2D", {{1, 48, 48, 8}, {1, 3, 3, 8}, {8}}, {1, 48, 48, 8}));
    CHECK(depthwise.kernel == KernelType::DepthwiseConvolution);
    CHECK(depthwise.macs == 48LL * 48 * 8 * 9);
}

TEST_CASE("activations and copies have no multiplications") {
    CHECK(parseLayer(layer("Softmax", {{1, 1000}}, {1, 1000})).kernel == KernelType::Activation);
    CHECK(parseLayer(layer("Concat", {{1, 8}, {1, 8}}, {1, 16})).kernel ==
          KernelType::DataMovement);
    CHECK(parseLayer(layer("Concat", {{1, 8}, {1, 8}}, {1, 16})).macs == 0);
}

TEST_CASE("the heaviest layer is the one with the most working memory") {
    ModelDescription model;
    CHECK(model.heaviestLayer() == nullptr);

    Layer small, large;
    small.outputBytes = 10;
    large.activationBytes = 5;
    large.outputBytes = 20;
    model.layers = {small, large};
    CHECK(model.heaviestLayer()->workingBytes() == 25);
}

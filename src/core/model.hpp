/// @file
/// What BoardCheck knows about a model: its layers, in the order they run.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace boardcheck {

/// Kinds of operation whose time behaves alike. Each one has its own predictor.
enum class KernelType {
    StandardConvolution,
    PointwiseConvolution,
    DepthwiseConvolution,
    MatrixMultiplication,
    Activation,
    DataMovement,
};

inline constexpr std::array ALL_KERNEL_TYPES{
    KernelType::StandardConvolution,  KernelType::PointwiseConvolution,
    KernelType::DepthwiseConvolution, KernelType::MatrixMultiplication,
    KernelType::Activation,           KernelType::DataMovement,
};

std::string kernelKey(KernelType type);    ///< Name used in config files.
std::string kernelLabel(KernelType type);  ///< Name shown on screen.

using Shape = std::vector<std::int64_t>;

/// A layer after the library has fused operations (for example, convolution + activation).
struct Layer {
    std::string operation;
    KernelType kernel = KernelType::DataMovement;
    std::int64_t macs = 0;  ///< Multiply-accumulate operations.
    std::int64_t activationBytes = 0;
    std::int64_t weightBytes = 0;
    std::int64_t outputBytes = 0;
    Shape outputShape;

    /// Inputs and outputs that must exist at the same time. This is the working memory measure
    /// of Banbury et al. (MicroNets, MLSys 2021).
    std::int64_t workingBytes() const { return activationBytes + outputBytes; }
};

/// A model as the helper programs saw it.
struct ModelDescription {
    std::vector<Shape> inputShapes;
    std::vector<Layer> layers;

    std::int64_t macs() const;         ///< Multiply-accumulate operations of all layers.
    std::int64_t weightBytes() const;  ///< Weights of all layers.
    /// The layer that needs the most working memory, or nullptr if there are no layers.
    const Layer* heaviestLayer() const;
};

/// What the model answered: the values of every output, one output after another.
struct ModelAnswers {
    std::vector<std::size_t> outputSizes;
    std::vector<double> values;
};

/// Reads the description that the helper programs print as JSON.
ModelDescription parseModelDescription(const nlohmann::json& description);

/// Reads one layer and works out its kind and its multiply-accumulate operations.
Layer parseLayer(const nlohmann::json& entry);

std::string formatShape(const Shape& shape);  ///< "1 x 3 x 224 x 224".

}

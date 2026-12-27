/// @file
/// Random networks used to measure a board.
#pragma once

#include <random>

#include <onnxruntime_cxx_api.h>

namespace boardcheck {

/// Draws a small network in the style of those used on boards: residual (ResNet), mobile
/// (MobileNet, EfficientNet), detector (YOLO) or transformer (ViT). Measuring networks instead
/// of isolated operations is what nn-Meter (2021) and Li et al. (2024) do. Very large networks are
/// discarded: they do not improve the prediction and would keep a slow board busy for long.
Ort::Model randomNetwork(std::mt19937& random);

}

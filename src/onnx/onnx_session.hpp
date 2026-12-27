/// @file
/// ONNX Runtime code shared by the probe and the calibrator.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <onnxruntime_cxx_api.h>
#include <nlohmann/json.hpp>

#include "core/model.hpp"

namespace boardcheck {

/// The same options on the PC and on the board: the same fusions, and CPU only.
/// The "extended" level applies the fusions that are valid on any CPU and skips the x86-only
/// ones, so the PC sees the same layers that the board will run.
Ort::SessionOptions cpuSessionOptions();

/// The same options with the profiler on. Read the result with takeProfile.
Ort::SessionOptions profilingOptions();

/// For describing layers. ONNX Runtime normally rearranges the weights ("prepacking") and
/// discards the originals, so their shape is missing from the profile. Turning this off changes
/// the time, but not the layers.
Ort::SessionOptions describingOptions();

/// One of the model's inputs. In `shape`, the dimensions that the model leaves open are already
/// filled: 1 for the batch and the image side for the others.
struct ModelInput {
    std::string name;
    ONNXTensorElementDataType type;
    Shape shape;
};

/// `imageSize` is the side used where the model accepts any size.
std::vector<ModelInput> readInputs(const Ort::Session& session, std::int64_t imageSize);

/// Random values that are the same on every system for the same seed.
std::vector<Ort::Value> randomValues(const std::vector<ModelInput>& inputs, std::uint32_t seed);

/// Runs the model once and returns all of its outputs.
std::vector<Ort::Value> run(Ort::Session& session, const std::vector<ModelInput>& inputs,
                            const std::vector<Ort::Value>& values);

/// A layer as ONNX Runtime ran it, with the time of each repetition. `description` is in the format
/// that parseLayer reads.
struct ProfiledLayer {
    nlohmann::json description;
    std::vector<double> seconds;
};

/// Layers in the order they ran. Reads and deletes the file written by ONNX Runtime.
std::vector<ProfiledLayer> takeProfile(Ort::Session& session);

}

/// @file
/// How the calibrator times a network.
#pragma once

#include <vector>

#include "core/model.hpp"
#include "onnx/onnx_session.hpp"

namespace boardcheck {

/// Repeats the network until there are enough runs and enough time, in the spirit of MLPerf
/// Tiny (Banbury et al., 2021), and returns the duration of each run. The first one, which
/// allocates memory and fills the cache, is not counted.
std::vector<double> repeatRuns(Ort::Session& session, const std::vector<ModelInput>& inputs);

/// Layers of a network opened with describingOptions().
ModelDescription describeSession(Ort::Session& session, std::int64_t imageSize);

}

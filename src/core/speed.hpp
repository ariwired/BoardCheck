/// @file
/// Predicts how long a model takes on a board, from the measurements in the board's config.
#pragma once

#include <array>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include "core/model.hpp"
#include "core/statistics.hpp"

namespace boardcheck {

inline constexpr std::array<const char*, 5> FEATURE_KEYS{
    "call", "mac", "input_byte", "output_byte", "weight_byte",
};

/// The layer's value for each of FEATURE_KEYS, the features that explain an operation's time. The
/// weights of a calibrated board use the same order.
std::vector<double> layerFeatures(const Layer& layer);

/// Predicted time of one run of the model. `basis` tells the user where the range comes from.
struct TimeEstimate {
    double fastestSeconds = 0;
    double expectedSeconds = 0;
    double slowestSeconds = 0;
    std::string basis;
};

/// A board measured by boardcheck-calibrate: one predictor per kind of operation.
///
/// The overhead is a fixed cost per run, outside the operations. The real time is expected between
/// predicted / intervalFactor and predicted * intervalFactor, a factor measured on
/// `intervalNetworks` networks.
struct CalibratedSpeed {
    std::string source;
    double overheadSeconds = 0;
    std::map<KernelType, std::vector<double>> secondsPerFeature;
    double confidence = 0;
    double intervalFactor = 1;
    int intervalNetworks = 0;

    /// Predicted time of one layer, or zero if its kind of operation was not measured.
    double layerSeconds(const Layer& layer) const;

    /// Adds up the layers, because on board processors operations run one after another (Zhang et
    /// al., nn-Meter, MobiSys 2021).
    TimeEstimate estimate(const ModelDescription& model) const;
};

/// A known model and its published time on the board.
struct Reference {
    std::string model;
    double millionMacs = 0;
    double milliseconds = 0;
};

/// A board without calibration: published times of known models. `margin` widens the range when the
/// references are too few to measure their own error.
struct ReferenceSpeed {
    std::string source;
    std::vector<Reference> references;
    double margin = 1;

    /// Multiplies the model's operations by the references' geometric mean time per operation.
    TimeEstimate estimate(const ModelDescription& model) const;
};

using SpeedProfile = std::variant<CalibratedSpeed, ReferenceSpeed>;

/// Predicts with the method that the board's config uses.
TimeEstimate estimateTime(const SpeedProfile& profile, const ModelDescription& model);

/// Who measured the times, as written in the config.
const std::string& speedSource(const SpeedProfile& profile);

}

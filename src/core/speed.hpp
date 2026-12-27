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

/// Features that explain an operation's time, in the order used by the weights.
inline constexpr std::array<const char*, 5> FEATURE_KEYS{
    "call", "mac", "input_byte", "output_byte", "weight_byte",
};

/// The layer's value for each of FEATURE_KEYS, in the same order.
std::vector<double> layerFeatures(const Layer& layer);

/// Predicted time of one run of the model.
struct TimeEstimate {
    double fastestSeconds = 0;
    double expectedSeconds = 0;
    double slowestSeconds = 0;
    std::string basis;  ///< Where the range comes from, shown to the user.
};

/// A board measured by boardcheck-calibrate: one predictor per kind of operation.
struct CalibratedSpeed {
    std::string source;
    double overheadSeconds = 0;  ///< Fixed cost per run, outside the operations.
    std::map<KernelType, std::vector<double>> secondsPerFeature;
    double confidence = 0;
    double intervalFactor = 1;  ///< Real time is in predicted / factor ... predicted * factor.
    int intervalNetworks = 0;   ///< Networks used to measure the factor.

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

/// A board without calibration: published times of known models.
struct ReferenceSpeed {
    std::string source;
    std::vector<Reference> references;
    double margin = 1;  ///< Used when references are too few for an interval.

    /// Multiplies the model's operations by the references' geometric mean time per operation.
    TimeEstimate estimate(const ModelDescription& model) const;
};

using SpeedProfile = std::variant<CalibratedSpeed, ReferenceSpeed>;

/// Predicts with the method that the board's config uses.
TimeEstimate estimateTime(const SpeedProfile& profile, const ModelDescription& model);

/// Who measured the times, as written in the config.
const std::string& speedSource(const SpeedProfile& profile);

}

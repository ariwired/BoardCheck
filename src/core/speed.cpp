#include "core/speed.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace boardcheck {

namespace {

constexpr double REFERENCE_CONFIDENCE = 0.9;

std::string percentText(double fraction) {
    return std::to_string(static_cast<int>(std::lround(fraction * 100))) + "%";
}

double mean(const std::vector<double>& values) {
    return std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
}

/// Error of each reference when it is predicted from the others alone.
std::vector<double> leaveOneOutErrors(const std::vector<double>& logTimesPerMac) {
    std::vector<double> errors;
    for (std::size_t left = 0; left < logTimesPerMac.size(); ++left) {
        std::vector<double> others = logTimesPerMac;
        others.erase(others.begin() + static_cast<std::ptrdiff_t>(left));
        errors.push_back(std::abs(logTimesPerMac[left] - mean(others)));
    }
    return errors;
}

}

std::vector<double> layerFeatures(const Layer& layer) {
    return {
        1.0,
        static_cast<double>(layer.macs),
        static_cast<double>(layer.activationBytes),
        static_cast<double>(layer.outputBytes),
        static_cast<double>(layer.weightBytes),
    };
}

double CalibratedSpeed::layerSeconds(const Layer& layer) const {
    const auto weights = secondsPerFeature.find(layer.kernel);
    if (weights == secondsPerFeature.end()) return 0;
    const std::vector<double> features = layerFeatures(layer);
    return std::inner_product(features.begin(), features.end(), weights->second.begin(), 0.0);
}

TimeEstimate CalibratedSpeed::estimate(const ModelDescription& model) const {
    double expected = overheadSeconds;
    for (const Layer& layer : model.layers) expected += layerSeconds(layer);

    const std::string basis = "Cobriu " + percentText(confidence) + " de " +
                              std::to_string(intervalNetworks) +
                              " redes de teste da placa; redes bem diferentes podem escapar.";
    return {expected / intervalFactor, expected, expected * intervalFactor, basis};
}

TimeEstimate ReferenceSpeed::estimate(const ModelDescription& model) const {
    const double macs = static_cast<double>(model.macs());
    std::vector<double> logTimesPerMac;
    for (const Reference& reference : references) {
        const double seconds = reference.milliseconds / 1e3;
        logTimesPerMac.push_back(std::log(seconds / (reference.millionMacs * 1e6)));
    }
    const double expected = macs * std::exp(mean(logTimesPerMac));
    const std::string count = std::to_string(references.size());

    const auto error = references.size() < 2 ? std::nullopt
                                             : conformalQuantile(leaveOneOutErrors(logTimesPerMac),
                                                                 REFERENCE_CONFIDENCE);
    if (error) {
        const double factor = std::exp(*error);
        return {expected / factor, expected, expected * factor,
                "Faixa de cerca de " + percentText(REFERENCE_CONFIDENCE) + ", a partir de " +
                    count + " modelos medidos e publicados para esta placa."};
    }

    const auto [least, most] = std::ranges::minmax(logTimesPerMac);
    return {macs * std::exp(least) / margin, expected, macs * std::exp(most) * margin,
            "Ordem de grandeza. Modelos de referência para esta placa: " + count + "."};
}

TimeEstimate estimateTime(const SpeedProfile& profile, const ModelDescription& model) {
    return std::visit([&](const auto& speed) { return speed.estimate(model); }, profile);
}

const std::string& speedSource(const SpeedProfile& profile) {
    return std::visit([](const auto& speed) -> const std::string& { return speed.source; },
                      profile);
}

}

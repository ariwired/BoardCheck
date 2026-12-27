#include "core/statistics.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>

namespace boardcheck {

namespace {

constexpr std::array PENALTIES{1e-5, 1e-4, 1e-3, 1e-2, 1e-1};
constexpr std::size_t FOLDS = 5;
constexpr int MAXIMUM_SWEEPS = 5000;
constexpr double CONVERGENCE_THRESHOLD = 1e-10;

/// Dividing the features by the measured time turns the relative error into a plain one:
/// (predicted - measured) / measured = sum(weight * feature / measured) - 1.
/// `scales` is the typical size of each column, which makes the penalty fair to all of them.
struct RelativeProblem {
    std::vector<std::vector<double>> rows;
    std::vector<double> scales;
};

RelativeProblem buildProblem(const std::vector<Sample>& samples) {
    const std::size_t featureCount = samples.front().features.size();
    RelativeProblem problem{{}, std::vector<double>(featureCount, 0.0)};
    for (const Sample& sample : samples) {
        std::vector<double> row = sample.features;
        for (std::size_t j = 0; j < featureCount; ++j) {
            row[j] /= sample.seconds;
            problem.scales[j] += row[j] * row[j] / static_cast<double>(samples.size());
        }
        problem.rows.push_back(std::move(row));
    }
    for (double& scale : problem.scales) scale = std::sqrt(scale);
    for (auto& row : problem.rows) {
        for (std::size_t j = 0; j < featureCount; ++j) {
            if (problem.scales[j] > 0) row[j] /= problem.scales[j];
        }
    }
    return problem;
}

/// Coordinate descent: adjusts one weight at a time, with the others fixed, until it settles. The
/// columns have a mean square of 1, so the update needs no division.
std::vector<double> solve(const std::vector<Sample>& samples, double penalty) {
    const RelativeProblem problem = buildProblem(samples);
    const std::size_t featureCount = problem.scales.size();
    const double sampleCount = static_cast<double>(samples.size());

    std::vector<double> weights(featureCount, 0.0);
    std::vector<double> residuals(samples.size(), 1.0);
    for (int sweep = 0; sweep < MAXIMUM_SWEEPS; ++sweep) {
        double largestChange = 0;
        for (std::size_t j = 0; j < featureCount; ++j) {
            if (problem.scales[j] == 0) continue;
            double correlation = 0;
            for (std::size_t i = 0; i < residuals.size(); ++i) {
                correlation += problem.rows[i][j] * residuals[i] / sampleCount;
            }
            const double updated = std::max(0.0, weights[j] + correlation - penalty);
            const double change = updated - weights[j];
            for (std::size_t i = 0; i < residuals.size(); ++i) {
                residuals[i] -= change * problem.rows[i][j];
            }
            weights[j] = updated;
            largestChange = std::max(largestChange, std::abs(change));
        }
        if (largestChange < CONVERGENCE_THRESHOLD) break;
    }
    for (std::size_t j = 0; j < featureCount; ++j) {
        if (problem.scales[j] > 0) weights[j] /= problem.scales[j];
    }
    return weights;
}

double relativeError(const Sample& sample, const std::vector<double>& weights) {
    const double predicted =
        std::inner_product(sample.features.begin(), sample.features.end(), weights.begin(), 0.0);
    return std::abs(predicted - sample.seconds) / sample.seconds;
}

double crossValidationError(const std::vector<Sample>& samples, double penalty) {
    double total = 0;
    for (std::size_t fold = 0; fold < FOLDS; ++fold) {
        std::vector<Sample> training, held;
        for (std::size_t i = 0; i < samples.size(); ++i) {
            (i % FOLDS == fold ? held : training).push_back(samples[i]);
        }
        const std::vector<double> weights = solve(training, penalty);
        for (const Sample& sample : held) total += relativeError(sample, weights);
    }
    return total / static_cast<double>(samples.size());
}

}

double median(std::vector<double> values) {
    const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::nth_element(values.begin(), middle, values.end());
    if (values.size() % 2 == 1) return *middle;
    return (*middle + *std::max_element(values.begin(), middle)) / 2;
}

std::vector<double> fitNonNegativeLasso(const std::vector<Sample>& samples) {
    if (samples.empty()) return {};
    if (samples.size() < 2 * FOLDS) return solve(samples, PENALTIES.front());

    double bestPenalty = PENALTIES.front();
    double smallestError = std::numeric_limits<double>::infinity();
    for (const double penalty : PENALTIES) {
        const double error = crossValidationError(samples, penalty);
        if (error < smallestError) {
            smallestError = error;
            bestPenalty = penalty;
        }
    }
    return solve(samples, bestPenalty);
}

std::optional<double> conformalQuantile(std::vector<double> errors, double confidence) {
    const double count = static_cast<double>(errors.size());
    const auto position = static_cast<std::size_t>(std::ceil((count + 1) * confidence));
    if (position > errors.size()) return std::nullopt;
    std::ranges::sort(errors);
    return errors[position - 1];
}

}

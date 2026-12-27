/// @file
/// The math behind the prediction: regression with nonnegative weights and conformal interval.
#pragma once

#include <optional>
#include <vector>

namespace boardcheck {

/// The middle value, or the mean of the two middle ones. `values` cannot be empty.
double median(std::vector<double> values);

/// One measurement: the features of an operation and how long it took.
struct Sample {
    std::vector<double> features;
    double seconds = 0;
};

/// Linear Lasso regression with nonnegative weights, minimizing the relative error.
///
/// This is the predictor that Li, Paolieri and Golubchik (Performance Evaluation, 2024)
/// recommend when measurements are few: with 30 training networks, it generalizes to real
/// networks better than random forests and neural networks. Cross-validation picks the penalty.
std::vector<double> fitNonNegativeLasso(const std::vector<Sample>& samples);

/// Split conformal interval (Angelopoulos and Bates, Foundations and Trends in ML, 2023).
///
/// Returns the error that covers the fraction `confidence` of the cases, given the errors
/// measured on examples left out of training. Returns nullopt when there are too few examples
/// for that confidence. The answer is at position ⌈(n + 1) · confidence⌉ of the sorted errors,
/// where the "+ 1" counts the new case.
std::optional<double> conformalQuantile(std::vector<double> errors, double confidence);

}

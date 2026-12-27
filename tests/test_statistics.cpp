#include <doctest/doctest.h>

#include "core/statistics.hpp"

using namespace boardcheck;

TEST_CASE("median of odd and even counts") {
    CHECK(median({3, 1, 2}) == 2);
    CHECK(median({4, 1, 3, 2}) == doctest::Approx(2.5));
}

TEST_CASE("the regression recovers the cost of each feature") {
    constexpr double PER_CALL = 2, PER_UNIT = 3;
    std::vector<Sample> samples;
    for (int work = 1; work <= 30; ++work)
        samples.push_back({{1.0, 1.0 * work}, PER_CALL + PER_UNIT * work});

    const std::vector<double> weights = fitNonNegativeLasso(samples);

    CHECK(weights[0] == doctest::Approx(PER_CALL).epsilon(0.02));
    CHECK(weights[1] == doctest::Approx(PER_UNIT).epsilon(0.02));
}

TEST_CASE("the regression never returns a negative cost") {
    std::vector<Sample> samples;
    for (int work = 1; work <= 30; ++work) samples.push_back({{100.0, 1.0 * work}, 100.0 - work});

    for (const double weight : fitNonNegativeLasso(samples)) CHECK(weight >= 0);
}

TEST_CASE("a feature that is always zero gets zero weight") {
    std::vector<Sample> samples;
    for (int work = 1; work <= 12; ++work) samples.push_back({{1.0 * work, 0.0}, 1.0 * work});

    CHECK(fitNonNegativeLasso(samples)[1] == 0);
}

TEST_CASE("the conformal interval uses position (n + 1) times the confidence") {
    const double position = (19 + 1) * 0.9;
    std::vector<double> errors;
    for (int error = 19; error >= 1; --error) errors.push_back(error);

    CHECK(conformalQuantile(errors, 0.9).value() == position);
}

TEST_CASE("few examples cannot support a high confidence") {
    CHECK_FALSE(conformalQuantile({1, 2, 3}, 0.9).has_value());
}

#include <doctest/doctest.h>

#include <algorithm>

#include "core/board.hpp"
#include "core/speed.hpp"

using namespace boardcheck;

namespace {

ModelDescription modelWithMacs(std::int64_t macs) {
    Layer layer;
    layer.kernel = KernelType::StandardConvolution;
    layer.macs = macs;
    return {{}, {layer}};
}

}

TEST_CASE("the calibrated prediction adds the fixed cost and each layer's cost") {
    CalibratedSpeed speed;
    speed.overheadSeconds = 1;
    speed.secondsPerFeature[KernelType::StandardConvolution] = {0.5, 0.01, 0, 0, 0};
    speed.intervalFactor = 2;

    const TimeEstimate estimate = speed.estimate(modelWithMacs(100));

    CHECK(estimate.expectedSeconds == doctest::Approx(1 + 0.5 + 1));
    CHECK(estimate.fastestSeconds == doctest::Approx(1.25));
    CHECK(estimate.slowestSeconds == doctest::Approx(5));
}

TEST_CASE("with a single reference, the range is the config's margin") {
    const ReferenceSpeed speed{"teste", {{"modelo", 10, 100}}, 2};

    const TimeEstimate estimate = speed.estimate(modelWithMacs(10'000'000));

    CHECK(estimate.expectedSeconds == doctest::Approx(0.1));
    CHECK(estimate.fastestSeconds == doctest::Approx(0.05));
    CHECK(estimate.slowestSeconds == doctest::Approx(0.2));
}

TEST_CASE("with enough references, the range comes from their errors, equal on both sides") {
    ReferenceSpeed speed{"teste", {}, 1};
    for (const double milliseconds : {80, 85, 90, 95, 100, 105, 110, 115, 120}) {
        speed.references.push_back({"modelo", 10, milliseconds});
    }

    const TimeEstimate estimate = speed.estimate(modelWithMacs(10'000'000));

    CHECK(estimate.fastestSeconds < estimate.expectedSeconds);
    CHECK(estimate.expectedSeconds / estimate.fastestSeconds ==
          doctest::Approx(estimate.slowestSeconds / estimate.expectedSeconds));
}

TEST_CASE("the STM32 range contains Person Detection, left out of the references") {
    const BoardLibrary library = loadBoards(BOARDS_FOLDER);
    const std::pair<std::string, double> published[] = {
        {"STM32F446RE (Nucleo)", 0.254},
        {"STM32F746ZG (Nucleo)", 0.108},
        {"STM32F767ZI (Nucleo)", 0.108},
    };
    for (const auto& [name, seconds] : published) {
        const auto board = std::ranges::find(library.boards, name, &Board::name);
        REQUIRE(board != library.boards.end());
        const TimeEstimate estimate = estimateTime(*board->speed, modelWithMacs(7'157'888));
        CHECK_MESSAGE(estimate.fastestSeconds < seconds, name);
        CHECK_MESSAGE(estimate.slowestSeconds > seconds, name);
    }
}

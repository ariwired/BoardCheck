#include <doctest/doctest.h>

#include <limits>

#include "core/checks.hpp"

using namespace boardcheck;

namespace {

MemoryUse ramWithModel(std::int64_t modelBytes) { return {"RAM", 1200, 200, modelBytes}; }

TimeEstimate between(double fastest, double slowest) { return {fastest, fastest, slowest, ""}; }

Status speedStatus(const TimeEstimate& time) { return checkSpeed(time, 1.0, "").status; }

}

TEST_CASE("RAM is fine with room to spare, a warning when tight and a problem when it overflows") {
    CHECK(checkRam(ramWithModel(700)).status == Status::Ok);
    CHECK(checkRam(ramWithModel(701)).status == Status::Warning);
    CHECK(checkRam(ramWithModel(1000)).status == Status::Warning);
    CHECK(checkRam(ramWithModel(1001)).status == Status::Problem);
}

TEST_CASE("flash can be filled to the last byte, but not beyond it") {
    CHECK(checkFlash({"Flash", 1200, 200, 1000}).status == Status::Ok);
    CHECK(checkFlash({"Flash", 1200, 200, 1001}).status == Status::Problem);
}

TEST_CASE("speed compares the whole range with the limit") {
    CHECK(speedStatus(between(0.2, 0.9)) == Status::Ok);
    CHECK(speedStatus(between(0.9, 1.1)) == Status::Warning);
    CHECK(speedStatus(between(1.1, 2.0)) == Status::Problem);
    CHECK(checkSpeed(std::nullopt, 1.0, "no measurements").status == Status::Warning);
}

TEST_CASE("answers are compared output by output, relative to the largest value of each") {
    const ModelAnswers pc{{2, 1}, {100, 50, 0.01}};

    CHECK(checkSameAnswers(pc, pc).status == Status::Ok);
    CHECK(checkSameAnswers(pc, {{2, 1}, {100.5, 50, 0.01}}).status == Status::Ok);
    const ModelAnswers sameGapInTheSmallOutput{{2, 1}, {100, 50, 0.51}};
    CHECK(checkSameAnswers(pc, sameGapInTheSmallOutput).status == Status::Warning);
}

TEST_CASE("answers that are missing or not finite are reported") {
    const ModelAnswers pc{{1}, {1}};

    CHECK(checkSameAnswers(pc, {{2}, {1, 1}}).status == Status::Warning);
    CHECK(checkSameAnswers(pc, {{1}, {std::numeric_limits<double>::quiet_NaN()}}).status ==
          Status::Problem);
}

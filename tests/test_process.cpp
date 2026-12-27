/// @file
/// Uses the real microcontroller probe, compiled along with the tests, as the program to run.
#include <doctest/doctest.h>

#include <chrono>
#include <stop_token>
#include <string>

#include "core/helper_programs.hpp"
#include "core/process.hpp"

using namespace boardcheck;
using namespace std::chrono_literals;

namespace {

std::string probe() { return helperPath({HELPERS_FOLDER, {}, {}}, "boardcheck-micro"); }

}

TEST_CASE("the exit code and the error output come back separately") {
    const ProcessResult result = runProcess({probe()}, 30s);

    CHECK(result.exitCode == 2);
    CHECK_FALSE(result.succeeded());
    CHECK(result.output.empty());
    CHECK(result.errors.find("Usage: boardcheck-micro") == 0);
}

TEST_CASE("a program that does not exist is an error, not a result") {
    CHECK_THROWS_AS(runProcess({"boardcheck-does-not-exist"}, 30s), ProcessNotStarted);
}

TEST_CASE("a stopped program has no exit code") {
    std::stop_source stop;
    stop.request_stop();

    const ProcessResult result = runProcess({probe()}, 30s, stop.get_token());

    CHECK_FALSE(result.exitCode.has_value());
    CHECK_FALSE(result.succeeded());
}

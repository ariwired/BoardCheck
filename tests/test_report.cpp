#include <doctest/doctest.h>

#include <string>

#include "core/report.hpp"

using namespace boardcheck;

namespace {

Board boardWithSpeed() {
    return {"Test board", LinuxSpec{"cortex-a72", {1024}, 256},
            ReferenceSpeed{"source of the times", {{"model", 10, 100}}, 2}};
}

bool contains(const std::string& text, const std::string& part) {
    INFO(text);
    return text.find(part) != std::string::npos;
}

}

TEST_CASE("the verdict is the worst check, in any order, and skipped checks do not count") {
    Report report;
    report.checks = {{"a", Status::Problem, ""}, {"b", Status::Ok, ""}};
    CHECK(report.verdict() == Status::Problem);
    report.checks = {{"a", Status::Skipped, ""}, {"b", Status::Ok, ""}};
    CHECK(report.verdict() == Status::Ok);
}

TEST_CASE("the text report has every part that the test reached") {
    Layer layer;
    layer.operation = "FusedConv";
    layer.outputShape = {1, 8, 28, 28};
    Report report;
    report.checks = {{"RAM", Status::Warning, "It is tight."}};
    report.time = TimeEstimate{0.1, 0.2, 0.4, "Origin of the range."};
    report.model = ModelDescription{{}, {layer}};
    report.technicalLog = "error from the probe";

    const std::string text = writeReport(report, boardWithSpeed(), "model.onnx");

    CHECK(contains(text, "Test board"));
    CHECK(contains(text, "model.onnx"));
    CHECK(contains(text, "[WARNING] RAM\n    It is tight."));
    CHECK(contains(text, "\nSpeed\n---"));
    CHECK(contains(text, "Range:    100 ms to 400 ms"));
    CHECK(contains(text, "source of the times"));
    CHECK(contains(text, "FusedConv"));
    CHECK(contains(text, "1 x 8 x 28 x 28"));
    CHECK(contains(text, "error from the probe"));
}

TEST_CASE("the text report leaves out what the test did not reach") {
    const std::string text = writeReport({}, boardWithSpeed(), "model.onnx");

    CHECK_FALSE(contains(text, "Speed"));
    CHECK_FALSE(contains(text, "Layers"));
    CHECK_FALSE(contains(text, "Technical details"));
}

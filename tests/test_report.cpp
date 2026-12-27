#include <doctest/doctest.h>

#include <string>

#include "core/report.hpp"

using namespace boardcheck;

namespace {

Board boardWithSpeed() {
    return {"Placa de teste", LinuxSpec{"cortex-a72", {1024}, 256},
            ReferenceSpeed{"fonte dos tempos", {{"modelo", 10, 100}}, 2}};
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
    report.checks = {{"Memória RAM", Status::Warning, "Está apertado."}};
    report.time = TimeEstimate{0.1, 0.2, 0.4, "Origem da faixa."};
    report.model = ModelDescription{{}, {layer}};
    report.technicalLog = "erro da sonda";

    const std::string text = writeReport(report, boardWithSpeed(), "modelo.onnx");

    CHECK(contains(text, "Placa de teste"));
    CHECK(contains(text, "modelo.onnx"));
    CHECK(contains(text, "[ATENÇÃO] Memória RAM\n    Está apertado."));
    CHECK(contains(text, "\nVelocidade\n---"));
    CHECK(contains(text, "Faixa:    100 ms a 400 ms"));
    CHECK(contains(text, "fonte dos tempos"));
    CHECK(contains(text, "FusedConv"));
    CHECK(contains(text, "1 x 8 x 28 x 28"));
    CHECK(contains(text, "erro da sonda"));
}

TEST_CASE("the text report leaves out what the test did not reach") {
    const std::string text = writeReport({}, boardWithSpeed(), "modelo.onnx");

    CHECK_FALSE(contains(text, "Velocidade"));
    CHECK_FALSE(contains(text, "Camadas"));
    CHECK_FALSE(contains(text, "Detalhes técnicos"));
}

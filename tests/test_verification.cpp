/// @file
/// Uses the real microcontroller probe, compiled along with the tests.
#include <doctest/doctest.h>

#include "core/verification.hpp"

using namespace boardcheck;

namespace {

constexpr double POWER_MW = 100;

Board chip(int ramKb, int externalRamKb = 0) {
    MicrocontrollerSpec spec;
    spec.flashKb = 1024;
    spec.ramKb = ramKb;
    spec.externalRamKb = externalRamKb;
    spec.activePowerMw = POWER_MW;
    return {"Test chip", spec, ReferenceSpeed{"test", {{"model", 1, 100}}, 2}};
}

Report verifyModel(const Board& board, const std::string& model) {
    const VerificationRequest request{board, std::filesystem::path(MODELS_FOLDER) / model, 1.0};
    return verify(request, {HELPERS_FOLDER, [](const std::string&) {}, {}});
}

}

TEST_CASE("a small model fits a common chip") {
    const Report report = verifyModel(chip(320), "micro_speech_quantized.tflite");

    CHECK(report.verdict() == Status::Ok);
    REQUIRE(report.time);
    CHECK(*report.energyMillijoules == doctest::Approx(POWER_MW * report.time->expectedSeconds));
}

TEST_CASE("missing RAM is a problem, and with PSRAM it becomes a warning") {
    CHECK(verifyModel(chip(4), "micro_speech_quantized.tflite").verdict() == Status::Problem);
    CHECK(verifyModel(chip(4, 8192), "micro_speech_quantized.tflite").verdict() == Status::Warning);
}

TEST_CASE("the user's program and the vendor's routines take part of the memories") {
    Board board = chip(320);
    const Report alone = verifyModel(board, "micro_speech_quantized.tflite");
    auto& spec = std::get<MicrocontrollerSpec>(board.spec);
    spec.firmwareFlashKb = 128;
    spec.firmwareRamKb = 64;
    spec.acceleratorScratchKb = 60;

    const Report shared = verifyModel(board, "micro_speech_quantized.tflite");

    REQUIRE(shared.memories.size() == 2);
    CHECK(shared.memories[0].availableBytes() == (1024 - 128) * 1024);
    CHECK(shared.memories[1].availableBytes() == (320 - 64) * 1024);
    CHECK(shared.memories[1].modelBytes == alone.memories[1].modelBytes + 60 * 1024);
}

TEST_CASE("a file that is not a model is a problem, with the reason in the report") {
    const Report report = verifyModel(chip(320), "../CMakeLists.txt");

    CHECK(report.verdict() == Status::Problem);
    CHECK(report.technicalLog.find("not a valid .tflite model") != std::string::npos);
}

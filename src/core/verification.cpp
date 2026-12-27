#include "core/verification.hpp"

#include <chrono>
#include <optional>

#include "core/checks.hpp"
#include "core/emulation.hpp"
#include "core/helper_programs.hpp"
#include "core/temporary.hpp"
#include "core/text.hpp"

namespace boardcheck {

namespace {

using namespace std::chrono_literals;

constexpr std::int64_t KB = 1024;
constexpr std::int64_t MB = 1024 * KB;
constexpr auto PROBE_TIMEOUT = 10min;

constexpr double ONNX_RUNTIME_MB = 28;

/// Adds the memory that a C++ program with ONNX Runtime 1.23.2 takes before it opens a model. Of
/// its 28 MB, 16 were measured on Linux. The other 12 are slack, because Windows counted about 10
/// MB less than emulated ARM64 for the same models.
MemoryUse linuxRamUse(const VerificationRequest& request, double modelMemoryMb) {
    const double neededMb = ONNX_RUNTIME_MB + modelMemoryMb;
    return {"RAM", request.ramMb * MB, request.board.linux()->systemReservedMb * MB,
            static_cast<std::int64_t>(neededMb * static_cast<double>(MB))};
}

Report verifyOnLinuxBoard(const VerificationRequest& request, const VerificationContext& context) {
    const std::string probe = helperPath(context, "boardcheck-probe");
    const std::string model = pathToUtf8(request.modelPath);
    const std::string imageSize = std::to_string(request.imageSize);
    const TemporaryFolder folder;
    Report report;

    context.onProgress("Reading the model's layers");
    const ProcessResult description =
        runHelper({probe, "describe", model, imageSize}, PROBE_TIMEOUT, context);
    if (!description.succeeded()) {
        report.checks.push_back({"Model", Status::Problem,
                                 "ONNX Runtime could not run this file, not even on the PC."});
        report.technicalLog = description.errors;
        return report;
    }
    report.model = parseModelDescription(nlohmann::json::parse(description.output));

    context.onProgress("Measuring the memory on the PC");
    const std::filesystem::path pcAnswersFile = folder.path() / "pc.bin";
    const ProcessResult run = runHelper({probe, "run", model, imageSize, pathToUtf8(pcAnswersFile)},
                                        PROBE_TIMEOUT, context);
    if (!run.succeeded()) {
        throw VerificationError("The probe stopped in the middle of the measurement:\n" +
                                run.errors);
    }
    const ProbeMeasurement pc = readMeasurement(run.output, pcAnswersFile);
    const MemoryUse ram = linuxRamUse(request, pc.modelMemoryMb);
    report.memories = {ram};
    report.checks.push_back(checkRam(ram));

    if (request.emulateCpu) {
        const EmulationResult emulation =
            checkOnEmulatedCpu(request, pc.answers, folder.path(), context);
        report.checks.insert(report.checks.end(), emulation.checks.begin(), emulation.checks.end());
        report.technicalLog = emulation.technicalLog;
    } else {
        report.checks.push_back({"Processor", Status::Skipped,
                                 "Not tested. Select \"Emulate the processor\" to check that the "
                                 "board runs every instruction (needs Docker)."});
    }

    if (request.board.speed && report.model->macs() > 0) {
        report.time = estimateTime(*request.board.speed, *report.model);
    }
    const std::string reasonForNoEstimate =
        request.board.speed
            ? "could not count this model's operations."
            : "this board's config has no measurements. Run boardcheck-calibrate on it.";
    report.checks.push_back(checkSpeed(report.time, request.acceptedSeconds, reasonForNoEstimate));
    return report;
}

/// Empty when the system cannot run 32-bit programs. The program then fails without a message,
/// because it did not even open the model.
std::optional<ProcessResult> tryMicroProbe32(const std::string& model,
                                             const VerificationContext& context) {
    const std::string program = helperPath(context, "boardcheck-micro32");
    if (!std::filesystem::exists(pathFromUtf8(program))) return std::nullopt;
    try {
        const ProcessResult result = runHelper({program, model}, PROBE_TIMEOUT, context);
        const bool openedTheModel = result.succeeded() || !result.errors.empty();
        return openedTheModel ? std::optional(result) : std::nullopt;
    } catch (const VerificationError&) {
        return std::nullopt;
    }
}

/// Prefers the 32-bit version, which measures memory with pointers as large as the chip's. The
/// 64-bit version counts a few KB more.
ProcessResult runMicroProbe(const std::string& model, const VerificationContext& context) {
    if (const auto result = tryMicroProbe32(model, context)) return *result;
    return runHelper({helperPath(context, "boardcheck-micro"), model}, PROBE_TIMEOUT, context);
}

/// Energy follows time, because a microcontroller's power barely changes from one model to another
/// (Banbury et al., MicroNets, 2021).
std::optional<double> predictEnergy(const MicrocontrollerSpec& spec, const TimeEstimate& time) {
    if (!spec.activePowerMw) return std::nullopt;
    return *spec.activePowerMw * time.expectedSeconds;
}

std::string reasonForNoMicrocontrollerEstimate(const Board& board, bool usesInt8) {
    if (!board.speed) return "this board's config has no measurements.";
    if (!usesInt8) {
        return "the model is not in int8. Quantize it: in float it is much slower.";
    }
    return "could not count this model's operations.";
}

Report verifyOnMicrocontroller(const VerificationRequest& request,
                               const VerificationContext& context) {
    const MicrocontrollerSpec& spec = *request.board.microcontroller();
    Report report;

    const auto modelBytes =
        static_cast<std::int64_t>(std::filesystem::file_size(request.modelPath));
    const MemoryUse flash{"Flash", spec.flashKb * KB, spec.firmwareFlashKb * KB, modelBytes};
    report.memories = {flash};

    context.onProgress("Running on TensorFlow Lite Micro");
    const ProcessResult result = runMicroProbe(pathToUtf8(request.modelPath), context);
    if (!result.succeeded()) {
        report.checks = {{"Operations", Status::Problem,
                          "TensorFlow Lite Micro could not load or run the model. "
                          "The reason is in the report."},
                         checkFlash(flash)};
        report.technicalLog = result.errors;
        return report;
    }
    const nlohmann::json measurement = nlohmann::json::parse(result.output);
    report.model = parseModelDescription(measurement);

    const std::int64_t arenaBytes = measurement.at("persistent_bytes").get<std::int64_t>() +
                                    measurement.at("non_persistent_bytes").get<std::int64_t>() +
                                    spec.acceleratorScratchKb * KB;
    const MemoryUse ram{"RAM", spec.ramKb * KB, spec.firmwareRamKb * KB, arenaBytes};
    report.memories.push_back(ram);

    const bool usesInt8 = measurement.at("uses_int8");
    if (request.board.speed && usesInt8 && report.model->macs() > 0) {
        report.time = estimateTime(*request.board.speed, *report.model);
        report.energyMillijoules = predictEnergy(spec, *report.time);
    }

    report.checks = {
        {"Operations", Status::Ok, "TensorFlow Lite Micro knows every operation in the model."},
        checkFlash(flash),
        checkMicrocontrollerRam(ram, spec),
        checkSpeed(report.time, request.acceptedSeconds,
                   reasonForNoMicrocontrollerEstimate(request.board, usesInt8)),
    };
    return report;
}

}

std::vector<std::string> acceptedExtensions(const Board& board) {
    return {board.linux() ? ".onnx" : ".tflite"};
}

Report verify(const VerificationRequest& request, const VerificationContext& context) {
    return request.board.linux() ? verifyOnLinuxBoard(request, context)
                                 : verifyOnMicrocontroller(request, context);
}

}

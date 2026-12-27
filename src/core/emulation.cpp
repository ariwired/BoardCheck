#include "core/emulation.hpp"

#include <algorithm>
#include <chrono>

#include "core/checks.hpp"
#include "core/helper_programs.hpp"
#include "core/process.hpp"
#include "core/text.hpp"

namespace boardcheck {

namespace {

using namespace std::chrono_literals;

constexpr const char* EMULATION_IMAGE = "debian:trixie-slim";
constexpr const char* ARM_PLATFORM = "linux/arm64";
constexpr const char* ANSWERS_FILE = "board.bin";

constexpr auto DOCKER_COMMAND_TIMEOUT = 30s;
constexpr auto DOWNLOAD_TIMEOUT = 5min;
constexpr auto EMULATION_TIMEOUT = 45min;

constexpr long DOCKER_CANNOT_START = 125;
constexpr long ILLEGAL_INSTRUCTION = 128 + 4;
constexpr long KILLED = 128 + 9;

void requireDocker(const VerificationContext& context) {
    ProcessResult result;
    try {
        result = runProcess({"docker", "info"}, DOCKER_COMMAND_TIMEOUT, context.stop);
    } catch (const ProcessNotStarted&) {
        throw VerificationError(
            "To emulate the processor, install Docker Desktop. "
            "Without it, clear \"Emulate the processor\" and test the rest.");
    }
    if (context.stop.stop_requested()) throw VerificationCancelled();
    if (!result.succeeded()) {
        throw VerificationError(
            "Docker is not responding. Open Docker Desktop and try again, "
            "or clear \"Emulate the processor\".");
    }
}

/// Done before the test, so that the first download does not count as test time. Any ARM64 Linux
/// with glibc works as the image, because the probe and ONNX Runtime come with BoardCheck.
void downloadImageOnce(const VerificationContext& context) {
    const ProcessResult inspection =
        runHelper({"docker", "image", "inspect", EMULATION_IMAGE}, DOCKER_COMMAND_TIMEOUT, context);
    if (inspection.succeeded()) return;

    context.onProgress("Downloading the board's Linux (first time only)");
    const ProcessResult download = runHelper(
        {"docker", "pull", "--platform", ARM_PLATFORM, EMULATION_IMAGE}, DOWNLOAD_TIMEOUT, context);
    if (!download.succeeded()) {
        throw VerificationError("Could not download the board's Linux:\n" + download.errors);
    }
}

std::string volume(const std::filesystem::path& folder, const std::string& target) {
    return pathToUtf8(std::filesystem::absolute(folder)) + ":" + target;
}

/// With --init, the exit code tells which signal ended the probe. Equal memory limits turn swap
/// off, because on an SD card it would be too slow to count on.
std::vector<std::string> emulationCommand(const VerificationRequest& request,
                                          const std::string& containerName,
                                          const std::filesystem::path& workFolder,
                                          const VerificationContext& context) {
    const LinuxSpec& spec = *request.board.linux();
    const std::string memory = std::to_string(request.ramMb - spec.systemReservedMb) + "m";
    return {
        "docker",
        "run",
        "--rm",
        "--name",
        containerName,
        "--init",
        "--platform",
        ARM_PLATFORM,
        "--env",
        "QEMU_CPU=" + spec.cpu,
        "--memory",
        memory,
        "--memory-swap",
        memory,
        "--volume",
        volume(context.helpersFolder / "arm64", "/boardcheck:ro"),
        "--volume",
        volume(request.modelPath.parent_path(), "/model:ro"),
        "--volume",
        volume(workFolder, "/output"),
        EMULATION_IMAGE,
        "/boardcheck/boardcheck-probe",
        "run",
        "/model/" + pathToUtf8(request.modelPath.filename()),
        std::to_string(request.imageSize),
        std::string("/output/") + ANSWERS_FILE,
    };
}

/// Kills the container by its name when the test stops, because ending the "docker run" command
/// does not end the container. The time limit is long because emulation translates every
/// instruction.
ProcessResult runEmulatedProbe(const VerificationRequest& request,
                               const std::filesystem::path& workFolder,
                               const VerificationContext& context) {
    const std::string containerName = pathToUtf8(workFolder.filename());
    ProcessResult result = runProcess(emulationCommand(request, containerName, workFolder, context),
                                      EMULATION_TIMEOUT, context.stop);
    if (!result.exitCode) {
        runProcess({"docker", "kill", containerName}, DOCKER_COMMAND_TIMEOUT);
    }
    if (context.stop.stop_requested()) throw VerificationCancelled();
    if (result.exitCode == DOCKER_CANNOT_START) {
        throw VerificationError("Docker did not start the test:\n" + result.errors);
    }
    return result;
}

/// Docker returns 128 + n when signal n ended the program.
std::string explainFailure(const ProcessResult& result) {
    if (!result.exitCode) return "The model did not finish within the test's time limit.";
    if (result.exitCode == ILLEGAL_INSTRUCTION) {
        return "It uses an instruction that this processor does not have (Illegal instruction).";
    }
    if (result.exitCode == KILLED) {
        return "Out of memory: the system ended the model before it answered.";
    }
    return "The model stopped with an error. See the technical details in the report.";
}

Check checkEmulatedCpu(const std::string& cpu, int partThatRan) {
    const std::string title = "Processor";
    const auto expected = std::ranges::find(EMULATED_CPUS, cpu, &EmulatedCpu::name);
    if (partThatRan == expected->part) {
        return {title, Status::Ok, "Loaded and answered on an emulated " + cpu + "."};
    }
    return {title, Status::Warning,
            "It ran, but this Docker did not imitate the " + cpu +
                ". It may use instructions that the board does not have."};
}

}

EmulationResult checkOnEmulatedCpu(const VerificationRequest& request,
                                   const ModelAnswers& pcAnswers,
                                   const std::filesystem::path& workFolder,
                                   const VerificationContext& context) {
    const std::string& cpu = request.board.linux()->cpu;
    context.onProgress("Preparing Docker");
    requireDocker(context);
    downloadImageOnce(context);

    context.onProgress("Running on the emulated " + cpu + " (large models take minutes)");
    const ProcessResult result = runEmulatedProbe(request, workFolder, context);
    if (!result.succeeded()) {
        return {{{"Processor", Status::Problem, explainFailure(result)}}, result.errors};
    }

    const ProbeMeasurement board = readMeasurement(result.output, workFolder / ANSWERS_FILE);
    return {{checkEmulatedCpu(cpu, board.cpuPart), checkSameAnswers(pcAnswers, board.answers)}, ""};
}

}

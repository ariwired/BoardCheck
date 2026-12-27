/// @file
/// The helper programs that load the model: boardcheck-probe and boardcheck-micro.
///
/// They are separate programs so that a broken model crashes the helper, not the window.
#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

#include "core/model.hpp"
#include "core/process.hpp"
#include "core/verification.hpp"

namespace boardcheck {

/// What `boardcheck-probe run` measured, on the PC or on the emulated board. `cpuPart` is the code
/// of the processor that ran it, or zero on the PC.
struct ProbeMeasurement {
    double modelMemoryMb = 0;
    int cpuPart = 0;
    ModelAnswers answers;
};

/// `json` is what the probe printed; `answersFile` is the file it wrote.
ProbeMeasurement readMeasurement(const std::string& json, const std::filesystem::path& answersFile);

/// Path of a helper program, with the suffix that the system uses (.exe on Windows).
std::string helperPath(const VerificationContext& context, const std::string& name);

/// Runs a program to the end. Throws VerificationCancelled if the user stops the test, and
/// VerificationError if the program is missing.
ProcessResult runHelper(const std::vector<std::string>& command, std::chrono::seconds timeout,
                        const VerificationContext& context);

}

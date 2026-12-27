/// @file
/// Runs the model on the board's processor, imitated by QEMU inside Docker.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "core/model.hpp"
#include "core/report.hpp"
#include "core/verification.hpp"

namespace boardcheck {

/// What running the model on the imitated processor showed. `technicalLog` is the probe's error
/// output, and stays empty if the model ran.
struct EmulationResult {
    std::vector<Check> checks;
    std::string technicalLog;
};

/// Only for Linux boards. `workFolder` must exist; the emulated board writes its answers there.
/// Throws VerificationError if Docker is missing or not responding.
EmulationResult checkOnEmulatedCpu(const VerificationRequest& request,
                                   const ModelAnswers& pcAnswers,
                                   const std::filesystem::path& workFolder,
                                   const VerificationContext& context);

}

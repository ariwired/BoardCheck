/// @file
/// The test of one model on one board. Start reading the project here.
#pragma once

#include <filesystem>
#include <functional>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <vector>

#include "core/board.hpp"
#include "core/report.hpp"

namespace boardcheck {

/// What to test and under which conditions.
struct VerificationRequest {
    Board board;
    std::filesystem::path modelPath;
    double acceptedSeconds = 1;

    /// Only for Linux boards.
    int ramMb = 0;
    int imageSize = 224;      ///< Used when the model accepts images of any size.
    bool emulateCpu = false;  ///< Needs Docker.
};

/// Something other than the model prevented the test: a missing file, Docker not running, etc.
class VerificationError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// The user pressed Stop.
class VerificationCancelled : public std::exception {};

/// What the test needs from whoever starts it.
struct VerificationContext {
    std::filesystem::path helpersFolder;                 ///< Where the helper programs are.
    std::function<void(const std::string&)> onProgress;  ///< Receives the name of each step.
    std::stop_token stop;
};

/// File extensions the board accepts, with the dot.
std::vector<std::string> acceptedExtensions(const Board& board);

/// Runs every check and returns what came out. A model that does not fit is a result, not an
/// error. Throws VerificationError or VerificationCancelled if the test could not finish.
Report verify(const VerificationRequest& request, const VerificationContext& context);

}

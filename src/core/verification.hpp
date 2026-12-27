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
///
/// The RAM, the image size and the emulation only apply to Linux boards. `imageSize` is the side
/// used when the model accepts images of any size, and `emulateCpu` needs Docker.
struct VerificationRequest {
    Board board;
    std::filesystem::path modelPath;
    double acceptedSeconds = 1;
    int ramMb = 0;
    int imageSize = 224;
    bool emulateCpu = false;
};

/// Something other than the model prevented the test: a missing file, Docker not running, etc.
class VerificationError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// The user pressed Stop.
class VerificationCancelled : public std::exception {};

/// What the test needs from whoever starts it: where the helper programs are, a function that
/// receives the name of each step, and a way to stop.
struct VerificationContext {
    std::filesystem::path helpersFolder;
    std::function<void(const std::string&)> onProgress;
    std::stop_token stop;
};

/// File extensions the board accepts, with the dot.
std::vector<std::string> acceptedExtensions(const Board& board);

/// Runs every check and returns what came out. A model that does not fit is a result, not an
/// error. Throws VerificationError or VerificationCancelled if the test could not finish.
Report verify(const VerificationRequest& request, const VerificationContext& context);

}

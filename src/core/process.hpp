/// @file
/// Runs other programs (the helpers and Docker) without opening a terminal window.
#pragma once

#include <chrono>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <vector>

namespace boardcheck {

/// How a program ended and what it wrote. `exitCode` is empty when the program did not finish,
/// because it ran out of time or the user stopped it.
struct ProcessResult {
    std::optional<long> exitCode;
    std::string output;
    std::string errors;

    bool succeeded() const { return exitCode == 0; }
};

/// The program does not exist or could not be opened.
class ProcessNotStarted : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// The first item of `command` is the program. All text is UTF-8.
ProcessResult runProcess(const std::vector<std::string>& command, std::chrono::seconds timeout,
                         std::stop_token stop = {});

}

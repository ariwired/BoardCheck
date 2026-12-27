/// @file
/// The result of a test: what was checked and what came out.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/board.hpp"
#include "core/model.hpp"
#include "core/speed.hpp"

namespace boardcheck {

/// Ordered by severity: the verdict is the worst item. Skipped items do not affect it.
enum class Status { Skipped, Ok, Warning, Problem };

/// One item of the report, with the reason for its status.
struct Check {
    std::string title;
    Status status;
    std::string explanation;
};

/// How much of one of the board's memories the model takes.
struct MemoryUse {
    std::string name;
    std::int64_t totalBytes = 0;
    std::int64_t reservedBytes = 0;  ///< System or user program.
    std::int64_t modelBytes = 0;

    /// What is left for the model.
    std::int64_t availableBytes() const { return totalBytes - reservedBytes; }
};

/// Everything a test found out. What the test did not reach stays empty.
struct Report {
    std::vector<Check> checks;
    std::vector<MemoryUse> memories;
    std::optional<ModelDescription> model;
    std::optional<TimeEstimate> time;
    std::optional<double> energyMillijoules;  ///< Per image.
    std::string technicalLog;

    /// The worst status among the checks.
    Status verdict() const;
};

std::string verdictText(Status verdict);  ///< For the whole test.
std::string statusText(Status status);    ///< For a single check.

/// The report as plain text, to save or to paste into a forum question.
std::string writeReport(const Report& report, const Board& board, const std::string& modelName);

}

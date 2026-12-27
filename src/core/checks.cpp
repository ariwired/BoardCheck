#include "core/checks.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>

#include "core/text.hpp"

namespace boardcheck {

namespace {

constexpr double COMFORTABLE_MEMORY_FRACTION = 0.7;
constexpr double ACCEPTED_RELATIVE_DIFFERENCE = 0.01;

constexpr const char* RAM_TITLE = "RAM";

/// Above the comfortable share of the free memory, little is left for the camera, the images and
/// the user's program, so the model fits with a warning.
Status ramStatus(const MemoryUse& ram) {
    const double fraction =
        static_cast<double>(ram.modelBytes) / static_cast<double>(ram.availableBytes());
    if (fraction > 1) return Status::Problem;
    return fraction > COMFORTABLE_MEMORY_FRACTION ? Status::Warning : Status::Ok;
}

std::string describeMemory(const MemoryUse& memory) {
    return "Needs " + formatBytes(memory.modelBytes) + ", with " +
           formatBytes(memory.availableBytes()) + " free.";
}

/// Largest gap between two sets of values, relative to the largest expected value. When every
/// expected value is zero, it is the absolute gap.
double relativeDifference(std::span<const double> expected, std::span<const double> actual) {
    double scale = 0, difference = 0;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        scale = std::max(scale, std::abs(expected[i]));
        difference = std::max(difference, std::abs(expected[i] - actual[i]));
    }
    return scale > 0 ? difference / scale : difference;
}

double largestDifference(const ModelAnswers& pc, const ModelAnswers& board) {
    double largest = 0;
    std::size_t first = 0;
    for (const std::size_t size : pc.outputSizes) {
        const auto expected = std::span(pc.values).subspan(first, size);
        const auto actual = std::span(board.values).subspan(first, size);
        largest = std::max(largest, relativeDifference(expected, actual));
        first += size;
    }
    return largest;
}

}

Check checkFlash(const MemoryUse& flash) {
    const bool fits = flash.modelBytes <= flash.availableBytes();
    return {"Flash memory", fits ? Status::Ok : Status::Problem, describeMemory(flash)};
}

Check checkRam(const MemoryUse& ram) { return {RAM_TITLE, ramStatus(ram), describeMemory(ram)}; }

Check checkMicrocontrollerRam(const MemoryUse& ram, const MicrocontrollerSpec& spec) {
    const bool fitsOnlyOutside = ramStatus(ram) == Status::Problem &&
                                 ram.modelBytes <= std::int64_t{spec.externalRamKb} * 1024;
    if (!fitsOnlyOutside) return checkRam(ram);
    return {RAM_TITLE, Status::Warning,
            describeMemory(ram) +
                " It only fits in the external RAM (PSRAM), which is slower: "
                "the real time will be longer than predicted."};
}

Check checkSpeed(const std::optional<TimeEstimate>& time, double acceptedSeconds,
                 const std::string& reasonForNoEstimate) {
    const std::string title = "Speed";
    if (!time) return {title, Status::Warning, "No prediction: " + reasonForNoEstimate};

    const std::string expected = "Should take between " + formatSeconds(time->fastestSeconds) +
                                 " and " + formatSeconds(time->slowestSeconds) + " per image";
    const std::string limit = "your limit of " + formatSeconds(acceptedSeconds) + ".";
    if (time->slowestSeconds <= acceptedSeconds) {
        return {title, Status::Ok, expected + ", within " + limit};
    }
    if (time->fastestSeconds > acceptedSeconds) {
        return {title, Status::Problem, expected + ", above " + limit};
    }
    return {title, Status::Warning, expected + ": it may exceed " + limit};
}

Check checkSameAnswers(const ModelAnswers& pc, const ModelAnswers& board) {
    const std::string title = "Same answer";
    if (pc.outputSizes != board.outputSizes) {
        return {title, Status::Warning,
                "The PC and the board returned different numbers of results."};
    }
    const bool allFinite =
        std::ranges::all_of(board.values, [](double value) { return std::isfinite(value); });
    if (!allFinite) {
        return {title, Status::Problem, "An output on the board came out as NaN or infinity."};
    }

    const double difference = largestDifference(pc, board);
    const std::string amount = formatPercent(difference);
    if (difference <= ACCEPTED_RELATIVE_DIFFERENCE) {
        return {title, Status::Ok,
                "The largest difference between PC and board was " + amount + "."};
    }
    return {title, Status::Warning,
            "The answers differ by up to " + amount +
                ". Measure the accuracy on the board before trusting the model."};
}

}

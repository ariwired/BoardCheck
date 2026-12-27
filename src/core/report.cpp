#include "core/report.hpp"

#include <algorithm>
#include <sstream>

#include "core/text.hpp"

namespace boardcheck {

namespace {

void writeHeading(std::ostringstream& output, const std::string& title) {
    output << '\n' << title << '\n' << std::string(64, '-') << '\n';
}

void writeLayers(std::ostringstream& output, const ModelDescription& model) {
    writeHeading(output, "Layers (operation | MACs | working memory | output)");
    for (const Layer& layer : model.layers) {
        output << layer.operation << " | " << formatMacs(layer.macs) << " | "
               << formatBytes(layer.workingBytes()) << " | " << formatShape(layer.outputShape)
               << '\n';
    }
}

}

Status Report::verdict() const {
    Status worst = Status::Ok;
    for (const Check& check : checks) worst = std::max(worst, check.status);
    return worst;
}

std::string verdictText(Status verdict) {
    switch (verdict) {
        case Status::Skipped:
        case Status::Ok: return "Fits the board";
        case Status::Warning: return "Fits, with caveats";
        case Status::Problem: return "Does not fit this board";
    }
    return "";
}

std::string statusText(Status status) {
    switch (status) {
        case Status::Skipped: return "NOT TESTED";
        case Status::Ok: return "OK";
        case Status::Warning: return "WARNING";
        case Status::Problem: return "PROBLEM";
    }
    return "";
}

std::string writeReport(const Report& report, const Board& board, const std::string& modelName) {
    std::ostringstream output;
    output << "BoardCheck report\n" << std::string(64, '=') << '\n';
    output << "Board:   " << board.name << '\n';
    output << "Model:   " << modelName << '\n';
    output << "Verdict: " << verdictText(report.verdict()) << '\n';

    writeHeading(output, "Checks");
    for (const Check& check : report.checks) {
        output << '[' << statusText(check.status) << "] " << check.title << "\n    "
               << check.explanation << '\n';
    }
    if (report.time) {
        writeHeading(output, "Speed");
        output << "Expected: " << formatSeconds(report.time->expectedSeconds) << " per image\n"
               << "Range:    " << formatSeconds(report.time->fastestSeconds) << " to "
               << formatSeconds(report.time->slowestSeconds) << '\n'
               << report.time->basis << '\n'
               << "Source:   " << speedSource(*board.speed) << '\n';
    }
    if (report.model) writeLayers(output, *report.model);
    if (!report.technicalLog.empty()) {
        writeHeading(output, "Technical details");
        output << report.technicalLog << '\n';
    }
    return output.str();
}

}

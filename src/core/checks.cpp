#include "core/checks.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>

#include "core/text.hpp"

namespace boardcheck {

namespace {

/// Above this share of the free memory, little is left for the camera, images and user program.
constexpr double COMFORTABLE_MEMORY_FRACTION = 0.7;
/// Differences up to this size come from how each processor rounds numbers.
constexpr double ACCEPTED_RELATIVE_DIFFERENCE = 0.01;

constexpr const char* RAM_TITLE = "Memória RAM";

Status ramStatus(const MemoryUse& ram) {
    const double fraction =
        static_cast<double>(ram.modelBytes) / static_cast<double>(ram.availableBytes());
    if (fraction > 1) return Status::Problem;
    return fraction > COMFORTABLE_MEMORY_FRACTION ? Status::Warning : Status::Ok;
}

std::string describeMemory(const MemoryUse& memory) {
    return "Precisa de " + formatBytes(memory.modelBytes) + " e há " +
           formatBytes(memory.availableBytes()) + " livres.";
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
    return {"Memória flash", fits ? Status::Ok : Status::Problem, describeMemory(flash)};
}

Check checkRam(const MemoryUse& ram) { return {RAM_TITLE, ramStatus(ram), describeMemory(ram)}; }

Check checkMicrocontrollerRam(const MemoryUse& ram, const MicrocontrollerSpec& spec) {
    const bool fitsOnlyOutside = ramStatus(ram) == Status::Problem &&
                                 ram.modelBytes <= std::int64_t{spec.externalRamKb} * 1024;
    if (!fitsOnlyOutside) return checkRam(ram);
    return {RAM_TITLE, Status::Warning,
            describeMemory(ram) +
                " Só cabe na RAM externa (PSRAM), que é mais lenta: "
                "o tempo real vai passar do previsto."};
}

Check checkSpeed(const std::optional<TimeEstimate>& time, double acceptedSeconds,
                 const std::string& reasonForNoEstimate) {
    const std::string title = "Velocidade";
    if (!time) return {title, Status::Warning, "Sem previsão: " + reasonForNoEstimate};

    const std::string expected = "Deve levar entre " + formatSeconds(time->fastestSeconds) + " e " +
                                 formatSeconds(time->slowestSeconds) + " por imagem";
    const std::string limit = "seu limite de " + formatSeconds(acceptedSeconds) + ".";
    if (time->slowestSeconds <= acceptedSeconds) {
        return {title, Status::Ok, expected + ", dentro do " + limit};
    }
    if (time->fastestSeconds > acceptedSeconds) {
        return {title, Status::Problem, expected + ", acima do " + limit};
    }
    return {title, Status::Warning, expected + ": pode passar do " + limit};
}

Check checkSameAnswers(const ModelAnswers& pc, const ModelAnswers& board) {
    const std::string title = "Mesma resposta";
    if (pc.outputSizes != board.outputSizes) {
        return {title, Status::Warning, "PC e placa devolveram números diferentes de resultados."};
    }
    const bool allFinite =
        std::ranges::all_of(board.values, [](double value) { return std::isfinite(value); });
    if (!allFinite) {
        return {title, Status::Problem, "Uma saída na placa veio como NaN ou infinito."};
    }

    const double difference = largestDifference(pc, board);
    const std::string amount = formatPercent(difference);
    if (difference <= ACCEPTED_RELATIVE_DIFFERENCE) {
        return {title, Status::Ok, "A maior diferença entre PC e placa foi de " + amount + "."};
    }
    return {title, Status::Warning,
            "As respostas diferem em até " + amount +
                ". Meça a acurácia na placa antes de confiar no modelo."};
}

}

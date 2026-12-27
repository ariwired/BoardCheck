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
    writeHeading(output, "Camadas (operação | contas | memória de trabalho | saída)");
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
        case Status::Ok: return "Pode embarcar";
        case Status::Warning: return "Embarca, com ressalvas";
        case Status::Problem: return "Não embarca nesta placa";
    }
    return "";
}

std::string statusText(Status status) {
    switch (status) {
        case Status::Skipped: return "NÃO TESTADO";
        case Status::Ok: return "OK";
        case Status::Warning: return "ATENÇÃO";
        case Status::Problem: return "PROBLEMA";
    }
    return "";
}

std::string writeReport(const Report& report, const Board& board, const std::string& modelName) {
    std::ostringstream output;
    output << "Relatório do BoardCheck\n" << std::string(64, '=') << '\n';
    output << "Placa:    " << board.name << '\n';
    output << "Modelo:   " << modelName << '\n';
    output << "Veredito: " << verdictText(report.verdict()) << '\n';

    writeHeading(output, "Verificações");
    for (const Check& check : report.checks) {
        output << '[' << statusText(check.status) << "] " << check.title << "\n    "
               << check.explanation << '\n';
    }
    if (report.time) {
        writeHeading(output, "Velocidade");
        output << "Previsto: " << formatSeconds(report.time->expectedSeconds) << " por imagem\n"
               << "Faixa:    " << formatSeconds(report.time->fastestSeconds) << " a "
               << formatSeconds(report.time->slowestSeconds) << '\n'
               << report.time->basis << '\n'
               << "Fonte:    " << speedSource(*board.speed) << '\n';
    }
    if (report.model) writeLayers(output, *report.model);
    if (!report.technicalLog.empty()) {
        writeHeading(output, "Detalhes técnicos");
        output << report.technicalLog << '\n';
    }
    return output.str();
}

}

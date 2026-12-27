#include "core/helper_programs.hpp"

#include <fstream>

#include "core/text.hpp"

namespace boardcheck {

namespace {

#ifdef _WIN32
constexpr const char* PROGRAM_SUFFIX = ".exe";
#else
constexpr const char* PROGRAM_SUFFIX = "";
#endif

}

ProbeMeasurement readMeasurement(const std::string& json,
                                 const std::filesystem::path& answersFile) {
    const nlohmann::json fields = nlohmann::json::parse(json);
    ProbeMeasurement measurement;
    measurement.modelMemoryMb = fields.at("model_memory_mb");
    measurement.cpuPart = fields.at("cpu_part");
    measurement.answers.outputSizes = fields.at("output_sizes").get<std::vector<std::size_t>>();

    std::ifstream file(answersFile, std::ios::binary);
    for (double value = 0; file.read(reinterpret_cast<char*>(&value), sizeof value);) {
        measurement.answers.values.push_back(value);
    }
    return measurement;
}

std::string helperPath(const VerificationContext& context, const std::string& name) {
    return pathToUtf8(context.helpersFolder / (name + PROGRAM_SUFFIX));
}

ProcessResult runHelper(const std::vector<std::string>& command, std::chrono::seconds timeout,
                        const VerificationContext& context) {
    try {
        ProcessResult result = runProcess(command, timeout, context.stop);
        if (context.stop.stop_requested()) throw VerificationCancelled();
        return result;
    } catch (const ProcessNotStarted& error) {
        throw VerificationError(std::string(error.what()) +
                                ". Confira se todos os arquivos do BoardCheck estão na pasta.");
    }
}

}

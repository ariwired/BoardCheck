#include "core/board.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>

#include <yaml-cpp/yaml.h>

namespace boardcheck {

namespace {

constexpr const char* LINUX_KIND = "linux";
constexpr const char* MICROCONTROLLER_KIND = "microcontroller";
constexpr double NANOSECONDS_PER_SECOND = 1e9;

/// Reads the fields of a config block and remembers which ones it has read. A misspelled field
/// is then reported as unknown instead of being silently ignored.
class FieldReader {
public:
    FieldReader(YAML::Node node, std::string path)
        : node_(std::move(node)), path_(std::move(path)) {
        if (!node_.IsMap()) throw BoardConfigError(label("") + "precisa ser um bloco de campos");
    }

    bool has(const std::string& name) const { return static_cast<bool>(node_[name]); }

    YAML::Node node(const std::string& name) {
        known_.insert(name);
        if (!has(name)) {
            throw BoardConfigError(label(name) + "campo obrigatório que falta no arquivo");
        }
        return node_[name];
    }

    std::string text(const std::string& name) { return convert<std::string>(name, "um texto"); }

    int wholeNumber(const std::string& name, int least) {
        const int value = convert<int>(name, "um número inteiro");
        if (value < least) {
            throw BoardConfigError(label(name) + "precisa ser no mínimo " + std::to_string(least));
        }
        return value;
    }

    int wholeNumberOr(const std::string& name, int fallback) {
        known_.insert(name);
        return has(name) ? wholeNumber(name, 0) : fallback;
    }

    double number(const std::string& name) {
        const double value = convert<double>(name, "um número");
        if (!(value >= 0)) throw BoardConfigError(label(name) + "não pode ser negativo");
        return value;
    }

    double positiveNumber(const std::string& name) {
        const double value = number(name);
        if (value == 0) throw BoardConfigError(label(name) + "precisa ser maior que zero");
        return value;
    }

    std::string label(const std::string& name) const {
        const std::string separator = path_.empty() || name.empty() ? "" : ".";
        return path_ + separator + name + ": ";
    }

    void refuseUnknownFields() const {
        for (const auto& entry : node_) {
            const auto name = entry.first.as<std::string>();
            if (!known_.contains(name)) {
                throw BoardConfigError(label(name) + "campo desconhecido; confira o nome");
            }
        }
    }

private:
    template <typename Value>
    Value convert(const std::string& name, const char* expected) {
        try {
            return node(name).as<Value>();
        } catch (const YAML::BadConversion&) {
            throw BoardConfigError(label(name) + "precisa ser " + expected);
        }
    }

    YAML::Node node_;
    std::string path_;
    std::set<std::string> known_;
};

std::string knownCpuNames() {
    std::string names;
    for (const EmulatedCpu& cpu : EMULATED_CPUS) {
        if (!names.empty()) names += ", ";
        names += cpu.name;
    }
    return names;
}

LinuxSpec parseLinuxSpec(FieldReader& fields) {
    LinuxSpec spec;
    spec.cpu = fields.text("cpu");
    const bool isKnown = std::ranges::any_of(
        EMULATED_CPUS, [&](const EmulatedCpu& cpu) { return spec.cpu == cpu.name; });
    if (!isKnown) {
        throw BoardConfigError("cpu: valor não aceito; use um destes: " + knownCpuNames());
    }

    try {
        spec.ramOptionsMb = fields.node("ram_options_mb").as<std::vector<int>>();
    } catch (const YAML::BadConversion&) {
        throw BoardConfigError("ram_options_mb: precisa ser uma lista, como [2048, 4096]");
    }
    spec.systemReservedMb = fields.wholeNumber("system_reserved_mb", 0);
    if (spec.ramOptionsMb.empty()) {
        throw BoardConfigError("ram_options_mb: precisa de pelo menos um valor");
    }
    if (spec.systemReservedMb >= std::ranges::min(spec.ramOptionsMb)) {
        throw BoardConfigError("system_reserved_mb: precisa ser menor que a menor opção de RAM");
    }
    return spec;
}

MicrocontrollerSpec parseMicrocontrollerSpec(FieldReader& fields) {
    MicrocontrollerSpec spec;
    spec.flashKb = fields.wholeNumber("flash_kb", 1);
    spec.firmwareFlashKb = fields.wholeNumber("firmware_flash_kb", 0);
    spec.ramKb = fields.wholeNumber("ram_kb", 1);
    spec.firmwareRamKb = fields.wholeNumber("firmware_ram_kb", 0);
    spec.externalRamKb = fields.wholeNumberOr("external_ram_kb", 0);
    spec.acceleratorScratchKb = fields.wholeNumberOr("accelerator_scratch_kb", 0);
    if (fields.has("active_power_mw")) {
        spec.activePowerMw = fields.positiveNumber("active_power_mw");
    }

    if (spec.firmwareFlashKb >= spec.flashKb) {
        throw BoardConfigError("firmware_flash_kb: precisa ser menor que flash_kb");
    }
    if (spec.firmwareRamKb >= spec.ramKb) {
        throw BoardConfigError("firmware_ram_kb: precisa ser menor que ram_kb");
    }
    return spec;
}

ReferenceSpeed parseReferenceSpeed(FieldReader& fields) {
    ReferenceSpeed speed;
    speed.source = fields.text("source");
    speed.margin = fields.number("margin");
    if (speed.margin < 1) throw BoardConfigError("speed.margin: precisa ser no mínimo 1");

    const YAML::Node references = fields.node("references");
    if (!references.IsSequence() || references.size() == 0) {
        throw BoardConfigError("speed.references: precisa de pelo menos um modelo");
    }
    for (std::size_t index = 0; index < references.size(); ++index) {
        FieldReader entry(references[index], "speed.references." + std::to_string(index));
        speed.references.push_back({entry.text("model"), entry.positiveNumber("million_macs"),
                                    entry.positiveNumber("milliseconds")});
        entry.refuseUnknownFields();
    }
    return speed;
}

CalibratedSpeed parseCalibratedSpeed(FieldReader& fields) {
    CalibratedSpeed speed;
    speed.source = fields.text("source");
    speed.overheadSeconds = fields.number("overhead_ms") / 1e3;
    speed.confidence = fields.positiveNumber("confidence");
    speed.intervalFactor = fields.number("interval_factor");
    speed.intervalNetworks = fields.wholeNumber("interval_networks", 1);
    if (speed.confidence >= 1) throw BoardConfigError("speed.confidence: precisa ser menor que 1");
    if (speed.intervalFactor < 1) {
        throw BoardConfigError("speed.interval_factor: precisa ser no mínimo 1");
    }

    FieldReader kernels(fields.node("nanoseconds"), "speed.nanoseconds");
    for (const KernelType type : ALL_KERNEL_TYPES) {
        FieldReader weights(kernels.node(kernelKey(type)), "speed.nanoseconds." + kernelKey(type));
        std::vector<double>& seconds = speed.secondsPerFeature[type];
        for (const char* feature : FEATURE_KEYS) {
            seconds.push_back(weights.number(feature) / NANOSECONDS_PER_SECOND);
        }
        weights.refuseUnknownFields();
    }
    kernels.refuseUnknownFields();
    return speed;
}

SpeedProfile parseSpeed(const YAML::Node& node) {
    FieldReader fields(node, "speed");
    const std::string method = fields.text("method");
    SpeedProfile speed;
    if (method == "references") {
        speed = parseReferenceSpeed(fields);
    } else if (method == "calibrated") {
        speed = parseCalibratedSpeed(fields);
    } else {
        throw BoardConfigError("speed.method: valor não aceito; use references ou calibrated");
    }
    fields.refuseUnknownFields();
    return speed;
}

void writeSpeed(YAML::Emitter& output, const ReferenceSpeed& speed) {
    output << YAML::Key << "method" << YAML::Value << "references";
    output << YAML::Key << "source" << YAML::Value << speed.source;
    output << YAML::Key << "margin" << YAML::Value << speed.margin;
    output << YAML::Key << "references" << YAML::Value << YAML::BeginSeq;
    for (const Reference& reference : speed.references) {
        output << YAML::Flow << YAML::BeginMap;
        output << YAML::Key << "model" << YAML::Value << reference.model;
        output << YAML::Key << "million_macs" << YAML::Value << reference.millionMacs;
        output << YAML::Key << "milliseconds" << YAML::Value << reference.milliseconds;
        output << YAML::EndMap;
    }
    output << YAML::EndSeq;
}

void writeSpeed(YAML::Emitter& output, const CalibratedSpeed& speed) {
    output << YAML::Key << "method" << YAML::Value << "calibrated";
    output << YAML::Key << "source" << YAML::Value << speed.source;
    output << YAML::Key << "overhead_ms" << YAML::Value << speed.overheadSeconds * 1e3;
    output << YAML::Key << "confidence" << YAML::Value << speed.confidence;
    output << YAML::Key << "interval_factor" << YAML::Value << speed.intervalFactor;
    output << YAML::Key << "interval_networks" << YAML::Value << speed.intervalNetworks;
    output << YAML::Key << "nanoseconds" << YAML::Value << YAML::BeginMap;
    for (const auto& [type, seconds] : speed.secondsPerFeature) {
        output << YAML::Key << kernelKey(type) << YAML::Value << YAML::Flow << YAML::BeginMap;
        for (std::size_t index = 0; index < FEATURE_KEYS.size(); ++index) {
            output << YAML::Key << FEATURE_KEYS[index];
            output << YAML::Value << seconds[index] * NANOSECONDS_PER_SECOND;
        }
        output << YAML::EndMap;
    }
    output << YAML::EndMap;
}

void writeSpec(YAML::Emitter& output, const LinuxSpec& spec) {
    output << YAML::Key << "cpu" << YAML::Value << spec.cpu;
    output << YAML::Key << "ram_options_mb" << YAML::Value << YAML::Flow << spec.ramOptionsMb;
    output << YAML::Key << "system_reserved_mb" << YAML::Value << spec.systemReservedMb;
}

void writeSpec(YAML::Emitter& output, const MicrocontrollerSpec& spec) {
    output << YAML::Key << "flash_kb" << YAML::Value << spec.flashKb;
    output << YAML::Key << "firmware_flash_kb" << YAML::Value << spec.firmwareFlashKb;
    output << YAML::Key << "ram_kb" << YAML::Value << spec.ramKb;
    output << YAML::Key << "firmware_ram_kb" << YAML::Value << spec.firmwareRamKb;
    output << YAML::Key << "external_ram_kb" << YAML::Value << spec.externalRamKb;
    output << YAML::Key << "accelerator_scratch_kb" << YAML::Value << spec.acceleratorScratchKb;
    if (spec.activePowerMw) {
        output << YAML::Key << "active_power_mw" << YAML::Value << *spec.activePowerMw;
    }
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw BoardConfigError("não consegui abrir o arquivo");
    std::ostringstream content;
    content << file.rdbuf();
    return content.str();
}

}

Board parseBoard(const std::string& yaml) {
    YAML::Node root;
    try {
        root = YAML::Load(yaml);
    } catch (const YAML::ParserException& error) {
        throw BoardConfigError("o arquivo não é um YAML válido (linha " +
                               std::to_string(error.mark.line + 1) + ")");
    }
    if (!root.IsMap()) {
        throw BoardConfigError("o arquivo precisa ter campos como kind e name");
    }

    FieldReader fields(root, "");
    const std::string kind = fields.text("kind");
    Board board;
    board.name = fields.text("name");
    if (board.name.empty()) throw BoardConfigError("name: não pode ficar vazio");

    if (kind == LINUX_KIND) {
        board.spec = parseLinuxSpec(fields);
    } else if (kind == MICROCONTROLLER_KIND) {
        board.spec = parseMicrocontrollerSpec(fields);
    } else {
        throw BoardConfigError("kind: valor não aceito; use linux ou microcontroller");
    }
    if (fields.has("speed")) board.speed = parseSpeed(fields.node("speed"));
    fields.refuseUnknownFields();
    return board;
}

std::string writeBoard(const Board& board) {
    YAML::Emitter output;
    output.SetDoublePrecision(5);
    output << YAML::BeginMap;
    output << YAML::Key << "kind" << YAML::Value
           << (board.linux() ? LINUX_KIND : MICROCONTROLLER_KIND);
    output << YAML::Key << "name" << YAML::Value << YAML::DoubleQuoted << board.name;
    std::visit([&](const auto& spec) { writeSpec(output, spec); }, board.spec);
    if (board.speed) {
        output << YAML::Key << "speed" << YAML::Value << YAML::BeginMap;
        std::visit([&](const auto& speed) { writeSpeed(output, speed); }, *board.speed);
        output << YAML::EndMap;
    }
    output << YAML::EndMap;
    return std::string(output.c_str()) + "\n";
}

BoardLibrary loadBoards(const std::filesystem::path& folder) {
    BoardLibrary library;
    if (!std::filesystem::is_directory(folder)) return library;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() != ".yaml") continue;
        try {
            library.boards.push_back(parseBoard(readFile(entry.path())));
        } catch (const BoardConfigError& error) {
            library.problems.push_back(entry.path().filename().string() + ": " + error.what());
        }
    }
    std::ranges::sort(library.boards, {}, &Board::name);
    return library;
}

void saveBoard(const Board& board, const std::filesystem::path& folder) {
    const std::filesystem::path path = folder / boardFileName(board.name);
    const std::string content = writeBoard(board);
    if (std::filesystem::exists(path) && readFile(path) != content) {
        throw BoardConfigError("já existe outra placa com o nome \"" + board.name +
                               "\". Remova a antiga ou mude o campo name.");
    }
    std::filesystem::create_directories(folder);
    std::ofstream(path, std::ios::binary) << content;
}

Board importBoard(const std::filesystem::path& file, const std::filesystem::path& folder) {
    Board board = parseBoard(readFile(file));
    saveBoard(board, folder);
    return board;
}

void removeBoard(const Board& board, const std::filesystem::path& folder) {
    std::filesystem::remove(folder / boardFileName(board.name));
}

std::string boardFileName(const std::string& boardName) {
    std::string name;
    for (const unsigned char character : boardName) {
        if (character < 128 && std::isalnum(character)) {
            name += static_cast<char>(std::tolower(character));
        } else if (!name.empty() && name.back() != '-') {
            name += '-';
        }
    }
    while (!name.empty() && name.back() == '-') name.pop_back();
    return (name.empty() ? "placa" : name) + ".yaml";
}

}

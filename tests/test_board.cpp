#include <doctest/doctest.h>

#include <fstream>
#include <string>

#include "core/board.hpp"
#include "core/temporary.hpp"

using namespace boardcheck;

namespace {

const std::string LINUX_BOARD = R"(
kind: linux
name: Placa de teste
cpu: cortex-a72
ram_options_mb: [1024]
system_reserved_mb: 256
)";

const std::string MICROCONTROLLER = R"(
kind: microcontroller
name: Chip de teste
flash_kb: 4096
firmware_flash_kb: 1024
ram_kb: 320
firmware_ram_kb: 160
)";

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    return text.replace(text.find(from), from.size(), to);
}

std::string problemIn(const std::string& config) {
    try {
        parseBoard(config);
        return "";
    } catch (const BoardConfigError& error) {
        return error.what();
    }
}

}

TEST_CASE("every board in the project is valid") {
    const BoardLibrary library = loadBoards(BOARDS_FOLDER);
    CHECK(library.problems.empty());
    CHECK(library.boards.size() >= 9);
}

TEST_CASE("kind decides the type of board") {
    CHECK(parseBoard(LINUX_BOARD).linux());
    CHECK(parseBoard(MICROCONTROLLER).microcontroller());
}

TEST_CASE("a broken config says what to fix") {
    const auto mentions = [](const std::string& config, const std::string& text) {
        INFO(problemIn(config));
        CHECK(problemIn(config).find(text) != std::string::npos);
    };
    mentions("a: [", "YAML");
    mentions("- item", "campos");
    mentions("name: Sem tipo", "kind: campo obrigatório");
    mentions(LINUX_BOARD + "velocidade: 3", "velocidade: campo desconhecido");
    mentions(replaced(LINUX_BOARD, "cortex-a72", "pentium"), "cpu: valor não aceito");
    mentions(replaced(LINUX_BOARD, "[1024]", "[]"), "ram_options_mb");
    mentions(replaced(LINUX_BOARD, "[1024]", "[muito]"), "ram_options_mb: precisa ser uma lista");
    mentions(replaced(LINUX_BOARD, "256", "2048"), "system_reserved_mb: precisa ser menor");
    mentions(replaced(LINUX_BOARD, "256", "-1"), "system_reserved_mb: precisa ser no mínimo 0");
    mentions(replaced(MICROCONTROLLER, "320", "320.5"), "ram_kb: precisa ser um número inteiro");
    mentions(replaced(MICROCONTROLLER, "160", "320"), "firmware_ram_kb");
    mentions(LINUX_BOARD + "speed: {method: chute}", "speed.method");
    mentions(LINUX_BOARD + "speed: {method: references, source: a, margin: 1, references: [{}]}",
             "speed.references.0.model: campo obrigatório");
}

TEST_CASE("writing and reading back returns the same board") {
    for (const Board& board : loadBoards(BOARDS_FOLDER).boards) {
        CHECK(writeBoard(parseBoard(writeBoard(board))) == writeBoard(board));
    }
    Board calibrated = parseBoard(LINUX_BOARD);
    CalibratedSpeed speed;
    speed.source = "teste";
    speed.confidence = 0.95;
    speed.intervalFactor = 1.5;
    speed.intervalNetworks = 30;
    for (const KernelType type : ALL_KERNEL_TYPES) {
        speed.secondsPerFeature[type] = {1e-6, 2e-10, 0, 0, 0};
    }
    calibrated.speed = speed;
    const Board parsed = parseBoard(writeBoard(calibrated));
    const auto& weights = std::get<CalibratedSpeed>(*parsed.speed).secondsPerFeature;
    CHECK(weights.at(KernelType::Activation)[1] == doctest::Approx(2e-10));
}

TEST_CASE("importing stores the board and never replaces a different one") {
    const TemporaryFolder source, library;
    const auto file = source.path() / "placa.yaml";
    std::ofstream(file) << LINUX_BOARD;
    importBoard(file, library.path());
    CHECK_NOTHROW(importBoard(file, library.path()));
    CHECK(loadBoards(library.path()).boards.size() == 1);

    std::ofstream(file) << replaced(LINUX_BOARD, "1024", "2048");
    CHECK_THROWS_AS(importBoard(file, library.path()), BoardConfigError);
}

TEST_CASE("one broken file does not hide the other boards") {
    const TemporaryFolder library;
    saveBoard(parseBoard(LINUX_BOARD), library.path());
    std::ofstream(library.path() / "quebrada.yaml") << "name: Sem tipo";

    const BoardLibrary loaded = loadBoards(library.path());

    CHECK(loaded.boards.size() == 1);
    REQUIRE(loaded.problems.size() == 1);
    CHECK(loaded.problems[0].find("quebrada.yaml") == 0);
}

TEST_CASE("file names have no accents or symbols") {
    CHECK(boardFileName("Raspberry Pi 3 B+") == "raspberry-pi-3-b.yaml");
    CHECK(boardFileName("???") == "placa.yaml");
}

/// @file
/// A board's config: what the board has, how it is read from the file and how it is written.
#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "core/speed.hpp"

namespace boardcheck {

/// Processors that QEMU can imitate, with the code each one reports to the system.
/// Ordered from the simplest to the newest.
struct EmulatedCpu {
    const char* name;
    int part;
};
inline constexpr std::array EMULATED_CPUS{
    EmulatedCpu{"cortex-a35", 0xD04},  EmulatedCpu{"cortex-a53", 0xD03},
    EmulatedCpu{"cortex-a55", 0xD05},  EmulatedCpu{"cortex-a57", 0xD07},
    EmulatedCpu{"cortex-a72", 0xD08},  EmulatedCpu{"cortex-a76", 0xD0B},
    EmulatedCpu{"neoverse-n1", 0xD0C},
};

/// A 64-bit ARM board with Linux, such as Raspberry Pi and Orange Pi. `systemReservedMb` is the RAM
/// taken by the system and by the user's program.
struct LinuxSpec {
    std::string cpu;
    std::vector<int> ramOptionsMb;
    int systemReservedMb = 0;
};

/// A chip without Linux, such as ESP32 and STM32. Runs models with TensorFlow Lite Micro.
///
/// The firmware fields are what the user's program takes, without the model. The external RAM is
/// the PSRAM, larger but slower. The accelerator scratch is extra memory for the vendor's routines.
struct MicrocontrollerSpec {
    int flashKb = 0;
    int firmwareFlashKb = 0;
    int ramKb = 0;
    int firmwareRamKb = 0;
    int externalRamKb = 0;
    int acceleratorScratchKb = 0;
    std::optional<double> activePowerMw;
};

/// A board as its config file describes it.
struct Board {
    std::string name;
    std::variant<LinuxSpec, MicrocontrollerSpec> spec;
    std::optional<SpeedProfile> speed;

    /// The Linux data, or nullptr if the board is a microcontroller.
    const LinuxSpec* linux() const { return std::get_if<LinuxSpec>(&spec); }
    /// The microcontroller data, or nullptr if the board runs Linux.
    const MicrocontrollerSpec* microcontroller() const {
        return std::get_if<MicrocontrollerSpec>(&spec);
    }
    /// The board's own measurements, or nullptr if it only has published times or none.
    const CalibratedSpeed* calibration() const {
        return speed ? std::get_if<CalibratedSpeed>(&*speed) : nullptr;
    }
};

/// The config has a problem that the user must fix. The message names the field.
class BoardConfigError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// Throws BoardConfigError if a field is missing, unknown or has an invalid value.
Board parseBoard(const std::string& yaml);
/// The config as YAML text. parseBoard reads it back into the same board.
std::string writeBoard(const Board& board);

/// What loadBoards found in a folder. `problems` names each skipped file and says why.
struct BoardLibrary {
    std::vector<Board> boards;
    std::vector<std::string> problems;
};

/// Reads every .yaml in the folder, in name order. Broken files do not stop the others.
BoardLibrary loadBoards(const std::filesystem::path& folder);

/// Refuses to replace a different board that has the same name.
void saveBoard(const Board& board, const std::filesystem::path& folder);

/// Validates the file and copies it into the folder of boards.
Board importBoard(const std::filesystem::path& file, const std::filesystem::path& folder);
/// Deletes the board's file, if there is one.
void removeBoard(const Board& board, const std::filesystem::path& folder);

/// "Raspberry Pi 4 (4 GB)" becomes "raspberry-pi-4-4-gb.yaml".
std::string boardFileName(const std::string& boardName);

}

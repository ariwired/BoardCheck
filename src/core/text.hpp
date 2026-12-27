/// @file
/// Text for the screen and the report, and paths with accents.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace boardcheck {

/// Writes 3.14159 with two digits as "3.14".
std::string formatDecimal(double value, int digits);

/// Writes a time as "80 µs", "35 ms" or "1.2 s".
std::string formatSeconds(double seconds);

/// Writes a size as "84 KB" or "3.1 MB".
std::string formatBytes(std::int64_t bytes);

/// Writes a number of operations as "166 thousand" or "196 million".
std::string formatMacs(std::int64_t macs);

/// Writes a fraction as "12%" or "0.0500%".
std::string formatPercent(double fraction);

/// Turns text from the screen into a path. The screen works in UTF-8, and Windows, in UTF-16.
std::filesystem::path pathFromUtf8(const std::string& text);

/// Turns a path into text for the screen.
std::string pathToUtf8(const std::filesystem::path& path);

}

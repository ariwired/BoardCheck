/// @file
/// Text for the screen and the report, with a decimal comma, and paths with accents.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace boardcheck {

std::string formatDecimal(double value, int digits);  ///< "3,14" with two digits.
std::string formatSeconds(double seconds);            ///< "80 µs", "35 ms" or "1,2 s".
std::string formatBytes(std::int64_t bytes);          ///< "84 KB" or "3,1 MB".
std::string formatMacs(std::int64_t macs);            ///< "166 mil" or "196 milhões".
std::string formatPercent(double fraction);           ///< "12%" or "0,0500%".

/// The screen works in UTF-8; Windows stores paths in UTF-16.
std::filesystem::path pathFromUtf8(const std::string& text);
std::string pathToUtf8(const std::filesystem::path& path);

}

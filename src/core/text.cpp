#include "core/text.hpp"

#include <algorithm>
#include <cstdio>

namespace boardcheck {

namespace {

constexpr double UNIT_STEP = 1024.0;
constexpr double SMALLEST_SHOWN_PERCENT = 0.0001;

}

std::string formatDecimal(double value, int digits) {
    char text[64];
    std::snprintf(text, sizeof text, "%.*f", digits, value);
    std::string formatted = text;
    std::ranges::replace(formatted, '.', ',');
    return formatted;
}

std::string formatSeconds(double seconds) {
    const double milliseconds = seconds * 1e3;
    if (milliseconds >= 1000) return formatDecimal(seconds, 1) + " s";
    if (milliseconds < 0.1) return formatDecimal(milliseconds * 1e3, 0) + " µs";
    return formatDecimal(milliseconds, milliseconds < 10 ? 1 : 0) + " ms";
}

std::string formatBytes(std::int64_t bytes) {
    const double kilobytes = static_cast<double>(bytes) / UNIT_STEP;
    const double megabytes = kilobytes / UNIT_STEP;
    const double gigabytes = megabytes / UNIT_STEP;
    if (kilobytes < 1) return std::to_string(bytes) + " bytes";
    if (megabytes < 1) return formatDecimal(kilobytes, 0) + " KB";
    if (gigabytes < 1) return formatDecimal(megabytes, megabytes < 100 ? 1 : 0) + " MB";
    return formatDecimal(gigabytes, 1) + " GB";
}

std::string formatMacs(std::int64_t macs) {
    const double millions = static_cast<double>(macs) / 1e6;
    if (macs < 1000) return std::to_string(macs);
    if (millions < 1) return formatDecimal(millions * 1000, 0) + " mil";
    if (millions >= 1000) return formatDecimal(millions / 1000, 2) + " bilhões";
    return formatDecimal(millions, millions < 10 ? 2 : 0) + " milhões";
}

std::string formatPercent(double fraction) {
    const double percent = fraction * 100;
    if (percent > 0 && percent < SMALLEST_SHOWN_PERCENT) return "menos de 0,0001%";
    if (percent >= 1 || percent == 0) return formatDecimal(percent, 0) + "%";
    return formatDecimal(percent, 4) + "%";
}

std::filesystem::path pathFromUtf8(const std::string& text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

std::string pathToUtf8(const std::filesystem::path& path) {
    const std::u8string text = path.u8string();
    return {text.begin(), text.end()};
}

}

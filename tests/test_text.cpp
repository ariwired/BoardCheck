#include <doctest/doctest.h>

#include "core/text.hpp"

using namespace boardcheck;

TEST_CASE("numbers have the right unit and number of digits") {
    CHECK(formatSeconds(0.0035) == "3.5 ms");
    CHECK(formatSeconds(0.354) == "354 ms");
    CHECK(formatSeconds(0.00004) == "40 µs");
    CHECK(formatMacs(256) == "256");
    CHECK(formatMacs(165'888) == "166 thousand");
    CHECK(formatSeconds(1.25) == "1.2 s");
    CHECK(formatBytes(512) == "512 bytes");
    CHECK(formatBytes(84 * 1024) == "84 KB");
    CHECK(formatBytes(3 * 1024 * 1024) == "3.0 MB");
    CHECK(formatBytes(163 * 1024 * 1024) == "163 MB");
    CHECK(formatBytes(7680LL * 1024 * 1024) == "7.5 GB");
    CHECK(formatMacs(7'157'888) == "7.16 million");
    CHECK(formatMacs(17'564'000'000) == "17.56 billion");
    CHECK(formatPercent(0) == "0%");
    CHECK(formatPercent(1e-9) == "less than 0.0001%");
}

TEST_CASE("paths with accents survive the round trip") {
    const std::string path = "Café photos/naïve résumé.onnx";
    CHECK(pathToUtf8(pathFromUtf8(path)) == path);
}

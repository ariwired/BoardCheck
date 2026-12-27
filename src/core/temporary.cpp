#include "core/temporary.hpp"

#include <random>
#include <system_error>

namespace boardcheck {

std::filesystem::path uniqueTemporaryPath(const std::string& suffix) {
    std::random_device entropy;
    const std::string name = "boardcheck-" + std::to_string(entropy()) + suffix;
    return std::filesystem::temp_directory_path() / name;
}

TemporaryFolder::TemporaryFolder() : path_(uniqueTemporaryPath()) {
    std::filesystem::create_directories(path_);
}

TemporaryFolder::~TemporaryFolder() {
    std::error_code ignored;
    std::filesystem::remove_all(path_, ignored);
}

}

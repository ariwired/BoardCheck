/// @file
/// Files and folders that exist only while a test runs.
#pragma once

#include <filesystem>
#include <string>

namespace boardcheck {

/// A path nobody else is using, in the system's temporary folder. Nothing is created there.
std::filesystem::path uniqueTemporaryPath(const std::string& suffix = "");

/// Creates an empty folder and deletes it, with everything inside, when it goes out of scope. On
/// Linux, files created by the Docker container may belong to root and stay behind.
class TemporaryFolder {
public:
    TemporaryFolder();
    ~TemporaryFolder();
    TemporaryFolder(const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;

    const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

}

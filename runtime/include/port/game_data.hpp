#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
namespace port {
struct DataEntry {
    std::string path;
    std::uintmax_t bytes;
};
struct DataManifest {
    std::vector<DataEntry> files;
    std::vector<std::string> warnings;
    std::uintmax_t totalBytes = 0;
    bool completeScan = false;
    bool masterFound = false;
    bool archiveFound = false;
    bool candidate() const noexcept { return completeScan && masterFound && archiveFound; }
};
DataManifest scanGameData(const std::filesystem::path& root);
std::string manifestJson(const DataManifest& manifest);
}

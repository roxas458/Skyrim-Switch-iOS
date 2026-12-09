#include "port/game_data.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
int main() {
    auto root = fs::temp_directory_path() / ("ssios-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) return 1;
    struct Cleanup { fs::path p; ~Cleanup(){std::error_code e; fs::remove_all(p,e);} } cleanup{root};
    if (port::scanGameData(root/"absent").completeScan) return 2;
    if (port::scanGameData(root).candidate()) return 3;
    fs::create_directories(root/"romfs"/"Data");
    auto data = root/"romfs"/"Data";
    std::ofstream(data/"SKYRIM.ESM") << "master";
    std::ofstream(data/"Skyrim - Textures.bsa") << "archive";
    std::ofstream(data/"ignored.keys") << "fixture";
    auto m = port::scanGameData(root);
    if (!m.candidate() || m.files.size()!=2 || m.totalBytes!=13) return 4;
    if (m.files[0].path != "romfs/Data/SKYRIM.ESM") return 5;
    auto json = port::manifestJson(m);
    if (json.find("\"candidate_data\": true")==std::string::npos ||
        json.find("ignored.keys")!=std::string::npos) return 6;
    std::ofstream(data/"Skyrim - Textures.bsa",std::ios::trunc);
    if (port::scanGameData(root).candidate()) return 7;
    std::error_code ec;
    fs::create_directory_symlink(root, data/"loop",ec);
    if (!ec && port::scanGameData(root).completeScan) return 8;
    return 0;
}

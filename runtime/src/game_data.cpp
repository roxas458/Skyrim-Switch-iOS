#include "port/game_data.hpp"
#include <algorithm>
#include <iomanip>
#include <limits>
#include <sstream>
#include <system_error>
namespace port {
namespace fs = std::filesystem;
namespace {
constexpr std::size_t maxEntries = 100000;
constexpr int maxDepth = 32;
std::string lower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}
std::string quote(const std::string& s) {
    std::ostringstream out;
    out << '"';
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') out << '\\' << static_cast<char>(c);
        else if (c < 32) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << unsigned(c) << std::dec;
        else out << static_cast<char>(c);
    }
    out << '"';
    return out.str();
}
}
DataManifest scanGameData(const fs::path& root) {
    DataManifest m;
    std::error_code ec;
    auto status = fs::symlink_status(root, ec);
    if (ec || !fs::is_directory(status) || fs::is_symlink(status)) {
        m.warnings.emplace_back("Select an existing, non-symlink game data directory.");
        return m;
    }
    bool complete = true;
    std::size_t visited = 0;
    fs::recursive_directory_iterator it(root, fs::directory_options::none, ec), end;
    if (ec) { m.warnings.emplace_back("Cannot read directory."); return m; }
    for (; it != end; it.increment(ec)) {
        if (ec) { complete = false; break; }
        if (++visited > maxEntries) {
            complete = false; m.warnings.emplace_back("Entry limit exceeded."); break;
        }
        auto s = it->symlink_status(ec);
        if (ec) { complete = false; break; }
        if (fs::is_symlink(s)) {
            it.disable_recursion_pending();
            complete = false;
            if (m.warnings.size() < 32) m.warnings.emplace_back("Symbolic link skipped.");
            continue;
        }
        if (fs::is_directory(s)) {
            if (it.depth() >= maxDepth) {
                it.disable_recursion_pending();
                complete = false;
                if (m.warnings.size() < 32) m.warnings.emplace_back("Directory depth limit exceeded.");
            }
            continue;
        }
        if (!fs::is_regular_file(s)) continue;
        const auto relative = it->path().lexically_relative(root).generic_u8string();
        const auto filename = lower(it->path().filename().u8string());
        const auto ext = lower(it->path().extension().u8string());
        if (ext == ".keys" || ext == ".nsp" || ext == ".xci" || ext == ".nca" || ext == ".nso") {
            if (m.warnings.size() < 32) m.warnings.emplace_back("Container, key or executable excluded from resource manifest.");
            continue;
        }
        auto size = it->file_size(ec);
        if (ec || size > std::numeric_limits<std::uintmax_t>::max() - m.totalBytes) {
            complete = false; break;
        }
        m.files.push_back({relative, size});
        m.totalBytes += size;
        if (size != 0 && filename == "skyrim.esm") m.masterFound = true;
        if (size != 0 && ext == ".bsa") m.archiveFound = true;
    }
    if (ec) { complete = false; m.warnings.emplace_back("Directory scan stopped due to an I/O error."); }
    if (!m.masterFound) m.warnings.emplace_back("Non-empty Skyrim.esm not found.");
    if (!m.archiveFound) m.warnings.emplace_back("Non-empty BSA archive not found.");
    std::sort(m.files.begin(), m.files.end(), [](const auto& a, const auto& b){ return a.path < b.path; });
    m.completeScan = complete;
    return m;
}
std::string manifestJson(const DataManifest& m) {
    std::ostringstream out;
    out << "{\n  \"schema\": 1,\n  \"complete_scan\": " << (m.completeScan ? "true" : "false")
        << ",\n  \"skyrim_master_found\": " << (m.masterFound ? "true" : "false")
        << ",\n  \"bsa_found\": " << (m.archiveFound ? "true" : "false")
        << ",\n  \"candidate_data\": " << (m.candidate() ? "true" : "false")
        << ",\n  \"total_bytes\": " << m.totalBytes << ",\n  \"files\": [";
    bool first = true;
    for (const auto& f : m.files) {
        if (!first) out << ',';
        first = false;
        out << "\n    {\"path\": " << quote(f.path) << ", \"bytes\": " << f.bytes << '}';
    }
    out << "\n  ],\n  \"warnings\": [";
    first = true;
    for (const auto& w : m.warnings) {
        if (!first) out << ", ";
        first = false; out << quote(w);
    }
    out << "]\n}\n";
    return out.str();
}
}

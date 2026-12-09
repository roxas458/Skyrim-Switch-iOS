#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
namespace port::nso {
constexpr std::size_t headerSize = 0x100;
using Bytes = std::vector<std::uint8_t>;
struct Segment {
    std::uint32_t fileOffset=0, memoryOffset=0, memorySize=0, storedSize=0;
    bool compressed=false, hashRequested=false;
    std::array<std::uint8_t,32> expectedHash{};
};
struct Header {
    std::uint32_t version=0, flags=0, bssSize=0;
    std::array<Segment,3> segments{};
    std::array<std::uint8_t,32> moduleId{};
    std::uint64_t imageSize=0;
};
struct Result {
    Header header;
    std::string error;
    explicit operator bool() const noexcept { return error.empty(); }
};
struct Image {
    Header header;
    Bytes bytes;
    std::string error;
    explicit operator bool() const noexcept { return error.empty(); }
};
Result inspect(const Bytes& header, std::uint64_t fileSize);
Result inspectFile(const std::filesystem::path& path);
// Read-only analysis buffer, not executable memory. Hashes are recorded, not verified.
Image loadAnalysisImage(const Bytes& file);
std::string report(const Result& result);
}

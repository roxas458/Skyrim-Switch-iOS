#pragma once
#include <cstdint>
#include <vector>
namespace port::audio {
struct Pcm {
    std::uint32_t rate=48000;
    std::uint16_t channels=1;
    std::vector<std::int16_t> samples;
};
bool valid(const Pcm& pcm) noexcept;
Pcm testTone();
std::vector<std::uint8_t> wav(const Pcm& pcm);
bool selfTest();
}

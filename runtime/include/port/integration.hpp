#pragma once
#include "port/nso.hpp"
#include <cstdint>
#include <string>
namespace port::integration {
enum class Stop { returned, invalidModule, unsupportedInstruction, invalidPC, memoryFault, syscallFault, budget };
struct Execution {
    Stop stop=Stop::invalidModule;
    std::uint64_t steps=0, pc=0, x0=0, x1=0, x2=0, x3=0;
    std::uint32_t syscalls=0;
};
// Bounded interpreter for original synthetic test modules only.
// Never maps executable pages or calls native guest addresses.
Execution runSynthetic(const nso::Bytes& file,std::uint64_t budget);
nso::Bytes fixture();
struct Report {
    bool module=false, cpuKernel=false, graphics=false, audio=false, input=false;
    Execution execution;
    bool passed() const noexcept {return module&&cpuKernel&&graphics&&audio&&input;}
};
Report selfTest();
std::string reportJson(const Report& report);
struct Probe {
    bool headerValid=false;
    std::uint64_t textBytes=0, decodedWords=0, unsupportedWords=0, firstUnsupportedOffset=0;
    bool scanned=false, truncated=false;
    std::string detail;
};
// Static diagnostic only. Does not execute a supplied game module.
Probe inspectModule(const nso::Bytes& file);
std::string probeJson(const Probe& probe);
}

#pragma once
#include "port/boot.hpp"
#include <map>
namespace port::audit {
constexpr std::uint64_t maxWordsPerModule=8000000, maxTotalWords=16000000;
struct Cpu {
    std::string name, detail;
    bool scanned=false, truncated=false;
    std::uint64_t textBytes=0, words=0, recognized=0, unknown=0;
    std::map<std::string,std::uint64_t> families;
    std::map<unsigned,std::uint64_t> unknownGroups, svcCandidates;
};
struct Report {
    bool synthetic=false;
    boot::Inventory boot;
    std::vector<Cpu> cpu;
    std::uint64_t words=0,recognized=0,unknown=0;
    bool complete=false;
};
Cpu inspect(const nso::Bytes& file,std::uint64_t budget=maxWordsPerModule);
Report scan(const std::filesystem::path& directory);
Report fixture();
bool modeledSvc(unsigned id) noexcept;
std::string json(const Report& report);
}

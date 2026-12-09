#pragma once
#include "port/nso.hpp"
#include <filesystem>
#include <string>
#include <vector>
namespace port::boot {
struct Module {
    std::string name, detail;
    bool headerValid=false, mod0=false, dynamicValid=false, entryBranch=false;
    std::uint64_t imageBytes=0, entryCandidate=0, mod0Offset=0, dynamicOffset=0;
    std::uint64_t relaCount=0, pltRelaCount=0;
    std::string soname;
    bool relocationValid=false, symbolTableKnown=false;
    std::uint64_t symbolCount=0, relativeApplied=0, localApplied=0, unresolved=0, unsupported=0;
    std::vector<std::string> needed, missingDependencies, imports;
};
// Optional output is a non-executable analysis copy; never a runnable image.
Module inspect(const nso::Bytes& file, nso::Bytes* relocated=nullptr);
struct Inventory {
    bool rootValid=false, complete=false, mainPresent=false;
    std::vector<Module> modules;
};
Inventory scan(const std::filesystem::path& directory);
std::string json(const Inventory& inventory);
nso::Bytes fixture();
nso::Bytes relocationFixture();
}

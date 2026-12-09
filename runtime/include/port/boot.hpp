#pragma once
#include "port/nso.hpp"
#include <filesystem>
#include <map>
#include <string>
#include <vector>
namespace port::boot {
struct Export { std::string name; std::uint64_t offset=0; };
struct LinkContext {
    std::uint64_t base=0x40000000;
    std::map<std::string,std::uint64_t> symbols;
};
struct Module {
    std::string name, detail;
    bool headerValid=false, mod0=false, dynamicValid=false, entryBranch=false;
    std::uint64_t imageBytes=0, entryCandidate=0, mod0Offset=0, dynamicOffset=0;
    std::uint64_t relaCount=0, pltRelaCount=0;
    std::string soname;
    bool relocationValid=false, symbolTableKnown=false;
    std::uint64_t symbolCount=0, relativeApplied=0, localApplied=0, unresolved=0, unsupported=0;
    std::vector<std::string> needed, missingDependencies, imports;
    std::vector<Export> exports;
    std::uint64_t plannedBase=0, externalApplied=0;
    bool exportsComplete=false, linkAttempted=false;
    bool initMetadataValid=false;
    std::uint64_t initArrayCount=0, preinitArrayCount=0;
    std::vector<std::uint64_t> initAddresses; // planned guest addresses, never callable pointers
};
// Optional output is a non-executable analysis copy; never a runnable image.
Module inspect(const nso::Bytes& file, nso::Bytes* relocated=nullptr,const LinkContext* context=nullptr);
struct Inventory {
    bool rootValid=false, complete=false, mainPresent=false;
    std::vector<Module> modules;
};
Inventory scan(const std::filesystem::path& directory);
std::string json(const Inventory& inventory);
nso::Bytes fixture();
nso::Bytes relocationFixture();
struct NamedModule { std::string name; nso::Bytes file; };
// Optional retained images are bounded, non-executable analysis buffers.
using LinkedImages=std::map<std::string,nso::Bytes>;
Inventory linkModules(const std::vector<NamedModule>& modules, LinkedImages* images=nullptr);
std::vector<NamedModule> linkerFixture();
std::vector<NamedModule> startupFixture();
}

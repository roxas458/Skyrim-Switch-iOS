#pragma once
#include "port/boot.hpp"
#include <array>
namespace port::startup {
struct Call {std::string module;std::uint64_t address=0;};
struct Plan {
    bool ready=false, rtldPresent=false;
    std::string entryModule;
    std::vector<std::string> order, blockers;
    std::vector<Call> constructors;
    std::uint64_t pc=0, sp=0, tlsBase=0, stackBase=0;
    std::array<std::uint64_t,31> x{};
    nso::Bytes stack,tls;
};
// Diagnostic layout for synthetic modules; not a Horizon process ABI.
Plan plan(const boot::Inventory& inventory);
std::string json(const Plan& plan);
}

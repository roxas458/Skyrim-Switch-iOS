#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
namespace port::startup_execution {
enum class Stop { returned, linkBlocked, invalidPC, unsupported, memoryFault, syscallFault, budget, badReturn, stackMismatch, callDepth, registerMismatch };
enum class FixtureMode { normal, invalidOpcode, invalidMemory, unresolved, loop, badReturn, stackMismatch, guest, invalidTarget, recursion, clobber, expanded, flagFailure, addressing, badDataAddress, badLiteral, integer, integerFailure, logicalExtended, logicalFailure };
struct Trace {std::string phase,module;std::uint64_t pc=0;std::uint32_t word=0;};
struct Report {
    Stop stop=Stop::linkBlocked;
    bool planReady=false, entryExecuted=false;
    bool localProbe=false, entryAttempted=false;
    std::string lastModule, detail;
    std::vector<std::string> blockers;
    std::uint64_t lastPC=0, faultAddress=0, lastSP=0;
    std::uint32_t lastWord=0, lastSvc=0;
    bool memoryFaultObserved=false, svcObserved=false;
    std::uint64_t steps=0, x0=0, stackValue=0;
    std::size_t constructorsReturned=0, calls=0, maxDepth=0, moduleTransitions=0;
    bool guestFixture=false, dataFixture=false, dataVerified=false;
    std::size_t conditionalBranches=0, takenConditions=0, pairTransfers=0, flagUpdates=0;
    std::size_t addressOps=0, dataLoads=0, dataStores=0, signedLoads=0, literalLoads=0, registerOffsets=0, writebacks=0;
    bool integerFixture=false, integerVerified=false;
    std::size_t integerOps=0, bitfieldOps=0, divideOps=0, selectOps=0;
    bool logicalFixture=false, logicalVerified=false;
    std::size_t immediateLogicOps=0, extendedOps=0, bitBranches=0, takenBitBranches=0, conditionalSelectOps=0;
    std::vector<Trace> trace;
    bool passed() const noexcept {return !localProbe&&stop==Stop::returned&&planReady&&entryExecuted&&constructorsReturned==4&&x0==42&&stackValue==41&&(!logicalFixture||logicalVerified)&&(!integerFixture||integerVerified)&&(!dataFixture||dataVerified)&&(!guestFixture||(calls==2&&maxDepth==2&&moduleTransitions==2));}
};
// Only project-owned test fixtures are supplied to this runner.
Report run(std::uint64_t budget=256,FixtureMode mode=FixtureMode::logicalExtended);
// Experimental local diagnostic, never native execution. No external service or file callbacks.
Report probeLocal(const std::filesystem::path& directory,std::uint64_t budget=100000);
std::string json(const Report& report);
}

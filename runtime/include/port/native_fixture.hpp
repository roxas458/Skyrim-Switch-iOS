#pragma once
#include <cstdint>
#include <string>
namespace port {
struct NativeFixtureReport {
    bool budgetCheck=false, resultCheck=false, invalidPcCheck=false, freshStateCheck=false;
    std::uint64_t x0=0, x1=0, returnTarget=0, pc=0;
    bool passed() const noexcept { return budgetCheck && resultCheck && invalidPcCheck && freshStateCheck; }
};
NativeFixtureReport runNativeFixture() noexcept;
std::string nativeFixtureJson(const NativeFixtureReport& r);
}

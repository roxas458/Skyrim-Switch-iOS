#include "port/native_fixture.hpp"
#include "generated_a64.hpp"
#include <sstream>
namespace port {
NativeFixtureReport runNativeFixture() noexcept {
    using namespace translated_a64;
    NativeFixtureReport r;
    State s;
    s.x[30]=0x1234;
    s.x[1]=~0ULL;
    r.budgetCheck=run(s,2)==Status::budget_exhausted && s.x[0]==2 && s.pc==8;
    auto status=run(s,20);
    r.x0=s.x[0];r.x1=s.x[1];r.returnTarget=s.returnTarget;r.pc=s.pc;
    r.resultCheck=status==Status::returned && r.x0==0 && r.x1==42 && r.returnTarget==0x1234 && r.pc==16;
    s.pc=3;
    r.invalidPcCheck=run(s,1)==Status::invalid_pc;
    State fresh;
    fresh.x[30]=0xabcd;
    r.freshStateCheck=run(fresh,20)==Status::returned && fresh.x[0]==0 && fresh.x[1]==42 && fresh.returnTarget==0xabcd;
    return r;
}
std::string nativeFixtureJson(const NativeFixtureReport& r) {
    std::ostringstream s;
    s<<std::boolalpha<<"{\n  \"schema\": 1,\n  \"fixture\": \"synthetic_a64_loop\",\n  \"passed\": "<<r.passed()
     <<",\n  \"budget_check\": "<<r.budgetCheck<<",\n  \"result_check\": "<<r.resultCheck
     <<",\n  \"invalid_pc_check\": "<<r.invalidPcCheck<<",\n  \"fresh_state_check\": "<<r.freshStateCheck
     <<",\n  \"x0\": "<<r.x0<<",\n  \"x1\": "<<r.x1<<",\n  \"return_target\": "<<r.returnTarget
     <<",\n  \"pc\": "<<r.pc<<",\n  \"game_execution\": false\n}\n";
    return s.str();
}
}

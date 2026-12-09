#include "port/startup_execution.hpp"
#include "port/boot.hpp"
using namespace port::startup_execution;
int main(){
    auto r=run(256,FixtureMode::normal);if(!r.passed()||r.steps!=19||r.trace.size()!=19)return 1;
    if(r.trace[0].module!="sdk"||r.trace[8].module!="main"||r.trace[16].module!="rtld"||r.trace[16].phase!="entry")return 2;
    if(run(0).stop!=Stop::budget||run(5).constructorsReturned!=1)return 3;
    if(run(256,FixtureMode::invalidOpcode).stop!=Stop::unsupported)return 4;
    if(run(256,FixtureMode::invalidMemory).stop!=Stop::memoryFault)return 5;
    if(run(256,FixtureMode::unresolved).stop!=Stop::linkBlocked)return 6;
    auto loop=run(300,FixtureMode::loop);if(loop.stop!=Stop::budget||loop.steps!=300||loop.trace.size()!=256)return 7;
    if(run(256,FixtureMode::badReturn).stop!=Stop::badReturn)return 8;
    if(run(256,FixtureMode::stackMismatch).stop!=Stop::stackMismatch)return 9;
    if(json(r).find("\"game_booted\":false")==std::string::npos)return 10;
    port::boot::LinkedImages images;auto inv=port::boot::linkModules(port::boot::startupFixture(),&images);
    if(!inv.complete||images.size()!=2||images.at("main").size()!=0x2300)return 11;
    return 0;
}

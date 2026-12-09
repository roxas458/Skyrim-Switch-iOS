#include "port/startup_execution.hpp"
#include <algorithm>
using namespace port::startup_execution;
int main(){
    auto r=run(256,FixtureMode::guest);
    if(!r.passed()||r.steps!=40||r.trace.size()!=40)return 1;
    if(r.calls!=2||r.maxDepth!=2||r.moduleTransitions!=2||r.stackValue!=41||r.x0!=42)return 2;
    if(std::none_of(r.trace.begin(),r.trace.end(),[](const auto& t){return t.phase=="entry"&&t.module=="sdk";}))return 3;
    if(run(256,FixtureMode::invalidTarget).stop!=Stop::invalidPC)return 4;
    if(run(256,FixtureMode::recursion).stop!=Stop::callDepth)return 5;
    if(run(256,FixtureMode::clobber).stop!=Stop::registerMismatch)return 6;
    if(run(20).stop!=Stop::budget)return 7;
    if(json(r).find("\"max_call_depth\":2")==std::string::npos||json(r).find("\"game_booted\":false")==std::string::npos)return 8;
    return 0;
}

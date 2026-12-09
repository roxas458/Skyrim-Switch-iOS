#include "port/a64.hpp"
#include "port/startup_execution.hpp"
using namespace port::a64;
using namespace port::startup_execution;
int main(){
    auto d=decode(0xf100a41f);if(d.op!=Op::subs||d.rd!=31||d.immediate!=41)return 1;
    auto f=arithmetic(41,41,true,true);if(f.value||!f.flags.z||!f.flags.c||f.flags.n||f.flags.v)return 2;
    f=arithmetic(0,1,true,true);if(f.value!=UINT64_MAX||f.flags.c||!f.flags.n||f.flags.z)return 3;
    f=arithmetic(0x7fffffff,1,false,false);if(f.value!=0x80000000||!f.flags.v||!f.flags.n||f.flags.c)return 4;
    f=arithmetic(UINT64_MAX,1,true,false);if(f.value||!f.flags.c||!f.flags.z||f.flags.v)return 5;
    f=arithmetic(0x8000000000000000ull,1,true,true);if(!f.flags.v||!f.flags.c||f.flags.n)return 6;
    if(!conditionHolds({false,true,true,false},0)||conditionHolds({false,true,true,false},1)||conditionHolds({false,true,true,false},8)||!conditionHolds({true,false,false,false},11))return 7;
    d=decode(0xea0a001f);if(d.op!=Op::logical||d.kind!=3||d.rm!=10||d.rd!=31)return 8;
    f=logic(41,1,true,3,0,0);if(f.value!=1||f.flags.z||f.flags.c||f.flags.v)return 9;
    if(logic(0,0x80000000,false,1,2,1).value!=0xc0000000||logic(0,1,false,1,3,1).value!=0x80000000)return 10;
    d=decode(0xa9bf7bfd);if(d.op!=Op::stp||d.mode!=3||d.displacement!=-16||d.rn!=31||d.rd!=29||d.rt2!=30)return 11;
    d=decode(0xa8c17bfd);if(d.op!=Op::ldp||d.mode!=1||d.displacement!=16)return 12;
    d=decode(0x54000161);if(d.op!=Op::bcond||d.condition!=1||d.displacement!=44)return 13;
    if(translate({0xf100a41f})||translate({0xa9bf7bfd})||translate({0x54000161}))return 14;
    auto r=run(256,FixtureMode::expanded);if(!r.passed()||r.steps!=53||r.conditionalBranches!=4||r.takenConditions||r.pairTransfers!=2||r.flagUpdates!=4)return 15;
    auto bad=run(256,FixtureMode::flagFailure);if(bad.passed()||bad.stop!=Stop::returned||bad.x0!=0||bad.takenConditions!=1||bad.pairTransfers!=2)return 16;
    if(json(r).find("\"pair_transfers\":2")==std::string::npos)return 17;
    return 0;
}

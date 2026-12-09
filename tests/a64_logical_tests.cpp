#include "port/a64.hpp"
#include "port/startup_execution.hpp"
using namespace port::a64;
using namespace port::startup_execution;
int main(){
    std::uint64_t mask=0;
    if(!logicalMask(true,1,0,3,mask)||mask!=15)return 1;
    if(!logicalMask(true,1,56,7,mask)||mask!=0xff00)return 2;
    if(!logicalMask(true,0,0,0x27,mask)||mask!=0x00ff00ff00ff00ffull)return 3;
    if(!logicalMask(false,0,1,0,mask)||mask!=0x80000000)return 4;
    if(!logicalMask(true,1,1,0,mask)||mask!=0x8000000000000000ull)return 5;
    if(logicalMask(false,1,0,3,mask)||logicalMask(true,1,0,63,mask)||logicalMask(true,0,0,63,mask))return 6;
    auto d=decode(0x92400c02u);if(d.op!=Op::logicalImmediate||d.immediate!=15||d.kind!=0)return 7;
    d=decode(0xf240001fu);if(d.kind!=3||d.rd!=31||d.immediate!=1)return 8;
    if(extendRegister(0xff,true,4,0)!=UINT64_MAX||extendRegister(0xffff,true,5,1)!=UINT64_MAX-1)return 9;
    if(extendRegister(0xffffffff,true,6,0)!=UINT64_MAX||extendRegister(0x1234ffff,false,1,1)!=0x1fffe)return 10;
    if(extendRegister(0xff,false,4,2)!=0xfffffffc||extendRegister(1,true,2,5)!=0)return 11;
    d=decode(0x8b268008u);if(d.op!=Op::extendedArithmetic||d.mode!=4||d.rm!=6||d.kind!=0)return 12;
    d=decode(0xeb20415fu);if(d.op!=Op::extendedArithmetic||d.kind!=3||d.rd!=31)return 13;
    if(conditionalSelect(7,9,true,1,{},0)!=10||conditionalSelect(7,9,true,2,{},0)!=UINT64_MAX-9||conditionalSelect(7,9,true,3,{},0)!=UINT64_MAX-8)return 14;
    if(conditionalSelect(7,9,true,3,{false,true,false,false},0)!=7||conditionalSelect(0,0xffffffff,false,1,{},0)!=0)return 15;
    for(auto word:{0x9a8207e5u,0xda8203e6u,0xda8207e7u})if(decode(word).op!=Op::select)return 16;
    d=decode(0xb7ffffe3u);if(d.op!=Op::testBranch||d.kind!=1||d.immediate!=63||d.displacement!=-4)return 17;
    if(translate({0x92400c02u})||translate({0x8b268008u})||translate({0x36000040u}))return 18;
    auto r=run();if(!r.passed()||!r.logicalVerified||r.steps!=54)return 19;
    if(r.immediateLogicOps!=4||r.extendedOps!=5||r.bitBranches!=2||r.takenBitBranches!=1||r.conditionalSelectOps!=3)return 20;
    auto bad=run(256,FixtureMode::logicalFailure);if(bad.passed()||bad.stop!=Stop::returned||bad.x0!=1)return 21;
    if(json(r).find("\"logical_verified\":true")==std::string::npos)return 22;
    return 0;
}

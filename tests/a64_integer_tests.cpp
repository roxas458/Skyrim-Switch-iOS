#include "port/a64.hpp"
#include "port/startup_execution.hpp"
using namespace port::a64;
using namespace port::startup_execution;
int main(){
    auto d=decode(0x8b1f0002);if(d.op!=Op::regArithmetic||d.rm!=31||d.kind!=0)return 1;
    d=decode(0xcb0300a7);if(d.op!=Op::regArithmetic||d.kind!=2)return 2;
    d=decode(0x9b037c44);if(d.op!=Op::multiply||d.ra!=31)return 3;
    d=decode(0x9b030c45);if(d.op!=Op::multiply||d.ra!=3)return 4;
    if(decode(0x9ac30886).op!=Op::divide||decode(0x9ac30d6d).kind!=1)return 5;
    if(divideValue(123,3,true,false)!=41||divideValue(UINT64_MAX-11,3,true,true)!=UINT64_MAX-3||divideValue(1,0,true,true)!=0)return 6;
    if(divideValue(0x8000000000000000ull,UINT64_MAX,true,true)!=0x8000000000000000ull||divideValue(0x80000000,0xffffffff,false,true)!=0x80000000)return 7;
    if(divideValue(0xfffffff4,3,false,true)!=0xfffffffc)return 8;
    if(shiftValue(3,2,true,0)!=12||shiftValue(12,2,true,1)!=3||shiftValue(UINT64_MAX-11,2,true,2)!=UINT64_MAX-2)return 9;
    if(shiftValue(3,66,true,3)!=0xc000000000000000ull||shiftValue(0xffffffff,32,false,0)!=0xffffffff)return 10;
    if(decode(0x9ac82c71).op!=Op::variableShift||decode(0x9ac82c71).kind!=3)return 11;
    d=decode(0xd3400c8e);if(d.op!=Op::bitfield||d.kind!=2||d.immediate!=3)return 12;
    if(bitfieldValue(0,123,true,2,0,3)!=11||bitfieldValue(0,UINT64_MAX-11,true,0,0,7)!=UINT64_MAX-11)return 13;
    if(bitfieldValue(255,3,true,1,60,3)!=0x3f||bitfieldValue(0,1,false,0,28,0)!=0xfffffff0)return 14;
    if(bitfieldValue(0,UINT64_MAX,true,2,0,63)!=UINT64_MAX||bitfieldValue(0,0xffffffff,false,2,0,31)!=0xffffffff)return 15;
    if(decode(0x9a9f00c0).op!=Op::select||decode(0x9a9f00c0).condition!=0)return 16;
    if(translate({0x8b1f0002})||translate({0xd3400c8e})||decode(0x13400000).op!=Op::unsupported)return 17;
    auto r=run(256,FixtureMode::integer);if(!r.passed()||!r.integerVerified||r.steps!=59||r.integerOps!=14||r.bitfieldOps!=3||r.divideOps!=2||r.selectOps!=1)return 18;
    auto bad=run(256,FixtureMode::integerFailure);if(bad.passed()||bad.stop!=Stop::returned||bad.x0!=1)return 19;
    if(json(r).find("\"integer_verified\":true")==std::string::npos)return 20;
    return 0;
}

#include "port/a64.hpp"
#include "port/startup_execution.hpp"
using namespace port::a64;
using namespace port::startup_execution;
int main(){
    auto d=decode(0xd0000009);if(d.op!=Op::adrp||d.displacement!=8192||d.rd!=9)return 1;
    d=decode(0x10ffffe0);if(d.op!=Op::adr||d.displacement!=-4)return 2;
    d=decode(0x7900018d);if(d.op!=Op::memory||d.size!=2||d.kind!=0||d.rn!=12)return 3;
    d=decode(0x3940018e);if(d.op!=Op::memory||d.size!=1||d.kind!=1||d.wide)return 4;
    d=decode(0x3980018f);if(d.kind!=2||!d.wide||d.size!=1)return 5;
    d=decode(0x79c00190);if(d.kind!=3||d.wide||d.size!=2)return 6;
    d=decode(0xb8aad985);if(d.op!=Op::memory||d.mode!=4||d.condition!=6||d.shift!=2||d.kind!=2||d.rm!=10)return 7;
    d=decode(0x18000108);if(d.op!=Op::memory||d.mode!=5||d.displacement!=32||d.size!=4||d.wide)return 8;
    d=decode(0x385ff58d);if(d.mode!=2||d.displacement!=-1)return 9;
    d=decode(0x38001d8e);if(d.mode!=3||d.displacement!=1)return 10;
    d=decode(0x38401187);if(d.mode!=1||d.displacement!=1)return 11;
    std::uint64_t addr=0;
    if(!offsetAddress(100,UINT64_MAX,true,2,addr)||addr!=96||offsetAddress(0,UINT64_MAX,true,0,addr)||offsetAddress(UINT64_MAX,1,false,0,addr)||offsetAddress(0,UINT64_MAX,false,1,addr))return 12;
    if(signExtend(0xff,8)!=UINT64_MAX||signExtend(0x80ff,16)!=0xffffffffffff80ffull||signExtend(0x7f,8)!=127)return 13;
    if(decode(0xd8000000).op!=Op::unsupported||decode(0x3d400000).op!=Op::unsupported||translate({0xd0000009})||translate({0x3940018e}))return 14;
    auto r=run(256,FixtureMode::addressing);if(!r.passed()||!r.dataVerified||r.steps!=59)return 15;
    if(r.addressOps!=3||r.dataLoads!=8||r.dataStores!=3||r.signedLoads!=2||r.literalLoads!=1||r.registerOffsets!=2||r.writebacks!=2)return 16;
    if(run(256,FixtureMode::badDataAddress).stop!=Stop::memoryFault||run(256,FixtureMode::badLiteral).stop!=Stop::memoryFault)return 17;
    if(json(r).find("\"data_verified\":true")==std::string::npos)return 18;
    return 0;
}

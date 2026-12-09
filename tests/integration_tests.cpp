#include "port/integration.hpp"
#include "port/a64.hpp"
#include "port/horizon.hpp"
using namespace port::integration;
void word(port::nso::Bytes& b,unsigned index,std::uint32_t v){for(unsigned i=0;i<4;++i)b[0x100+4*index+i]=static_cast<std::uint8_t>(v>>(8*i));}
int main(){
    auto r=selfTest();if(!r.passed())return 1;
    auto f=fixture();auto p=inspectModule(f);
    if(!p.headerValid||!p.scanned||p.decodedWords!=6||p.unsupportedWords)return 2;
    if(runSynthetic(f,2).stop!=Stop::budget)return 3;
    auto bad=f;word(bad,0,0xffffffff);if(runSynthetic(bad,20).stop!=Stop::unsupportedInstruction)return 4;
    p=inspectModule(bad);if(p.unsupportedWords!=1||p.decodedWords!=5||p.firstUnsupportedOffset!=0)return 5;
    bad=f;word(bad,1,0xd41fffe1);if(runSynthetic(bad,20).stop!=Stop::syscallFault)return 6;
    bad=f;word(bad,0,0xd2800001);if(runSynthetic(bad,20).stop!=Stop::memoryFault)return 7;
    bad=f;word(bad,0,0x14000020);if(runSynthetic(bad,20).stop!=Stop::invalidPC)return 8;
    bad=f;bad[0]=0;if(runSynthetic(bad,20).stop!=Stop::invalidModule||inspectModule(bad).headerValid)return 9;
    if(port::a64::translate({0xd4000021}))return 10;
    if(reportJson(r).find("\"game_booted\": false")==std::string::npos)return 11;
    return 0;
}

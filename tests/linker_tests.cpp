#include "port/boot.hpp"
using namespace port::boot;
std::uint64_t read64(const port::nso::Bytes& b,std::size_t p){std::uint64_t v=0;for(unsigned i=0;i<8;++i)v|=std::uint64_t(b[p+i])<<(i*8);return v;}
int main(){
    auto fixtures=linkerFixture();
    auto result=linkModules(fixtures);
    if(!result.complete||!result.mainPresent||result.modules.size()!=2)return 1;
    auto& main=result.modules[0];auto& sdk=result.modules[1];
    if(main.name!="main"||sdk.name!="sdk"||main.plannedBase!=0x40000000||sdk.plannedBase!=0x40010000)return 2;
    if(!main.linkAttempted||!main.relocationValid||main.externalApplied!=1||main.unresolved||!main.missingDependencies.empty())return 3;
    if(!sdk.exportsComplete||sdk.exports.size()!=1||sdk.exports[0].offset!=0x22f8)return 4;
    LinkContext c;c.base=0x50000000;c.symbols["libfixture.so"]=sdk.plannedBase+sdk.exports[0].offset;
    port::nso::Bytes image;auto m=inspect(fixtures[0].file,&image,&c);
    if(!m.relocationValid||read64(image,0x22e0)!=0x50000020||read64(image,0x22e8)!=0x500022e4||read64(image,0x22f0)!=0x400122f8)return 5;
    auto missing=linkModules({fixtures[0]});
    if(missing.modules[0].externalApplied||missing.modules[0].unresolved!=1||missing.modules[0].missingDependencies.size()!=1)return 6;
    auto duplicate=fixtures[1];duplicate.name="other.nso";fixtures.push_back(duplicate);
    auto ambiguous=linkModules(fixtures);
    if(ambiguous.modules[0].externalApplied||ambiguous.modules[0].unresolved!=1)return 7;
    fixtures.push_back(fixtures[0]);if(linkModules(fixtures).complete)return 8;
    if(json(result).find("\"external_applied\":1")==std::string::npos||json(result).find("\"game_booted\":false")==std::string::npos)return 9;
    return 0;
}

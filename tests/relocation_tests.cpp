#include "port/boot.hpp"
#include <cstdint>
using namespace port::boot;
std::uint64_t read(const port::nso::Bytes& b,std::size_t p){std::uint64_t v=0;for(unsigned i=0;i<8;++i)v|=std::uint64_t(b[p+i])<<(8*i);return v;}
void write(port::nso::Bytes& b,std::size_t p,std::uint64_t v){for(unsigned i=0;i<8;++i)b[p+i]=static_cast<std::uint8_t>(v>>(8*i));}
int main(){
    port::nso::Bytes image;
    auto f=relocationFixture();auto m=inspect(f,&image);
    if(!m.dynamicValid||!m.relocationValid||!m.symbolTableKnown||m.symbolCount!=3)return 1;
    if(m.relativeApplied!=1||m.localApplied!=1||m.unresolved!=1||m.unsupported)return 2;
    if(image.size()!=0x2300||read(image,0x22e0)!=0x40000020||read(image,0x22e8)!=0x400022e4||read(image,0x22f0)!=0)return 3;
    if(m.imports.size()!=1||m.imports[0]!="libfixture.so")return 4;
    auto bad=f;write(bad,0x360,0x20);m=inspect(bad,&image);if(m.relocationValid||!image.empty())return 5;
    bad=f;write(bad,0x378,0x22e0);m=inspect(bad,&image);if(m.relocationValid||m.relativeApplied||!image.empty())return 6;
    bad=f;write(bad,0x380,(99ull<<32)|257);if(inspect(bad).relocationValid)return 7;
    bad=f;write(bad,0x368,1032);m=inspect(bad);if(!m.relocationValid||m.unsupported!=1||m.relativeApplied)return 8;
    bad=f;write(bad,0x370,0x8000000000000000ull);if(inspect(bad).relocationValid)return 9;
    bad=f;write(bad,0x2e0,0);if(inspect(bad).relocationValid)return 10;
    auto basic=fixture();m=inspect(basic,&image);if(!m.relocationValid||m.relativeApplied!=1||read(image,0x20f0)!=0x40000020)return 11;
    return 0;
}

#include "port/nso.hpp"
#include <algorithm>
using port::nso::Bytes;
void put(Bytes& b,std::size_t p,std::uint32_t v) {
    for(unsigned i=0;i<4;++i)b[p+i]=static_cast<std::uint8_t>(v>>(8*i));
}
Bytes fixture() {
    Bytes b(0x10d,0);
    b[0]='N';b[1]='S';b[2]='O';b[3]='0';
    put(b,0x10,0x100);put(b,0x14,0);put(b,0x18,4);put(b,0x60,4);
    put(b,0x20,0x104);put(b,0x24,0x1000);put(b,0x28,4);put(b,0x64,4);
    put(b,0x30,0x108);put(b,0x34,0x2000);put(b,0x38,4);put(b,0x68,4);
    put(b,0x3c,8);
    b[0x100]=42;b[0x104]=23;b[0x108]=7;
    return b;
}
int main() {
    auto b=fixture();
    auto r=port::nso::inspect(b,b.size());
    if(!r || r.header.imageSize!=0x200c || r.header.bssSize!=8) return 1;
    auto image=port::nso::loadAnalysisImage(b);
    if(!image || image.bytes[0]!=42 || image.bytes[0x1000]!=23 || image.bytes[0x2000]!=7) return 2;
    if(!std::all_of(image.bytes.begin()+0x2004,image.bytes.end(),[](auto n){return n==0;})) return 3;
    auto bad=b;bad[0]='X';if(port::nso::inspect(bad,bad.size()))return 4;
    bad=b;bad.resize(255);if(port::nso::inspect(bad,bad.size()))return 5;
    bad=b;put(bad,0x30,0xffffffff);if(port::nso::inspect(bad,bad.size()))return 6;
    bad=b;put(bad,0x24,2);if(port::nso::inspect(bad,bad.size()))return 7;
    bad=b;put(bad,0x20,0x102);if(port::nso::inspect(bad,bad.size()))return 8;
    bad=b;put(bad,0x3c,0xffffffff);if(port::nso::inspect(bad,bad.size()))return 9;
    bad=b;put(bad,12,0x80);if(port::nso::inspect(bad,bad.size()))return 10;
    bad=b;put(bad,0x60,3);if(port::nso::inspect(bad,bad.size()))return 11;
    auto compressed=b;put(compressed,12,4);put(compressed,0x68,5);
    compressed[0x108]=0x40;compressed[0x109]=1;compressed[0x10a]=2;compressed[0x10b]=3;compressed[0x10c]=4;
    image=port::nso::loadAnalysisImage(compressed);
    if(!image||image.bytes[0x2000]!=1||image.bytes[0x2003]!=4)return 12;
    compressed[0x108]=0xf0;if(port::nso::loadAnalysisImage(compressed))return 13;
    auto match=b; match.resize(0x112); put(match,12,4);put(match,0x38,12);put(match,0x68,10);
    // 1 literal, 6-byte overlapping match, 5 final literals.
    match[0x108]=0x12;match[0x109]=9;match[0x10a]=1;match[0x10b]=0;
    match[0x10c]=0x50;for(int i=0;i<5;++i)match[0x10d+i]=static_cast<std::uint8_t>(i+1);
    image=port::nso::loadAnalysisImage(match);
    if(!image||image.bytes[0x2006]!=9||image.bytes[0x200b]!=5)return 14;
    match[0x10a]=0;if(port::nso::loadAnalysisImage(match))return 15;
    return 0;
}

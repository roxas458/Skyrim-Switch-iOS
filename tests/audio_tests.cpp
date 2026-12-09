#include "port/audio.hpp"
#include <algorithm>
#include <cstdint>
#include <string>
using namespace port::audio;
std::uint32_t read(const std::vector<std::uint8_t>& b,std::size_t offset,unsigned n){
    std::uint32_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint32_t(b[offset+i])<<(8*i);return v;
}
int main(){
    if(!selfTest())return 1;
    auto p=testTone();auto b=wav(p);
    if(read(b,4,4)!=b.size()-8||read(b,40,4)!=p.samples.size()*2)return 2;
    if(read(b,20,2)!=1||read(b,22,2)!=1||read(b,24,4)!=48000||read(b,28,4)!=96000||read(b,34,2)!=16)return 3;
    auto max=*std::max_element(p.samples.begin(),p.samples.end());
    auto min=*std::min_element(p.samples.begin(),p.samples.end());
    if(max<1000||max>1600||min>-1000||min<-1600)return 4;
    Pcm stereo{22050,2,{0,-1,32767,-32768}};
    b=wav(stereo);
    if(b.size()!=52||read(b,22,2)!=2||read(b,32,2)!=4||read(b,46,2)!=65535||read(b,50,2)!=32768)return 5;
    stereo.samples.pop_back();if(valid(stereo)||!wav(stereo).empty())return 6;
    stereo.channels=0;if(valid(stereo))return 7;
    p.rate=0;if(valid(p))return 8;
    if(valid(Pcm{}))return 9;
    return 0;
}

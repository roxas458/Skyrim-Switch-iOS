#include "port/audio.hpp"
#include <algorithm>
#include <cmath>
namespace port::audio {
namespace {
constexpr std::size_t maxSamples=48000*2*30;
void put(std::vector<std::uint8_t>& v,std::uint32_t n,unsigned count) {
    for(unsigned i=0;i<count;++i)v.push_back(static_cast<std::uint8_t>(n>>(8*i)));
}
void tag(std::vector<std::uint8_t>& v,const char* s) {
    for(unsigned i=0;i<4;++i)v.push_back(static_cast<std::uint8_t>(s[i]));
}
}
bool valid(const Pcm& p) noexcept {
    return p.rate>=8000&&p.rate<=48000&&(p.channels==1||p.channels==2)&&
        !p.samples.empty()&&p.samples.size()<=maxSamples&&p.samples.size()%p.channels==0;
}
Pcm testTone() {
    Pcm p;
    const unsigned frames=p.rate/4;
    p.samples.resize(frames);
    for(unsigned i=0;i<frames;++i) {
        const double envelope=std::min({1.0,double(i)/480.0,double(frames-1-i)/480.0});
        p.samples[i]=static_cast<std::int16_t>(std::lround(1600*envelope*std::sin(2*3.141592653589793*440*i/p.rate)));
    }
    return p;
}
std::vector<std::uint8_t> wav(const Pcm& p) {
    if(!valid(p))return {};
    std::vector<std::uint8_t> out;
    auto size=static_cast<std::uint32_t>(p.samples.size()*2);
    out.reserve(44+size);
    tag(out,"RIFF");put(out,36+size,4);tag(out,"WAVE");
    tag(out,"fmt ");put(out,16,4);put(out,1,2);put(out,p.channels,2);
    put(out,p.rate,4);put(out,p.rate*p.channels*2,4);put(out,p.channels*2,2);put(out,16,2);
    tag(out,"data");put(out,size,4);
    for(auto s:p.samples)put(out,static_cast<std::uint16_t>(s),2);
    return out;
}
bool selfTest() {
    auto p=testTone();auto b=wav(p);
    return valid(p)&&p.samples.size()==12000&&p.samples.front()==0&&p.samples.back()==0&&
        b.size()==24044&&b[0]=='R'&&b[8]=='W'&&b[36]=='d';
}
}

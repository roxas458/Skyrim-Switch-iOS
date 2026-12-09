#include "port/a64.hpp"
using namespace port::a64;
int main() {
    auto d=decode(0xd2800060);if(d.op!=Op::movz||!d.wide||d.rd!=0||d.immediate!=3)return 1;
    d=decode(0x92800000);if(d.op!=Op::movn)return 2;
    d=decode(0xf2a24680);if(d.op!=Op::movk||d.shift!=16)return 3;
    d=decode(0x52c00000);if(d.op!=Op::unsupported)return 4;
    d=decode(0x910043ff);if(d.op!=Op::add||d.rd!=31||d.rn!=31||d.immediate!=16)return 5;
    d=decode(0xd1000400);if(d.op!=Op::sub||d.immediate!=1)return 6;
    d=decode(0xb5ffffe0);if(d.op!=Op::cbnz||d.displacement!=-4)return 7;
    d=decode(0x34000040);if(d.op!=Op::cbz||d.displacement!=8||d.wide)return 8;
    if(decode(0xd65f03c0).op!=Op::ret||decode(0xd503201f).op!=Op::nop)return 9;
    if(decode(0x94000000).op!=Op::bl||decode(0xb1000400).op!=Op::unsupported)return 10;
    auto t=translate({0xd2800060,0xd1000400,0xb5ffffe0,0x52800541,0xd65f03c0});
    if(!t||t.blockStarts!=std::vector<std::size_t>{0,1,3}||t.source.empty())return 11;
    if(translate({0x14000002})||translate({0xffffffff})||translate({}))return 12;
    if(!translate({0x14000000})||!translate({0xd503201f}))return 13;
    if(decode(0xd63f0120).op!=Op::blr||decode(0xd61f0140).op!=Op::br||decode(0x97ffffff).displacement!=-4)return 14;
    if(decode(0xd63f03e0).op!=Op::unsupported||translate({0x94000000})||translate({0xd63f0120}))return 15;
    return 0;
}

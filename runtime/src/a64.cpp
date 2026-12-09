#include "port/a64.hpp"
#include <set>
#include <sstream>
namespace port::a64 {
namespace {
std::int64_t sign(std::uint32_t v,unsigned n) {
    return static_cast<std::int64_t>(v) - ((v & (1u<<(n-1))) ? (std::int64_t(1)<<n) : 0);
}
std::string reg(unsigned r,bool sp) {
    return r==31 ? (sp ? "s.sp" : "0ULL") : "s.x["+std::to_string(r)+"]";
}
std::string width(std::string expr,bool wide) {
    return wide ? "("+expr+")" : "std::uint64_t(std::uint32_t("+expr+"))";
}
std::string literal(std::uint64_t v) { return std::to_string(v)+"ULL"; }
}
Instruction decode(std::uint32_t w) noexcept {
    Instruction d; d.wide=(w>>31)!=0; d.rd=w&31; d.rn=(w>>5)&31;
    if(w==0xd503201f) d.op=Op::nop;
    else if((w&0x7f800000u)==0x52800000u || (w&0x7f800000u)==0x12800000u || (w&0x7f800000u)==0x72800000u) {
        d.shift=((w>>21)&3)*16;
        if(!d.wide && d.shift>=32) return d;
        d.immediate=std::uint64_t((w>>5)&0xffff)<<d.shift;
        d.op=((w>>29)&3)==2?Op::movz:((w>>29)&3)==0?Op::movn:Op::movk;
    } else if((w&0x3f800000u)==0x11000000u) {
        d.op=(w&(1u<<30))?Op::sub:Op::add;
        d.immediate=std::uint64_t((w>>10)&0xfff)<<((w&(1u<<22))?12:0);
    } else if((w&0x7c000000u)==0x14000000u) {
        d.op=(w>>31)?Op::bl:Op::b; d.displacement=sign(w&0x03ffffffu,26)*4;
    } else if((w&0x7e000000u)==0x34000000u) {
        d.op=(w&(1u<<24))?Op::cbnz:Op::cbz;
        d.displacement=sign((w>>5)&0x7ffffu,19)*4;
    } else if((w&0xffe0001fu)==0xd4000001u) {
        d.op=Op::svc;d.immediate=(w>>5)&0xffff;
    } else if((w&0xbfc00000u)==0xb9000000u || (w&0xbfc00000u)==0xb9400000u) {
        d.op=(w&(1u<<22))?Op::ldr:Op::str;
        d.immediate=std::uint64_t((w>>10)&0xfff)*(d.wide?8:4);
    } else if(((w&0xfffffc1fu)==0xd61f0000u||(w&0xfffffc1fu)==0xd63f0000u)&&d.rn!=31) {
        d.op=(w&(1u<<21))?Op::blr:Op::br;
    } else if((w&0xfffffc1fu)==0xd65f0000u && d.rn!=31) d.op=Op::ret;
    return d;
}
Translation translate(const std::vector<std::uint32_t>& words) {
    Translation t;
    if(words.empty() || words.size()>4096) {t.error="Expected 1..4096 instruction words";return t;}
    std::set<std::size_t> leaders{0};
    std::vector<Instruction> decoded;
    auto target=[](std::size_t i,const Instruction& d){return std::int64_t(i)+d.displacement/4;};
    for(std::size_t i=0;i<words.size();++i) {
        auto d=decode(words[i]); decoded.push_back(d);
        if(d.op==Op::unsupported||d.op==Op::svc||d.op==Op::ldr||d.op==Op::str||d.op==Op::bl||d.op==Op::blr||d.op==Op::br) {t.error="Unsupported word at index "+std::to_string(i);return t;}
        if(d.op==Op::b||d.op==Op::cbz||d.op==Op::cbnz) {
            auto j=target(i,d);
            if(j<0||j>=static_cast<std::int64_t>(words.size())) {t.error="Branch outside translation region at index "+std::to_string(i);return t;}
            leaders.insert(static_cast<std::size_t>(j));
        }
        if((d.op==Op::b||d.op==Op::cbz||d.op==Op::cbnz||d.op==Op::ret)&&i+1<words.size())leaders.insert(i+1);
    }
    t.blockStarts.assign(leaders.begin(),leaders.end());
    std::ostringstream s;
    s<<"#pragma once\n#include <cstdint>\nnamespace translated_a64 {\n"
     <<"struct State { std::uint64_t x[31]{}; std::uint64_t sp=0, pc=0, returnTarget=0; };\n"
     <<"enum class Status { returned, fell_through, budget_exhausted, invalid_pc };\n"
     <<"inline Status run(State& s, std::uint64_t budget) {\n"
     <<"while(budget != 0) { --budget; switch(s.pc) {\n";
    for(std::size_t i=0;i<decoded.size();++i) {
        const auto& d=decoded[i]; s<<"case "<<i*4<<"ULL: {\n";
        auto next=[&](){s<<"s.pc="<<(i+1)*4<<"ULL; break;\n";};
        switch(d.op) {
        case Op::movz:case Op::movn:case Op::movk: {
            if(d.rd!=31) {
                auto v=literal(d.immediate);
                if(d.op==Op::movn) v="~"+v;
                if(d.op==Op::movk) v="("+reg(d.rd,false)+" & ~"+literal(0xffffULL<<d.shift)+") | "+v;
                s<<reg(d.rd,false)<<"="<<width(v,d.wide)<<";\n";
            }
            next();break;
        }
        case Op::add:case Op::sub:
            s<<reg(d.rd,true)<<"="<<width(reg(d.rn,true)+(d.op==Op::add?" + ":" - ")+literal(d.immediate),d.wide)<<";\n";
            next();break;
        case Op::nop:next();break;
        case Op::b:s<<"s.pc="<<target(i,d)*4<<"ULL; break;\n";break;
        case Op::cbz:case Op::cbnz:
            s<<"s.pc=("<<width(reg(d.rd,false),d.wide)<<(d.op==Op::cbz?" == 0":" != 0")<<") ? "<<target(i,d)*4<<"ULL : "<<(i+1)*4<<"ULL; break;\n";break;
        case Op::ret:
            s<<"s.returnTarget="<<reg(d.rn,false)<<"; return Status::returned;\n";break;
        default:t.error="Unexpected decoder state";return t;
        }
        s<<"}\n";
    }
    s<<"case "<<words.size()*4<<"ULL: return Status::fell_through;\n"
      <<"default: return Status::invalid_pc;\n}}\nreturn Status::budget_exhausted;\n}\n}\n";
    t.source=s.str();return t;
}
}

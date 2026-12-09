#include "port/a64.hpp"
#include <set>
#include <limits>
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
    } else if((w&0x1f000000u)==0x10000000u) {
        d.op=(w>>31)?Op::adrp:Op::adr;d.wide=true;
        d.displacement=sign((((w>>5)&0x7ffffu)<<2)|((w>>29)&3),21)*(d.op==Op::adrp?4096:1);
    } else if((w&0x1f800000u)==0x11000000u) {
        const bool sub=(w&(1u<<30))!=0,flags=(w&(1u<<29))!=0;
        d.op=flags?(sub?Op::subs:Op::adds):(sub?Op::sub:Op::add);
        d.immediate=std::uint64_t((w>>10)&0xfff)<<((w&(1u<<22))?12:0);
    } else if((w&0x1f800000u)==0x12000000u) {
        d.kind=(w>>29)&3;
        if(!logicalMask(d.wide,(w>>22)&1,(w>>16)&63,(w>>10)&63,d.immediate))return d;
        d.op=Op::logicalImmediate;
    } else if((w&0x1fe00000u)==0x0b200000u) {
        d.kind=(w>>29)&3;d.mode=(w>>13)&7;d.shift=(w>>10)&7;d.rm=(w>>16)&31;
        if(d.shift>4)return d;
        d.op=Op::extendedArithmetic;
    } else if((w&0x1f200000u)==0x0b000000u) {
        d.mode=(w>>22)&3;d.shift=(w>>10)&63;d.rm=(w>>16)&31;d.kind=(w>>29)&3;
        if(d.mode==3||(!d.wide&&d.shift>=32))return d;
        d.op=Op::regArithmetic;
    } else if((w&0x7fe00000u)==0x1b000000u) {
        d.rm=(w>>16)&31;d.ra=(w>>10)&31;d.kind=(w>>15)&1;d.op=Op::multiply;
    } else if((w&0x7fe0f800u)==0x1ac00800u) {
        d.rm=(w>>16)&31;d.kind=(w>>10)&1;d.op=Op::divide;
    } else if((w&0x7fe0f000u)==0x1ac02000u) {
        d.rm=(w>>16)&31;d.kind=(w>>10)&3;d.op=Op::variableShift;
    } else if((w&0x1f800000u)==0x13000000u) {
        d.kind=(w>>29)&3;d.shift=(w>>16)&63;d.immediate=(w>>10)&63;
        if(d.kind==3||((w>>22)&1)!=unsigned(d.wide)||(!d.wide&&(d.shift>=32||d.immediate>=32)))return d;
        d.op=Op::bitfield;
    } else if((w&0x3fe00800u)==0x1a800000u) {
        d.rm=(w>>16)&31;d.condition=(w>>12)&15;d.kind=((w>>29)&2)|((w>>10)&1);d.op=Op::select;
    } else if((w&0xff000010u)==0x54000000u) {
        d.op=Op::bcond;d.condition=w&15;d.displacement=sign((w>>5)&0x7ffffu,19)*4;
    } else if((w&0x1f200000u)==0x0a000000u) {
        d.kind=(w>>29)&3;d.mode=(w>>22)&3;d.shift=(w>>10)&63;d.rm=(w>>16)&31;
        if(!d.wide&&d.shift>=32)return d;
        d.op=Op::logical;
    } else if((w&0x7e000000u)==0x28000000u) {
        unsigned opc=(w>>30)&3;d.mode=(w>>23)&3;d.rt2=(w>>10)&31;
        if((opc!=0&&opc!=2)||!d.mode)return d;
        d.wide=opc==2;bool load=(w&(1u<<22))!=0;
        if(load&&d.rd==d.rt2)return d;
        if(d.mode!=2&&d.rn!=31&&(d.rn==d.rd||d.rn==d.rt2))return d;
        d.displacement=sign((w>>15)&127,7)*(d.wide?8:4);
        d.op=load?Op::ldp:Op::stp;
    } else if((w&0x7c000000u)==0x14000000u) {
        d.op=(w>>31)?Op::bl:Op::b; d.displacement=sign(w&0x03ffffffu,26)*4;
    } else if((w&0x7e000000u)==0x36000000u) {
        d.kind=(w>>24)&1;d.immediate=((w>>31)<<5)|((w>>19)&31);
        d.displacement=sign((w>>5)&0x3fffu,14)*4;d.op=Op::testBranch;
    } else if((w&0x7e000000u)==0x34000000u) {
        d.op=(w&(1u<<24))?Op::cbnz:Op::cbz;
        d.displacement=sign((w>>5)&0x7ffffu,19)*4;
    } else if((w&0xffe0001fu)==0xd4000001u) {
        d.op=Op::svc;d.immediate=(w>>5)&0xffff;
    } else if((w&0xbfc00000u)==0xb9000000u || (w&0xbfc00000u)==0xb9400000u) {
        d.op=(w&(1u<<22))?Op::ldr:Op::str;
        d.immediate=std::uint64_t((w>>10)&0xfff)*(d.wide?8:4);
    } else if((w&0x3f000000u)==0x18000000u) {
        // Integer LDR literal (W/X) and LDRSW literal; exclude PRFM/SIMD.
        unsigned opc=w>>30;if(opc==3)return d;
        d.op=Op::memory;d.mode=5;d.kind=opc==2?2:1;
        d.size=opc==1?8:4;d.wide=opc!=0;
        d.displacement=sign((w>>5)&0x7ffffu,19)*4;
    } else if((w&0x3f000000u)==0x39000000u ||
              (w&0x3f200000u)==0x38000000u ||
              (w&0x3f200c00u)==0x38200800u) {
        unsigned scale=w>>30,opc=(w>>22)&3;
        if((scale==3&&opc>=2)||(scale==2&&opc==3))return d;
        d.size=1u<<scale;d.kind=opc;d.wide=scale==3||opc==2;
        if((w&0x3f000000u)==0x39000000u){
            d.mode=0;d.immediate=std::uint64_t((w>>10)&0xfff)*d.size;
        }else if(w&(1u<<21)){
            d.mode=4;d.rm=(w>>16)&31;d.condition=(w>>13)&7;
            if(d.condition!=2&&d.condition!=3&&d.condition!=6&&d.condition!=7)return d;
            d.shift=(w&(1u<<12))?scale:0;
        }else{
            unsigned mode=(w>>10)&3;if(mode==2)return d;
            d.mode=mode==0?1:mode==1?2:3;
            d.displacement=sign((w>>12)&0x1ffu,9);
            if(d.mode!=1&&d.rn!=31&&d.rd==d.rn)return d;
        }
        d.op=Op::memory;
    } else if(((w&0xfffffc1fu)==0xd61f0000u||(w&0xfffffc1fu)==0xd63f0000u)&&d.rn!=31) {
        d.op=(w&(1u<<21))?Op::blr:Op::br;
    } else if((w&0xfffffc1fu)==0xd65f0000u && d.rn!=31) d.op=Op::ret;
    return d;
}
std::uint64_t signExtend(std::uint64_t value,unsigned bits) noexcept {
    if(!bits||bits>64)return 0;
    if(bits==64)return value;
    auto mask=(1ull<<bits)-1;value&=mask;
    return (value&(1ull<<(bits-1)))?(value|~mask):value;
}
bool offsetAddress(std::uint64_t base,std::uint64_t offset,bool signedOffset,unsigned shift,std::uint64_t& result) noexcept {
    if(shift>=64)return false;
    bool negative=signedOffset&&(offset>>63);
    auto magnitude=negative?~offset+1:offset;
    if(magnitude>(UINT64_MAX>>shift))return false;
    magnitude<<=shift;
    if(negative){if(magnitude>base)return false;result=base-magnitude;}
    else{if(magnitude>UINT64_MAX-base)return false;result=base+magnitude;}
    return true;
}
AluResult arithmetic(std::uint64_t a,std::uint64_t b,bool wide,bool subtract) noexcept {
    const std::uint64_t mask=wide?UINT64_MAX:0xffffffffull,signBit=wide?(1ull<<63):(1ull<<31);
    a&=mask;b&=mask;
    auto value=(subtract?a-b:a+b)&mask;
    const bool carry=subtract?a>=b:value<a;
    const bool overflow=(subtract?((a^b)&(a^value)):((~(a^b))&(a^value)))&signBit;
    return {value,{bool(value&signBit),value==0,carry,overflow}};
}
AluResult logic(std::uint64_t a,std::uint64_t b,bool wide,unsigned kind,unsigned shiftType,unsigned amount) noexcept {
    const unsigned bits=wide?64:32;
    const std::uint64_t mask=wide?UINT64_MAX:0xffffffffull,signBit=1ull<<(bits-1);
    a&=mask;b&=mask;
    if(amount>=bits||kind>3||shiftType>3)return {};
    if(amount){
        if(shiftType==0)b=(b<<amount)&mask;
        else if(shiftType==1)b>>=amount;
        else if(shiftType==2){bool negative=b&signBit;b>>=amount;if(negative)b|=mask^(mask>>amount);}
        else b=((b>>amount)|(b<<(bits-amount)))&mask;
    }
    const auto value=kind==1?(a|b):kind==2?(a^b):(a&b);
    return {value,{bool(value&signBit),value==0,false,false}};
}
bool conditionHolds(Flags f,unsigned cond) noexcept {
    if(cond>15)return false;
    bool yes=false;
    switch(cond>>1){
    case 0:yes=f.z;break;case 1:yes=f.c;break;case 2:yes=f.n;break;case 3:yes=f.v;break;
    case 4:yes=f.c&&!f.z;break;case 5:yes=f.n==f.v;break;case 6:yes=!f.z&&f.n==f.v;break;
    case 7:return true;
    }
    return (cond&1)?!yes:yes;
}
std::uint64_t shiftValue(std::uint64_t v,std::uint64_t amount,bool wide,unsigned kind) noexcept {
    const unsigned bits=wide?64:32;
    const auto mask=wide?UINT64_MAX:0xffffffffull;
    v&=mask;unsigned n=static_cast<unsigned>(amount&(bits-1));
    if(!n)return v;
    switch(kind){
    case 0:return (v<<n)&mask;
    case 1:return v>>n;
    case 2:return (v>>n)|((v&(1ull<<(bits-1)))?(mask^(mask>>n)):0);
    case 3:return ((v>>n)|(v<<(bits-n)))&mask;
    default:return 0;
    }
}
std::uint64_t divideValue(std::uint64_t a,std::uint64_t b,bool wide,bool signedDivision) noexcept {
    const auto mask=wide?UINT64_MAX:0xffffffffull;
    const auto signBit=wide?(1ull<<63):(1ull<<31);
    a&=mask;b&=mask;if(!b)return 0;
    if(!signedDivision)return a/b;
    bool negA=(a&signBit)!=0,negB=(b&signBit)!=0;
    auto magnitudeA=negA?((~a+1)&mask):a;
    auto magnitudeB=negB?((~b+1)&mask):b;
    auto q=magnitudeA/magnitudeB;
    return (negA!=negB?~q+1:q)&mask;
}
std::uint64_t bitfieldValue(std::uint64_t dest,std::uint64_t src,bool wide,unsigned kind,unsigned r,unsigned s) noexcept {
    const unsigned bits=wide?64:32;
    const auto mask=wide?UINT64_MAX:0xffffffffull;
    if(r>=bits||s>=bits||kind>2)return 0;
    src&=mask;dest&=mask;
    auto ones=[](unsigned n)->std::uint64_t{return n==64?UINT64_MAX:(1ull<<n)-1;};
    unsigned width=s>=r?s-r+1:s+1;
    unsigned low=s>=r?0:bits-r;
    auto fieldMask=ones(width)<<low;
    auto value=s>=r?(src>>r)&fieldMask:(src<<low)&fieldMask;
    if(kind==1)return (dest&~fieldMask)|value;
    if(kind==0&&(value&(1ull<<(low+width-1))))value|=~ones(low+width);
    return value&mask;
}
bool logicalMask(bool wide,unsigned n,unsigned r,unsigned s,std::uint64_t& result) noexcept {
    result=0;
    if(n>1||r>63||s>63||(!wide&&n))return false;
    unsigned encoded=(n<<6)|((~s)&63),len=0;
    for(unsigned i=encoded;i>1;i>>=1)++len;
    if(len<1)return false;
    unsigned width=1u<<len,bits=wide?64:32,levels=width-1;
    if(width>bits||(s&levels)==levels)return false;
    unsigned count=(s&levels)+1,rotate=r&levels;
    std::uint64_t element=(1ull<<count)-1;
    const auto elementMask=width==64?UINT64_MAX:(1ull<<width)-1;
    if(rotate)element=((element>>rotate)|(element<<(width-rotate)))&elementMask;
    for(unsigned i=0;i<bits;i+=width)result|=element<<i;
    return true;
}
std::uint64_t extendRegister(std::uint64_t value,bool wide,unsigned option,unsigned shift) noexcept {
    if(option>7||shift>4)return 0;
    unsigned bits=wide?64:32;
    unsigned sourceBits=8u<<(option&3);
    if(sourceBits>bits)sourceBits=bits;
    if(option&4)value=signExtend(value,sourceBits);
    else if(sourceBits<64)value&=(1ull<<sourceBits)-1;
    return (value<<shift)&(wide?UINT64_MAX:0xffffffffull);
}
std::uint64_t conditionalSelect(std::uint64_t yes,std::uint64_t no,bool wide,unsigned kind,Flags flags,unsigned condition) noexcept {
    if(!conditionHolds(flags,condition)){
        yes=kind==1?no+1:kind==2?~no:kind==3?0ull-no:no;
    }
    return yes&(wide?UINT64_MAX:0xffffffffull);
}
Translation translate(const std::vector<std::uint32_t>& words) {
    Translation t;
    if(words.empty() || words.size()>4096) {t.error="Expected 1..4096 instruction words";return t;}
    std::set<std::size_t> leaders{0};
    std::vector<Instruction> decoded;
    auto target=[](std::size_t i,const Instruction& d){return std::int64_t(i)+d.displacement/4;};
    for(std::size_t i=0;i<words.size();++i) {
        auto d=decode(words[i]); decoded.push_back(d);
        if(d.op==Op::unsupported||d.op==Op::svc||d.op==Op::ldr||d.op==Op::str||d.op==Op::bl||d.op==Op::blr||d.op==Op::br||d.op==Op::adds||d.op==Op::subs||d.op==Op::bcond||d.op==Op::logical||d.op==Op::ldp||d.op==Op::stp||d.op==Op::adr||d.op==Op::adrp||d.op==Op::memory||d.op==Op::regArithmetic||d.op==Op::multiply||d.op==Op::divide||d.op==Op::bitfield||d.op==Op::variableShift||d.op==Op::select||d.op==Op::logicalImmediate||d.op==Op::extendedArithmetic||d.op==Op::testBranch) {t.error="Unsupported word at index "+std::to_string(i);return t;}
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

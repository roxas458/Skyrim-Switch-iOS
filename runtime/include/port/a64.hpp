#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace port::a64 {
enum class Op { unsupported, nop, movz, movn, movk, add, sub, b, cbz, cbnz, ret, svc, ldr, str, bl, blr, br, adds, subs, bcond, logical, ldp, stp, adr, adrp, memory };
struct Instruction {
    Op op=Op::unsupported;
    bool wide=false;
    unsigned rd=0,rn=0,shift=0,rm=0,rt2=0,condition=0,kind=0,mode=0,size=0;
    std::uint64_t immediate=0;
    std::int64_t displacement=0;
};
Instruction decode(std::uint32_t word) noexcept;
// Checked guest address arithmetic. Signed offsets use two's-complement bits.
bool offsetAddress(std::uint64_t base,std::uint64_t offset,bool signedOffset,unsigned shift,std::uint64_t& result) noexcept;
std::uint64_t signExtend(std::uint64_t value,unsigned bits) noexcept;
struct Flags {bool n=false,z=false,c=false,v=false;};
struct AluResult {std::uint64_t value=0;Flags flags;};
AluResult arithmetic(std::uint64_t a,std::uint64_t b,bool wide,bool subtract) noexcept;
AluResult logic(std::uint64_t a,std::uint64_t b,bool wide,unsigned kind,unsigned shiftType,unsigned amount) noexcept;
bool conditionHolds(Flags flags,unsigned condition) noexcept;
struct Translation {
    std::string source,error;
    std::vector<std::size_t> blockStarts;
    explicit operator bool() const noexcept { return error.empty(); }
};
Translation translate(const std::vector<std::uint32_t>& words);
}

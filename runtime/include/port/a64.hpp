#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace port::a64 {
enum class Op { unsupported, nop, movz, movn, movk, add, sub, b, cbz, cbnz, ret, svc, ldr, str, bl, blr, br, adds, subs, bcond, logical, ldp, stp, adr, adrp, memory, regArithmetic, multiply, divide, bitfield, variableShift, select, logicalImmediate, extendedArithmetic, testBranch };
struct Instruction {
    Op op=Op::unsupported;
    bool wide=false;
    unsigned rd=0,rn=0,shift=0,rm=0,rt2=0,condition=0,kind=0,mode=0,size=0,ra=0;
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
std::uint64_t shiftValue(std::uint64_t value,std::uint64_t amount,bool wide,unsigned kind) noexcept;
std::uint64_t divideValue(std::uint64_t a,std::uint64_t b,bool wide,bool signedDivision) noexcept;
std::uint64_t bitfieldValue(std::uint64_t dest,std::uint64_t src,bool wide,unsigned kind,unsigned immr,unsigned imms) noexcept;
bool logicalMask(bool wide,unsigned n,unsigned immr,unsigned imms,std::uint64_t& mask) noexcept;
std::uint64_t extendRegister(std::uint64_t value,bool wide,unsigned option,unsigned shift) noexcept;
std::uint64_t conditionalSelect(std::uint64_t yes,std::uint64_t no,bool wide,unsigned kind,Flags flags,unsigned condition) noexcept;
struct Translation {
    std::string source,error;
    std::vector<std::size_t> blockStarts;
    explicit operator bool() const noexcept { return error.empty(); }
};
Translation translate(const std::vector<std::uint32_t>& words);
}

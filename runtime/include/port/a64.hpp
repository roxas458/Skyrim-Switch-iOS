#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace port::a64 {
enum class Op { unsupported, nop, movz, movn, movk, add, sub, b, cbz, cbnz, ret, svc, ldr, str, bl, blr, br };
struct Instruction {
    Op op=Op::unsupported;
    bool wide=false;
    unsigned rd=0,rn=0,shift=0;
    std::uint64_t immediate=0;
    std::int64_t displacement=0;
};
Instruction decode(std::uint32_t word) noexcept;
struct Translation {
    std::string source,error;
    std::vector<std::size_t> blockStarts;
    explicit operator bool() const noexcept { return error.empty(); }
};
Translation translate(const std::vector<std::uint32_t>& words);
}

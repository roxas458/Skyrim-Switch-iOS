#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>
namespace port::horizon {
constexpr std::uint64_t pageSize=4096, heapBase=0x10000000, maxHeap=16*1024*1024;
enum class Result : std::uint32_t { success=0, invalidArgument=1, invalidAddress=2, invalidHandle=3, limit=4, unsupported=5, wouldBlock=6 };
enum class Permission : std::uint8_t { none=0, read=1, readWrite=3 };
struct Region { std::uint64_t base=0,size=0; Permission permission=Permission::none; };
class Memory {
public:
    Result setHeapSize(std::uint64_t size);
    Result protect(std::uint64_t address,std::uint64_t size,Permission permission);
    Result read(std::uint64_t address,std::uint8_t* output,std::size_t count) const;
    Result write(std::uint64_t address,const std::uint8_t* input,std::size_t count);
    Region query(std::uint64_t address) const;
private:
    bool allowed(std::uint64_t address,std::size_t count,bool writing) const;
    std::vector<std::uint8_t> bytes_;
    std::vector<Permission> pages_;
};
class Kernel {
public:
    Memory memory;
    Result createEvent(std::uint32_t& writable,std::uint32_t& readable);
    Result signal(std::uint32_t handle);
    Result clear(std::uint32_t handle);
    Result wait(std::uint32_t handle) const;
    Result close(std::uint32_t handle);
    std::size_t handleCount() const { return handles_.size(); }
private:
    struct Handle { std::uint32_t event; bool writable; };
    std::map<std::uint32_t,Handle> handles_;
    std::map<std::uint32_t,bool> events_;
    std::uint32_t next_=1;
};
// Prototype dispatch uses internal results and explicit register conventions;
// not the binary-compatible Horizon SVC ABI.
struct Registers { std::array<std::uint64_t,8> x{}; };
Result dispatch(Kernel& kernel,std::uint32_t svc,Registers& registers);
bool selfTest();
}

#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>
namespace port::graphics {
using Handle=std::uint32_t;
constexpr std::size_t maxResourceBytes=32u*1024u*1024u;
constexpr std::size_t maxCommands=4096;
enum class Status { success, invalidArgument, invalidHandle, outOfRange, limit, invalidState };
enum class Kind { buffer, texture };
struct Resource {
    Kind kind=Kind::buffer;
    std::uint32_t width=0,height=0;
    std::vector<std::uint8_t> bytes;
};
class Device {
public:
    Status createBuffer(std::size_t bytes,Handle& out);
    Status createTexture(std::uint32_t width,std::uint32_t height,Handle& out);
    Status upload(Handle handle,std::size_t offset,const std::uint8_t* data,std::size_t size);
    Status destroy(Handle handle);
    const Resource* get(Handle handle) const noexcept;
    std::size_t allocatedBytes() const noexcept {return used_;}
private:
    Status create(Kind kind,std::uint32_t width,std::uint32_t height,std::size_t size,Handle& out);
    std::map<Handle,Resource> resources_;
    std::size_t used_=0;
    Handle next_=1;
};
// Backend-neutral commands, not Nintendo binary command packets.
enum class Op { beginPass, drawTriangles, endPass };
struct Command {
    Op op=Op::endPass;
    Handle resource=0;
    std::array<float,4> clear{0,0,0,1};
    std::uint32_t firstVertex=0,vertexCount=0,stride=8;
};
class CommandList {
public:
    Status begin(Handle target,std::array<float,4> color);
    Status draw(Handle vertexBuffer,std::uint32_t first,std::uint32_t count,std::uint32_t stride=8);
    Status end();
    const std::vector<Command>& commands() const noexcept {return commands_;}
private:
    std::vector<Command> commands_;
    bool open_=false;
};
struct Submission {
    Status status=Status::invalidState;
    std::uint64_t serial=0;
    std::size_t passes=0,drawCalls=0;
    std::uint64_t vertices=0;
};
// Validates a batch. Does not execute GPU commands or render pixels.
class Queue {
public:
    Submission submit(const Device& device,const CommandList& list);
private:
    std::uint64_t serial_=0;
};
bool selfTest();
}

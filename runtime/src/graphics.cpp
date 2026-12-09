#include "port/graphics.hpp"
#include <cmath>
#include <cstring>
#include <limits>
#include <new>
namespace port::graphics {
Status Device::create(Kind kind,std::uint32_t width,std::uint32_t height,std::size_t size,Handle& out) {
    out=0;
    if(!size)return Status::invalidArgument;
    if(size>maxResourceBytes-used_ || resources_.size()>=1024 || next_==std::numeric_limits<Handle>::max())return Status::limit;
    try {
        Resource r{kind,width,height,std::vector<std::uint8_t>(size,0)};
        resources_.emplace(next_,std::move(r));
    } catch(const std::bad_alloc&) {return Status::limit;}
    used_+=size;out=next_++;return Status::success;
}
Status Device::createBuffer(std::size_t size,Handle& out) {return create(Kind::buffer,0,0,size,out);}
Status Device::createTexture(std::uint32_t width,std::uint32_t height,Handle& out) {
    out=0;
    if(!width||!height||width>4096||height>4096)return Status::invalidArgument;
    return create(Kind::texture,width,height,std::size_t(width)*height*4,out);
}
Status Device::upload(Handle handle,std::size_t offset,const std::uint8_t* data,std::size_t size) {
    auto it=resources_.find(handle);
    if(it==resources_.end())return Status::invalidHandle;
    auto& bytes=it->second.bytes;
    if(offset>bytes.size()||size>bytes.size()-offset)return Status::outOfRange;
    if(size&&!data)return Status::invalidArgument;
    if(size)std::memmove(bytes.data()+offset,data,size);
    return Status::success;
}
Status Device::destroy(Handle handle) {
    auto it=resources_.find(handle);
    if(it==resources_.end())return Status::invalidHandle;
    used_-=it->second.bytes.size();resources_.erase(it);return Status::success;
}
const Resource* Device::get(Handle h) const noexcept {
    auto it=resources_.find(h);return it==resources_.end()?nullptr:&it->second;
}
Status CommandList::begin(Handle target,std::array<float,4> color) {
    if(open_)return Status::invalidState;
    if(!target)return Status::invalidHandle;
    for(auto c:color)if(!std::isfinite(c)||c<0||c>1)return Status::invalidArgument;
    if(commands_.size()>=maxCommands)return Status::limit;
    try {commands_.push_back({Op::beginPass,target,color,0,0,8});}catch(const std::bad_alloc&){return Status::limit;}
    open_=true;return Status::success;
}
Status CommandList::draw(Handle buffer,std::uint32_t first,std::uint32_t count,std::uint32_t stride) {
    if(!open_)return Status::invalidState;
    if(!buffer)return Status::invalidHandle;
    if(!count||count%3||stride<8||stride%4)return Status::invalidArgument;
    if(commands_.size()>=maxCommands)return Status::limit;
    try {commands_.push_back({Op::drawTriangles,buffer,{},first,count,stride});}catch(const std::bad_alloc&){return Status::limit;}
    return Status::success;
}
Status CommandList::end() {
    if(!open_)return Status::invalidState;
    if(commands_.size()>=maxCommands)return Status::limit;
    try {commands_.push_back({Op::endPass});}catch(const std::bad_alloc&){return Status::limit;}
    open_=false;return Status::success;
}
Submission Queue::submit(const Device& device,const CommandList& list) {
    auto fail=[](Status status){Submission s;s.status=status;return s;};
    if(list.commands().empty())return fail(Status::invalidState);
    Submission s;bool open=false;
    for(const auto& c:list.commands()) {
        switch(c.op) {
        case Op::beginPass:{
            if(open)return fail(Status::invalidState);
            auto r=device.get(c.resource);
            if(!r||r->kind!=Kind::texture)return fail(Status::invalidHandle);
            open=true;++s.passes;break;
        }
        case Op::drawTriangles:{
            if(!open)return fail(Status::invalidState);
            auto r=device.get(c.resource);
            if(!r||r->kind!=Kind::buffer)return fail(Status::invalidHandle);
            if(!c.stride||std::uint64_t(c.firstVertex)+c.vertexCount>r->bytes.size()/c.stride)return fail(Status::outOfRange);
            ++s.drawCalls;s.vertices+=c.vertexCount;break;
        }
        case Op::endPass:
            if(!open)return fail(Status::invalidState);
            open=false;break;
        }
    }
    if(open)return fail(Status::invalidState);
    if(serial_==std::numeric_limits<std::uint64_t>::max())return fail(Status::limit);
    s.status=Status::success;s.serial=++serial_;return s;
}
bool selfTest() {
    Device d;Handle target=0,vertices=0;
    if(d.createTexture(64,64,target)!=Status::success||d.createBuffer(24,vertices)!=Status::success)return false;
    const std::array<float,6> triangle{-0.5f,-0.5f,0.5f,-0.5f,0.0f,0.5f};
    if(d.upload(vertices,0,reinterpret_cast<const std::uint8_t*>(triangle.data()),sizeof(triangle))!=Status::success)return false;
    CommandList list;
    if(list.begin(target,{0.1f,0.2f,0.3f,1})!=Status::success||list.draw(vertices,0,3)!=Status::success||list.end()!=Status::success)return false;
    Queue q;auto s=q.submit(d,list);
    return s.status==Status::success&&s.passes==1&&s.drawCalls==1&&s.vertices==3&&s.serial==1;
}
}

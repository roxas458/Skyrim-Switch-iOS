#include "port/horizon.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
#include <new>
namespace port::horizon {
Result Memory::setHeapSize(std::uint64_t size) {
    if(size%pageSize) return Result::invalidArgument;
    if(size>maxHeap) return Result::limit;
    try {
        auto newBytes=bytes_;
        auto newPages=pages_;
        newBytes.resize(static_cast<std::size_t>(size),0);
        newPages.resize(static_cast<std::size_t>(size/pageSize),Permission::readWrite);
        bytes_.swap(newBytes);pages_.swap(newPages);
    } catch(const std::bad_alloc&) { return Result::limit; }
    return Result::success;
}
bool Memory::allowed(std::uint64_t address,std::size_t count,bool writing) const {
    if(address<heapBase) return false;
    auto offset=address-heapBase;
    if(offset>bytes_.size() || count>bytes_.size()-offset) return false;
    if(!count) return true;
    for(auto i=offset/pageSize;i<=(offset+count-1)/pageSize;++i) {
        auto p=pages_[static_cast<std::size_t>(i)];
        if(p==Permission::none || (writing && p!=Permission::readWrite)) return false;
    }
    return true;
}
Result Memory::protect(std::uint64_t address,std::uint64_t size,Permission permission) {
    if(address%pageSize || !size || size%pageSize ||
       (permission!=Permission::none && permission!=Permission::read && permission!=Permission::readWrite)) return Result::invalidArgument;
    if(address<heapBase || address-heapBase>bytes_.size() || size>bytes_.size()-(address-heapBase)) return Result::invalidAddress;
    auto first=static_cast<std::size_t>((address-heapBase)/pageSize);
    std::fill_n(pages_.begin()+first,static_cast<std::size_t>(size/pageSize),permission);
    return Result::success;
}
Result Memory::read(std::uint64_t address,std::uint8_t* output,std::size_t count) const {
    if(count && !output) return Result::invalidArgument;
    if(!allowed(address,count,false)) return Result::invalidAddress;
    if(count) std::memcpy(output,bytes_.data()+(address-heapBase),count);
    return Result::success;
}
Result Memory::write(std::uint64_t address,const std::uint8_t* input,std::size_t count) {
    if(count && !input) return Result::invalidArgument;
    if(!allowed(address,count,true)) return Result::invalidAddress;
    if(count) std::memcpy(bytes_.data()+(address-heapBase),input,count);
    return Result::success;
}
Region Memory::query(std::uint64_t address) const {
    if(address<heapBase || address-heapBase>=bytes_.size()) return {};
    auto p=static_cast<std::size_t>((address-heapBase)/pageSize);
    auto first=p,last=p+1;
    while(first && pages_[first-1]==pages_[p]) --first;
    while(last<pages_.size() && pages_[last]==pages_[p]) ++last;
    return {heapBase+first*pageSize,(last-first)*pageSize,pages_[p]};
}
Result Kernel::createEvent(std::uint32_t& writable,std::uint32_t& readable) {
    if(handles_.size()>254 || next_>std::numeric_limits<std::uint32_t>::max()-2) return Result::limit;
    auto id=next_, a=next_, b=next_+1;
    try {
        events_.emplace(id,false);
        handles_.emplace(a,Handle{id,true});
        handles_.emplace(b,Handle{id,false});
    } catch(const std::bad_alloc&) {
        handles_.erase(a);handles_.erase(b);events_.erase(id);return Result::limit;
    }
    next_+=2;writable=a;readable=b;return Result::success;
}
Result Kernel::signal(std::uint32_t h) {
    auto it=handles_.find(h);
    if(it==handles_.end()||!it->second.writable)return Result::invalidHandle;
    events_.at(it->second.event)=true;return Result::success;
}
Result Kernel::clear(std::uint32_t h) {
    auto it=handles_.find(h);
    if(it==handles_.end())return Result::invalidHandle;
    events_.at(it->second.event)=false;return Result::success;
}
Result Kernel::wait(std::uint32_t h) const {
    auto it=handles_.find(h);
    if(it==handles_.end()||it->second.writable)return Result::invalidHandle;
    return events_.at(it->second.event)?Result::success:Result::wouldBlock;
}
Result Kernel::close(std::uint32_t h) {
    auto it=handles_.find(h);
    if(it==handles_.end())return Result::invalidHandle;
    auto id=it->second.event;handles_.erase(it);
    for(const auto& item:handles_)if(item.second.event==id)return Result::success;
    events_.erase(id);return Result::success;
}
Result dispatch(Kernel& k,std::uint32_t svc,Registers& r) {
    Result result=Result::unsupported;
    auto handle=[&](){return r.x[0]<=UINT32_MAX?static_cast<std::uint32_t>(r.x[0]):0u;};
    switch(svc) {
    case 0x01: result=k.memory.setHeapSize(r.x[1]);r.x[1]=result==Result::success?heapBase:0;break;
    case 0x02: result=r.x[2]<=3?k.memory.protect(r.x[0],r.x[1],static_cast<Permission>(r.x[2])):Result::invalidArgument;break;
    case 0x11: result=k.signal(handle());break;
    case 0x12: result=k.clear(handle());break;
    case 0x16: result=k.close(handle());break;
    case 0x45: {std::uint32_t a=0,b=0;result=k.createEvent(a,b);r.x[1]=a;r.x[2]=b;break;}
    default:break;
    }
    r.x[0]=static_cast<std::uint32_t>(result);return result;
}
bool selfTest() {
    Kernel k;Registers r;r.x[1]=pageSize*2;
    if(dispatch(k,1,r)!=Result::success||r.x[1]!=heapBase)return false;
    std::uint8_t in=42,out=0;
    if(k.memory.write(heapBase,&in,1)!=Result::success||k.memory.read(heapBase,&out,1)!=Result::success||out!=42)return false;
    if(k.memory.protect(heapBase,pageSize,Permission::read)!=Result::success||k.memory.write(heapBase,&in,1)!=Result::invalidAddress)return false;
    if(dispatch(k,0x45,r)!=Result::success)return false;
    auto a=static_cast<std::uint32_t>(r.x[1]),b=static_cast<std::uint32_t>(r.x[2]);
    if(k.wait(b)!=Result::wouldBlock||k.signal(a)!=Result::success||k.wait(b)!=Result::success)return false;
    return k.close(a)==Result::success&&k.close(b)==Result::success&&k.handleCount()==0;
}
}

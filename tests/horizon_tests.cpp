#include "port/horizon.hpp"
#include <array>
#include <limits>
using namespace port::horizon;
int main() {
    if(!selfTest())return 1;
    Kernel k;auto& m=k.memory;
    if(m.setHeapSize(1)!=Result::invalidArgument||m.setHeapSize(maxHeap+pageSize)!=Result::limit)return 2;
    if(m.setHeapSize(pageSize*3)!=Result::success)return 3;
    auto q=m.query(heapBase+1);if(q.base!=heapBase||q.size!=pageSize*3)return 4;
    std::array<std::uint8_t,2> input{7,9},out{};
    if(m.write(heapBase+pageSize-1,input.data(),2)!=Result::success)return 5;
    if(m.protect(heapBase+pageSize,pageSize,Permission::read)!=Result::success)return 6;
    if(m.write(heapBase+pageSize-1,input.data(),2)!=Result::invalidAddress)return 7;
    if(m.read(heapBase+pageSize-1,out.data(),2)!=Result::success||out!=input)return 8;
    if(m.query(heapBase+pageSize).permission!=Permission::read)return 9;
    if(m.read(UINT64_MAX,out.data(),2)!=Result::invalidAddress||m.read(heapBase-1,out.data(),1)!=Result::invalidAddress)return 10;
    if(m.protect(heapBase,pageSize,Permission::none)!=Result::success||m.read(heapBase,out.data(),1)!=Result::invalidAddress)return 11;
    if(m.setHeapSize(0)!=Result::success||m.query(heapBase).size!=0)return 12;
    if(m.setHeapSize(pageSize)!=Result::success||m.read(heapBase,out.data(),1)!=Result::success||out[0]!=0)return 13;
    std::uint32_t a=0,b=0;if(k.createEvent(a,b)!=Result::success)return 14;
    if(k.signal(b)!=Result::invalidHandle||k.wait(a)!=Result::invalidHandle)return 15;
    if(k.signal(a)!=Result::success||k.wait(b)!=Result::success||k.clear(b)!=Result::success||k.wait(b)!=Result::wouldBlock)return 16;
    if(k.close(a)!=Result::success||k.signal(a)!=Result::invalidHandle||k.close(b)!=Result::success)return 17;
    Registers r;r.x[0]=UINT64_MAX;if(dispatch(k,0x16,r)!=Result::invalidHandle)return 18;
    if(dispatch(k,0xffff,r)!=Result::unsupported)return 19;
    return 0;
}

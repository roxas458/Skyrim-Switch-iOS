#include "port/graphics.hpp"
#include <limits>
using namespace port::graphics;
int main() {
    if(!selfTest())return 1;
    Device d;Handle b=0,t=0,h=0;
    if(d.createBuffer(0,h)!=Status::invalidArgument||h)return 2;
    if(d.createBuffer(maxResourceBytes+1,h)!=Status::limit)return 3;
    if(d.createTexture(0,32,h)!=Status::invalidArgument||d.createTexture(4097,1,h)!=Status::invalidArgument)return 4;
    if(d.createBuffer(24,b)!=Status::success||d.createTexture(8,8,t)!=Status::success)return 5;
    if(d.allocatedBytes()!=280||d.get(t)->bytes.size()!=256)return 6;
    std::uint8_t value=42;
    if(d.upload(b,23,&value,1)!=Status::success||d.get(b)->bytes[23]!=42)return 7;
    if(d.upload(b,24,&value,1)!=Status::outOfRange||d.upload(b,0,nullptr,1)!=Status::invalidArgument)return 8;
    CommandList list;Queue q;
    if(list.draw(b,0,3)!=Status::invalidState||list.end()!=Status::invalidState)return 9;
    if(list.begin(t,{0,0,std::numeric_limits<float>::quiet_NaN(),1})!=Status::invalidArgument)return 10;
    if(list.begin(t,{0,0,0,1})!=Status::success||list.begin(t,{0,0,0,1})!=Status::invalidState)return 11;
    if(list.draw(b,0,2)!=Status::invalidArgument||list.draw(b,0,3,4)!=Status::invalidArgument)return 12;
    if(list.draw(b,0,3)!=Status::success||q.submit(d,list).status!=Status::invalidState)return 13;
    if(list.end()!=Status::success)return 14;
    auto s=q.submit(d,list);if(s.status!=Status::success||s.serial!=1||s.vertices!=3)return 15;
    CommandList bad;if(bad.begin(t,{0,0,0,1})!=Status::success||bad.draw(b,1,3)!=Status::success||bad.end()!=Status::success)return 16;
    if(q.submit(d,bad).status!=Status::outOfRange)return 17;
    if(q.submit(d,list).serial!=2)return 18;
    if(d.destroy(b)!=Status::success||q.submit(d,list).status!=Status::invalidHandle||d.allocatedBytes()!=256)return 19;
    if(d.destroy(t)!=Status::success||d.allocatedBytes()!=0||d.destroy(t)!=Status::invalidHandle)return 20;
    return 0;
}

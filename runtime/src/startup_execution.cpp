#include "port/startup_execution.hpp"
#include "port/startup.hpp"
#include "port/a64.hpp"
#include "port/horizon.hpp"
#include <algorithm>
#include <limits>
#include <sstream>
namespace port::startup_execution {
namespace {
using Bytes=nso::Bytes;
void put(Bytes& b,std::size_t p,std::uint64_t v,unsigned n=4){
    for(unsigned i=0;i<n;++i)b[p+i]=static_cast<std::uint8_t>(v>>(8*i));
}
bool contains(std::uint64_t base,std::uint64_t size,std::uint64_t addr,std::uint64_t count){
    return addr>=base&&addr-base<=size&&count<=size-(addr-base);
}
std::vector<boot::NamedModule> fixture(FixtureMode mode){
    auto f=boot::startupFixture();
    for(auto& m:f){
        // Move init away from the MOD0 metadata and use the relocated array slot.
        put(m.file,0x1f8,0x24,8);put(m.file,0x370,0x24,8);
        const auto value=m.name=="main"?41u:17u;
        put(m.file,0x124,0xd2800000u|(value<<5)); // MOVZ X0,value
        put(m.file,0x128,0xf90003e0); // STR X0,[SP]
        put(m.file,0x12c,0xf94003e1); // LDR X1,[SP]
        put(m.file,0x130,0xd65f03c0); // RET
    }
    auto rtld=f[1];rtld.name="rtld";
    const char name[]="librtld.so";
    std::fill(rtld.file.begin()+0x140,rtld.file.begin()+0x160,0);
    for(unsigned i=0;i<sizeof(name);++i)rtld.file[0x141+i]=name[i];
    put(rtld.file,0x1f0,0,8); // remove constructor metadata for rtld
    put(rtld.file,0x100,0x1400000d); // branch to TEXT+0x34
    put(rtld.file,0x134,0xf94003e0); // LDR X0,[SP]
    put(rtld.file,0x138,0x91000400); // ADD X0,X0,1
    put(rtld.file,0x13c,0xd65f03c0);
    if(mode==FixtureMode::invalidOpcode)put(f[0].file,0x124,0xffffffff);
    if(mode==FixtureMode::invalidMemory)put(f[0].file,0x128,0xf9000020); // X1 zero for first call? explicit zero base below
    if(mode==FixtureMode::invalidMemory)put(f[0].file,0x124,0xd2800001); // MOVZ X1,0
    if(mode==FixtureMode::loop)put(rtld.file,0x134,0x14000000);
    if(mode==FixtureMode::badReturn)put(rtld.file,0x13c,0xd65f0000); // RET X0
    if(mode==FixtureMode::stackMismatch)put(rtld.file,0x138,0xd10043ff); // SUB SP,SP,16
    if(mode==FixtureMode::unresolved)f.erase(f.begin()+1);
    f.push_back(std::move(rtld));return f;
}
struct Region {
    std::string name;
    std::uint64_t base;
    nso::Header header;
    Bytes image;
};
const char* stopName(Stop s){
    switch(s){case Stop::returned:return "returned";case Stop::linkBlocked:return "link_blocked";
    case Stop::invalidPC:return "invalid_pc";case Stop::unsupported:return "unsupported_instruction";
    case Stop::memoryFault:return "memory_fault";case Stop::syscallFault:return "syscall_fault";
    case Stop::budget:return "budget_exhausted";case Stop::badReturn:return "bad_return";
    case Stop::stackMismatch:return "stack_mismatch";}return "unknown";
}
}
Report run(std::uint64_t budget,FixtureMode mode){
    Report r;
    auto modules=fixture(mode);boot::LinkedImages images;
    auto inventory=boot::linkModules(modules,&images);auto plan=startup::plan(inventory);
    if(!plan.ready||!plan.rtldPresent||images.size()!=modules.size())return r;
    r.planReady=true;
    std::vector<Region> regions;
    for(const auto& m:inventory.modules){
        auto src=std::find_if(modules.begin(),modules.end(),[&](const auto& v){return v.name==m.name;});
        auto img=images.find(m.name);
        if(src==modules.end()||img==images.end())return r;
        auto h=nso::inspect(src->file,src->file.size());
        if(!h||img->second.size()!=h.header.imageSize)return r;
        regions.push_back({m.name,m.plannedBase,h.header,std::move(img->second)});
    }
    auto regs=plan.x;auto sp=plan.sp;
    horizon::Kernel kernel;
    constexpr std::uint64_t sentinel=0xfffffffffffffff0ull;
    budget=std::min<std::uint64_t>(budget,100000);
    auto memory=[&](std::uint64_t addr,unsigned size,bool writing,std::uint64_t& value){
        auto access=[&](Bytes& bytes,std::uint64_t offset){
            if(writing)put(bytes,offset,value,size);
            else{value=0;for(unsigned i=0;i<size;++i)value|=std::uint64_t(bytes[offset+i])<<(i*8);}
            return true;
        };
        if(contains(plan.stackBase,plan.stack.size(),addr,size))return access(plan.stack,addr-plan.stackBase);
        if(contains(plan.tlsBase,plan.tls.size(),addr,size))return access(plan.tls,addr-plan.tlsBase);
        for(auto& region:regions)for(unsigned i=0;i<3;++i){
            const auto& seg=region.header.segments[i];auto start=region.base+seg.memoryOffset;
            auto length=std::uint64_t(seg.memorySize)+(i==2?region.header.bssSize:0);
            if(contains(start,length,addr,size)){
                if(writing&&i!=2)return false;
                return access(region.image,addr-region.base);
            }
        }
        std::uint8_t bytes[8]{};
        if(writing){for(unsigned i=0;i<size;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));
            return kernel.memory.write(addr,bytes,size)==horizon::Result::success;}
        if(kernel.memory.read(addr,bytes,size)!=horizon::Result::success)return false;
        value=0;for(unsigned i=0;i<size;++i)value|=std::uint64_t(bytes[i])<<(8*i);return true;
    };
    auto call=[&](const std::string& module,std::uint64_t pc,const char* phase){
        auto region=std::find_if(regions.begin(),regions.end(),[&](auto& v){return v.name==module;});
        if(region==regions.end())return Stop::invalidPC;
        auto t=region->header.segments[0];auto start=region->base+t.memoryOffset;
        auto originalSP=sp;regs[30]=sentinel;
        auto read=[&](unsigned idx,bool stack){return idx==31?(stack?sp:0):regs[idx];};
        auto write=[&](unsigned idx,std::uint64_t value,bool wide,bool stack){
            if(!wide)value=static_cast<std::uint32_t>(value);
            if(idx==31){if(stack)sp=value;}else regs[idx]=value;
        };
        while(r.steps<budget){
            if(pc%4||!contains(start,t.memorySize,pc,4))return Stop::invalidPC;
            auto offset=pc-region->base;std::uint32_t word=0;
            for(unsigned i=0;i<4;++i)word|=std::uint32_t(region->image[offset+i])<<(i*8);
            if(r.trace.size()<256)r.trace.push_back({phase,module,pc,word});
            ++r.steps;
            auto d=a64::decode(word);auto next=pc+4;using a64::Op;
            switch(d.op){
            case Op::nop:break;
            case Op::movz:write(d.rd,d.immediate,d.wide,false);break;
            case Op::movn:write(d.rd,~d.immediate,d.wide,false);break;
            case Op::movk:write(d.rd,(read(d.rd,false)&~(0xffffull<<d.shift))|d.immediate,d.wide,false);break;
            case Op::add:write(d.rd,read(d.rn,true)+d.immediate,d.wide,true);break;
            case Op::sub:write(d.rd,read(d.rn,true)-d.immediate,d.wide,true);break;
            case Op::b:next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);break;
            case Op::cbz:case Op::cbnz:{
                auto v=read(d.rd,false);if(!d.wide)v=static_cast<std::uint32_t>(v);
                if((d.op==Op::cbz&&!v)||(d.op==Op::cbnz&&v))next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);
                break;
            }
            case Op::ldr:case Op::str:{
                auto addr=read(d.rn,true);
                if(d.immediate>UINT64_MAX-addr)return Stop::memoryFault;
                auto v=read(d.rd,false);
                if(!memory(addr+d.immediate,d.wide?8:4,d.op==Op::str,v))return Stop::memoryFault;
                if(d.op==Op::ldr)write(d.rd,v,d.wide,false);
                break;
            }
            case Op::svc:{
                horizon::Registers s;std::copy_n(regs.begin(),8,s.x.begin());
                auto status=horizon::dispatch(kernel,static_cast<std::uint32_t>(d.immediate),s);
                std::copy(s.x.begin(),s.x.end(),regs.begin());
                if(status!=horizon::Result::success)return Stop::syscallFault;
                break;
            }
            case Op::ret:
                if(read(d.rn,false)!=sentinel)return Stop::badReturn;
                return sp==originalSP?Stop::returned:Stop::stackMismatch;
            default:return Stop::unsupported;
            }
            pc=next;
        }
        return Stop::budget;
    };
    for(const auto& ctor:plan.constructors){
        r.stop=call(ctor.module,ctor.address,"constructor");
        if(r.stop!=Stop::returned)return r;
        ++r.constructorsReturned;
    }
    r.stop=call(plan.entryModule,plan.pc,"entry");
    r.entryExecuted=r.stop==Stop::returned;
    r.x0=regs[0];memory(plan.sp,8,false,r.stackValue);
    return r;
}
std::string json(const Report& r){
    std::ostringstream s;s<<std::boolalpha<<"{\n\"passed\":"<<r.passed()<<",\n\"synthetic_plan_ready\":"<<r.planReady
       <<",\n\"synthetic_entry_returned\":"<<r.entryExecuted<<",\n\"stop\":\""<<stopName(r.stop)
       <<"\",\n\"constructors_returned\":"<<r.constructorsReturned<<",\n\"steps\":"<<r.steps
       <<",\n\"x0\":"<<r.x0<<",\n\"stack_value\":"<<r.stackValue<<",\n\"game_booted\":false,\n\"trace\":[";
    bool first=true;for(const auto& t:r.trace){if(!first)s<<',';first=false;s<<"\n{\"phase\":\""<<t.phase<<"\",\"module\":\""<<t.module<<"\",\"pc\":"<<t.pc<<",\"word\":"<<t.word<<"}";}
    s<<"\n]}\n";return s.str();
}
}

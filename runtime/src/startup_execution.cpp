#include "port/startup_execution.hpp"
#include "port/startup.hpp"
#include "port/a64.hpp"
#include "port/horizon.hpp"
#include <algorithm>
#include <limits>
#include <sstream>
#include <fstream>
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
    const bool nested=mode==FixtureMode::guest||mode==FixtureMode::invalidTarget||mode==FixtureMode::recursion||mode==FixtureMode::clobber||mode==FixtureMode::expanded||mode==FixtureMode::flagFailure||mode==FixtureMode::addressing||mode==FixtureMode::badDataAddress||mode==FixtureMode::badLiteral||mode==FixtureMode::integer||mode==FixtureMode::integerFailure||mode==FixtureMode::logicalExtended||mode==FixtureMode::logicalFailure;
    if(nested){
        // The rtld fixture imports the SDK function through a relocated DATA slot.
        // Set DT_NEEDED rather than SONAME; the original linker fixture has
        // a single global symbol and the third RELA entry can bind it.
        const char dep[]="libfixture.so";
        std::fill(rtld.file.begin()+0x140,rtld.file.begin()+0x160,0);
        for(unsigned i=0;i<sizeof(dep);++i)rtld.file[0x141+i]=dep[i];
        put(rtld.file,0x160,1,8);
        put(rtld.file,0x260+48+6,0,2);put(rtld.file,0x260+48+8,0,8);
        put(rtld.file,0x390+8,(2ull<<32)|1025,8);
        // SDK export now points to executable TEXT rather than DATA.
        put(f[1].file,0x260+48+8,0x34,8);
        auto expand=[](Bytes& file){
            file.insert(file.begin()+0x140,0x80,0);
            put(file,0x18,0xc0);put(file,0x60,0xc0);
            put(file,0x20,0x1c0);put(file,0x30,0x1e0);
        };
        expand(rtld.file);expand(f[1].file);
        // rtld is the second sorted module: base 0x40010000.
        const std::uint32_t entry[]={
            0xd10083ff,0xf90003fe,0xf90007f3,0xf94013e0,
            0xd2800009u|(0x22f0u<<5),0xf2a00009u|(0x4001u<<5),
            0xf9400129,0xd63f0120,0xd28000b3,0xf94007f3,
            0xf94003fe,0x910083ff,0xd65f03c0
        };
        for(unsigned i=0;i<sizeof(entry)/sizeof(entry[0]);++i)put(rtld.file,0x134+i*4,entry[i]);
        // SDK function saves LR on its own frame, calls a leaf, then returns.
        const std::uint32_t fn[]={0xd10043ff,0xf90003fe,0x94000005,0xf94003fe,0x910043ff,0xd65f03c0};
        for(unsigned i=0;i<6;++i)put(f[1].file,0x134+i*4,fn[i]);
        // A register-indirect tail branch inside SDK to its leaf body.
        put(f[1].file,0x150,0xd280000au|(0x60u<<5));
        put(f[1].file,0x154,0xf2a0000au|(0x4002u<<5));
        put(f[1].file,0x158,0xd61f0140);
        put(f[1].file,0x160,0x91000400);put(f[1].file,0x164,0xd65f03c0);
        if(mode==FixtureMode::invalidTarget)put(rtld.file,0x14c,0xd2800009); // BLR X9=0
        if(mode==FixtureMode::recursion)put(f[1].file,0x150,0x94000000);
        if(mode==FixtureMode::clobber)put(f[1].file,0x160,0xd28000f3);
        if(mode==FixtureMode::expanded||mode==FixtureMode::flagFailure){
            // Standard frame pair, CMP immediate, TST register, AND, ADDS,
            // conditional branches. Failure path returns zero with restored frame.
            const std::uint32_t leaf[]={
                0xa9bf7bfd,0x910003fd,0xf100a41f,0x54000161,
                0xd280002a,0xea0a001f,0x54000100,0x8a0a000b,
                0xf100057f,0x540000a1,0xb1000400,0x54000062,
                0x14000003,0xd503201f,0xd2800000,0xa8c17bfd,0xd65f03c0
            };
            for(unsigned i=0;i<sizeof(leaf)/sizeof(leaf[0]);++i)put(f[1].file,0x160+i*4,leaf[i]);
            if(mode==FixtureMode::flagFailure)put(f[1].file,0x168,0xf100a81f);
        }
        if(mode==FixtureMode::addressing||mode==FixtureMode::badDataAddress||mode==FixtureMode::badLiteral){
            // Replace the fixed absolute address of the imported SDK slot
            // with a PC-relative ADRP + ADD pair.
            put(rtld.file,0x144,0xd0000009);
            put(rtld.file,0x148,0x910bc129);
            // DATA+0x2d0 is unused by this synthetic module's metadata.
            const std::uint32_t leaf[]={
                0xa9bf7bfd,0xd000000c,0x910b418c,0x52901fed,
                0x7900018d,0x3940018e,0x3980018f,0x79c00190,
                0x79400191,0xd280002a,0x382a698e,0x386a698d,
                0x1000014a,0xb940014b,0x18000108,0x38401187,
                0x38001d8e,0x385ff58d,0x91000400,0xa8c17bfd,0xd65f03c0
            };
            for(unsigned i=0;i<sizeof(leaf)/sizeof(leaf[0]);++i)put(f[1].file,0x160+i*4,leaf[i]);
            put(f[1].file,0x1b8,0x12345678);
            if(mode==FixtureMode::badDataAddress)put(f[1].file,0x164,0x9000000c);
            if(mode==FixtureMode::badLiteral)put(f[1].file,0x198,0x18002008);
        }
        if(mode==FixtureMode::integer||mode==FixtureMode::integerFailure){
            // Assembled original integer fixture; x0 enters as 41.
            const std::uint32_t leaf[]={
                0x8b1f0002,0xd2800063,0x9b037c44,0x9b030c45,
                0x9ac30886,0xcb0300a7,0xd2800048,0x9ac82069,
                0x9ac8252a,0x9280016b,0x9ac8296c,0x9ac30d6d,
                0xd3400c8e,0x93401d6f,0xd2801ff0,0xb37c0c70,
                0x9ac82c71,0xf100a4df,0x9a9f00c0,0x91000400,0xd65f03c0
            };
            for(unsigned i=0;i<sizeof(leaf)/sizeof(leaf[0]);++i)put(f[1].file,0x160+i*4,leaf[i]);
            if(mode==FixtureMode::integerFailure)put(f[1].file,0x1a4,0xf100a8df);
        }
        if(mode==FixtureMode::logicalExtended||mode==FixtureMode::logicalFailure){
            // Original fixture: bit masks, conditional select variants, extensions,
            // and bit-test branches. The zero-result path detects a wrong condition.
            const std::uint32_t leaf[]={0x92400c02u,0xb2781fe3u,0xd2781c64u,0xf240001fu,0x9a8207e5u,0xda8203e6u,0xda8207e7u,0x8b268008u,0x8b260009u,0xcb26012au,0x8b23240bu,0xeb20415fu,0x36000040u,0x37000040u,0xd2800000u,0x91000400u,0xd65f03c0u};
            for(unsigned i=0;i<sizeof(leaf)/sizeof(leaf[0]);++i)put(f[1].file,0x160+i*4,leaf[i]);
            if(mode==FixtureMode::logicalFailure)put(f[1].file,0x190,0x36080040u);
        }
    }
    f.push_back(std::move(rtld));return f;
}
struct Region {
    std::string name;
    std::uint64_t base;
    nso::Header header;
    Bytes image;
};
std::string quoted(const std::string& str){
    std::ostringstream s;s<<'"';const char* hex="0123456789abcdef";
    for(unsigned char c:str){if(c=='"'||c=='\\')s<<'\\'<<char(c);else if(c<32||c>=127)s<<"\\u00"<<hex[c>>4]<<hex[c&15];else s<<char(c);}s<<'"';return s.str();
}
bool moduleName(const std::string& name){
    if(name=="main"||name=="rtld"||name=="sdk")return true;
    if(name.size()==7&&name.compare(0,6,"subsdk")==0&&name[6]>='0'&&name[6]<='9')return true;
    return name.size()>4&&name.substr(name.size()-4)==".nso";
}
const char* stopName(Stop s){
    switch(s){case Stop::returned:return "returned";case Stop::linkBlocked:return "link_blocked";
    case Stop::invalidPC:return "invalid_pc";case Stop::unsupported:return "unsupported_instruction";
    case Stop::memoryFault:return "memory_fault";case Stop::syscallFault:return "syscall_fault";
    case Stop::budget:return "budget_exhausted";case Stop::badReturn:return "bad_return";
    case Stop::stackMismatch:return "stack_mismatch";case Stop::callDepth:return "call_depth_limit";case Stop::registerMismatch:return "callee_saved_register_mismatch";}return "unknown";
}
}
static Report executeModules(const std::vector<boot::NamedModule>& modules,std::uint64_t budget,Report r){
    boot::LinkedImages images;
    auto inventory=boot::linkModules(modules,&images);auto plan=startup::plan(inventory);
    if(!plan.ready||(!r.localProbe&&!plan.rtldPresent)||images.size()!=modules.size()){
        r.blockers=plan.blockers;
        if(!inventory.complete)r.blockers.push_back("module inventory or retained-image budget incomplete");
        if(images.size()!=modules.size())r.blockers.push_back("not all analysis images retained");
        r.detail="Linkage or startup plan blocked";return r;
    }
    r.planReady=true;
    std::vector<Region> regions;
    for(const auto& m:inventory.modules){
        auto src=std::find_if(modules.begin(),modules.end(),[&](const auto& v){return v.name==m.name;});
        auto img=images.find(m.name);
        if(src==modules.end()||img==images.end()){r.detail="Module image unavailable";return r;}
        auto h=nso::inspect(src->file,src->file.size());
        if(!h||img->second.size()!=h.header.imageSize){r.detail="Invalid linked image";return r;}
        regions.push_back({m.name,m.plannedBase,h.header,std::move(img->second)});
    }
    auto regs=plan.x;auto sp=plan.sp;a64::Flags flags;
    if(r.guestFixture)regs[19]=0x1234;
    horizon::Kernel kernel;
    constexpr std::uint64_t sentinel=0xfffffffffffffff0ull;
    budget=std::min<std::uint64_t>(budget,100000);
    auto memoryImpl=[&](std::uint64_t addr,unsigned size,bool writing,std::uint64_t& value){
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
    auto memory=[&](std::uint64_t addr,unsigned size,bool writing,std::uint64_t& value){
        auto ok=memoryImpl(addr,size,writing,value);
        if(!ok){r.memoryFaultObserved=true;r.faultAddress=addr;}return ok;
    };
    auto call=[&](const std::string& module,std::uint64_t pc,const char* phase){
        auto region=std::find_if(regions.begin(),regions.end(),[&](auto& v){return v.name==module;});
        if(region==regions.end())return Stop::invalidPC;
        struct Frame {std::uint64_t ret,sp;std::array<std::uint64_t,11> saved;};
        auto frame=[&](std::uint64_t ret){
            Frame f{};f.ret=ret;f.sp=sp;std::copy_n(regs.begin()+19,11,f.saved.begin());return f;
        };
        std::vector<Frame> frames{frame(sentinel)};
        regs[30]=sentinel;
        std::string previousModule;
        auto read=[&](unsigned idx,bool stack){return idx==31?(stack?sp:0):regs[idx];};
        auto write=[&](unsigned idx,std::uint64_t value,bool wide,bool stack){
            if(!wide)value=static_cast<std::uint32_t>(value);
            if(idx==31){if(stack)sp=value;}else regs[idx]=value;
        };
        while(r.steps<budget){
            r.lastPC=pc;r.lastSP=sp;r.lastWord=0;
            region=std::find_if(regions.begin(),regions.end(),[&](const auto& v){
                auto t=v.header.segments[0];return contains(v.base+t.memoryOffset,t.memorySize,pc,4);
            });
            if(pc%4||region==regions.end())return Stop::invalidPC;
            if(previousModule.empty()&&region->name!=module)return Stop::invalidPC;
            if(!previousModule.empty()&&previousModule!=region->name)++r.moduleTransitions;
            previousModule=region->name;r.lastModule=region->name;
            auto offset=pc-region->base;std::uint32_t word=0;
            for(unsigned i=0;i<4;++i)word|=std::uint32_t(region->image[offset+i])<<(i*8);
            r.lastWord=word;
            if(r.trace.size()<256)r.trace.push_back({phase,region->name,pc,word});
            ++r.steps;
            auto d=a64::decode(word);auto next=pc+4;using a64::Op;
            switch(d.op){
            case Op::nop:break;
            case Op::movz:write(d.rd,d.immediate,d.wide,false);break;
            case Op::movn:write(d.rd,~d.immediate,d.wide,false);break;
            case Op::movk:write(d.rd,(read(d.rd,false)&~(0xffffull<<d.shift))|d.immediate,d.wide,false);break;
            case Op::add:write(d.rd,read(d.rn,true)+d.immediate,d.wide,true);break;
            case Op::sub:write(d.rd,read(d.rn,true)-d.immediate,d.wide,true);break;
            case Op::adds:case Op::subs:{
                auto result=a64::arithmetic(read(d.rn,true),d.immediate,d.wide,d.op==Op::subs);
                flags=result.flags;++r.flagUpdates;write(d.rd,result.value,d.wide,false);break;
            }
            case Op::regArithmetic:{
                auto rhs=a64::shiftValue(read(d.rm,false),d.shift,d.wide,d.mode);
                auto result=a64::arithmetic(read(d.rn,false),rhs,d.wide,(d.kind&2)!=0);
                if(d.kind&1){flags=result.flags;++r.flagUpdates;}
                write(d.rd,result.value,d.wide,false);++r.integerOps;break;
            }
            case Op::multiply:{
                auto product=read(d.rn,false)*read(d.rm,false),acc=read(d.ra,false);
                write(d.rd,d.kind?acc-product:acc+product,d.wide,false);++r.integerOps;break;
            }
            case Op::divide:
                write(d.rd,a64::divideValue(read(d.rn,false),read(d.rm,false),d.wide,d.kind!=0),d.wide,false);
                ++r.integerOps;++r.divideOps;break;
            case Op::bitfield:
                write(d.rd,a64::bitfieldValue(read(d.rd,false),read(d.rn,false),d.wide,d.kind,d.shift,static_cast<unsigned>(d.immediate)),d.wide,false);
                ++r.integerOps;++r.bitfieldOps;break;
            case Op::variableShift:
                write(d.rd,a64::shiftValue(read(d.rn,false),read(d.rm,false),d.wide,d.kind),d.wide,false);
                ++r.integerOps;break;
            case Op::select:
                write(d.rd,a64::conditionalSelect(read(d.rn,false),read(d.rm,false),d.wide,d.kind,flags,d.condition),d.wide,false);
                ++r.integerOps;++r.selectOps;++r.conditionalSelectOps;break;
            case Op::logicalImmediate:{
                auto result=a64::logic(read(d.rn,false),d.immediate,d.wide,d.kind,0,0);
                if(d.kind==3){flags=result.flags;++r.flagUpdates;}
                write(d.rd,result.value,d.wide,d.kind!=3);++r.immediateLogicOps;break;
            }
            case Op::extendedArithmetic:{
                auto result=a64::arithmetic(read(d.rn,true),a64::extendRegister(read(d.rm,false),d.wide,d.mode,d.shift),d.wide,(d.kind&2)!=0);
                if(d.kind&1){flags=result.flags;++r.flagUpdates;}
                write(d.rd,result.value,d.wide,(d.kind&1)==0);++r.extendedOps;break;
            }
            case Op::testBranch:{
                bool set=(read(d.rd,false)&(1ull<<d.immediate))!=0;
                ++r.bitBranches;
                if(set==(d.kind!=0)){++r.takenBitBranches;next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);}
                break;
            }
            case Op::logical:{
                auto result=a64::logic(read(d.rn,false),read(d.rm,false),d.wide,d.kind,d.mode,d.shift);
                if(d.kind==3){flags=result.flags;++r.flagUpdates;}
                write(d.rd,result.value,d.wide,false);break;
            }
            case Op::bcond:
                ++r.conditionalBranches;
                if(a64::conditionHolds(flags,d.condition)){++r.takenConditions;next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);}
                break;
            case Op::ldp:case Op::stp:{
                // This revision supports paired accesses to the synthetic stack
                // only. Validate the entire pair before modifying memory.
                auto base=read(d.rn,true);
                auto offset=[&](std::uint64_t& addr){
                    if(d.displacement<0){auto delta=static_cast<std::uint64_t>(-d.displacement);if(base<delta)return false;addr=base-delta;}
                    else{auto delta=static_cast<std::uint64_t>(d.displacement);if(delta>UINT64_MAX-base)return false;addr=base+delta;}return true;
                };
                std::uint64_t adjusted=0;
                if(!offset(adjusted))return Stop::memoryFault;
                auto addr=d.mode==1?base:adjusted;
                unsigned size=d.wide?8:4;
                if((d.rn==31&&base%16)||addr%size||!contains(plan.stackBase,plan.stack.size(),addr,2*size))return Stop::memoryFault;
                if(d.mode!=2&&d.rn==31&&(adjusted%16||!contains(plan.stackBase,plan.stack.size(),adjusted,0)))return Stop::stackMismatch;
                auto first=read(d.rd,false),second=read(d.rt2,false);
                bool store=d.op==Op::stp;
                if(!memory(addr,size,store,first)||!memory(addr+size,size,store,second))return Stop::memoryFault;
                if(!store){write(d.rd,first,d.wide,false);write(d.rt2,second,d.wide,false);}
                if(d.mode!=2)write(d.rn,adjusted,true,true);
                ++r.pairTransfers;break;
            }
            case Op::b:next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);break;
            case Op::bl:case Op::blr:{
                if(frames.size()>=65)return Stop::callDepth;
                if(sp%16||!contains(plan.stackBase,plan.stack.size(),sp,0))return Stop::stackMismatch;
                auto target=d.op==Op::bl?static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement):read(d.rn,false);
                frames.push_back(frame(next));regs[30]=next;next=target;
                ++r.calls;r.maxDepth=std::max(r.maxDepth,frames.size()-1);break;
            }
            case Op::br:next=read(d.rn,false);break;
            case Op::cbz:case Op::cbnz:{
                auto v=read(d.rd,false);if(!d.wide)v=static_cast<std::uint32_t>(v);
                if((d.op==Op::cbz&&!v)||(d.op==Op::cbnz&&v))next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);
                break;
            }
            case Op::adr:case Op::adrp:{
                auto base=d.op==Op::adrp?pc&~0xfffull:pc;std::uint64_t address=0;
                if(!a64::offsetAddress(base,static_cast<std::uint64_t>(d.displacement),true,0,address))return Stop::memoryFault;
                write(d.rd,address,true,false);++r.addressOps;break;
            }
            case Op::memory:{
                auto base=d.mode==5?pc:read(d.rn,true);
                std::uint64_t address=0,adjusted=0;
                if(d.mode!=5&&d.rn==31&&base%16)return Stop::memoryFault;
                if(d.mode==0){
                    if(!a64::offsetAddress(base,d.immediate,false,0,adjusted))return Stop::memoryFault;
                }else if(d.mode==4){
                    auto index=read(d.rm,false);
                    if(d.condition==2||d.condition==6)index=static_cast<std::uint32_t>(index);
                    if(d.condition==6)index=a64::signExtend(index,32);
                    if(!a64::offsetAddress(base,index,d.condition>=6,d.shift,adjusted))return Stop::memoryFault;
                    ++r.registerOffsets;
                }else if(!a64::offsetAddress(base,static_cast<std::uint64_t>(d.displacement),true,0,adjusted))return Stop::memoryFault;
                address=d.mode==2?base:adjusted;
                const bool writeback=d.mode==2||d.mode==3;
                if(writeback&&d.rn==31&&(adjusted%16||!contains(plan.stackBase,plan.stack.size(),adjusted,0)))return Stop::stackMismatch;
                auto value=read(d.rd,false);bool store=d.kind==0;
                if(!memory(address,d.size,store,value))return Stop::memoryFault;
                if(store)++r.dataStores;
                else{
                    ++r.dataLoads;
                    if(d.kind>=2){value=a64::signExtend(value,d.size*8);++r.signedLoads;}
                    if(d.mode==5)++r.literalLoads;
                    write(d.rd,value,d.wide,false);
                }
                if(writeback){write(d.rn,adjusted,true,true);++r.writebacks;}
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
                r.svcObserved=true;r.lastSvc=static_cast<std::uint32_t>(d.immediate);
                // Local diagnostics stop at the first SVC: the synthetic ABI
                // is not safe to substitute for an unverified Horizon ABI.
                if(r.localProbe)return Stop::syscallFault;
                horizon::Registers s;std::copy_n(regs.begin(),8,s.x.begin());
                auto status=horizon::dispatch(kernel,static_cast<std::uint32_t>(d.immediate),s);
                std::copy(s.x.begin(),s.x.end(),regs.begin());
                if(status!=horizon::Result::success)return Stop::syscallFault;
                break;
            }
            case Op::ret:{
                const auto f=frames.back();
                if(read(d.rn,false)!=f.ret)return Stop::badReturn;
                if(sp!=f.sp)return Stop::stackMismatch;
                if(!std::equal(f.saved.begin(),f.saved.end(),regs.begin()+19))return Stop::registerMismatch;
                if(frames.size()==1)return Stop::returned;
                frames.pop_back();next=f.ret;break;
            }
            default:return Stop::unsupported;
            }
            pc=next;
        }
        return Stop::budget;
    };
    if(r.localProbe){
        // Begin at the declared module TEXT start, not the inferred branch
        // destination. Let RTLD perform its own initialization. Never call
        // constructors separately in this experimental entry-only path.
        auto entry=std::find_if(regions.begin(),regions.end(),[&](const auto& v){return v.name==plan.entryModule;});
        if(entry==regions.end()){r.detail="Entry module missing";return r;}
        r.entryAttempted=true;
        r.stop=call(entry->name,entry->base+entry->header.segments[0].memoryOffset,"local_entry");
        r.entryExecuted=r.stop==Stop::returned;r.x0=regs[0];r.lastSP=sp;
        r.detail="Experimental entry-only interpretation with synthetic stack and registers; no real Horizon ABI";
        return r;
    }
    for(const auto& ctor:plan.constructors){
        r.stop=call(ctor.module,ctor.address,"constructor");
        if(r.stop!=Stop::returned)return r;
        ++r.constructorsReturned;
    }
    r.entryAttempted=true;
    r.stop=call(plan.entryModule,plan.pc,"entry");
    r.entryExecuted=r.stop==Stop::returned;
    r.x0=regs[0];memory(plan.sp,8,false,r.stackValue);
    if(r.logicalFixture&&r.entryExecuted){
        r.logicalVerified=regs[2]==9&&regs[3]==0xff00&&regs[4]==0&&regs[5]==10&&
            regs[6]==UINT64_MAX-9&&regs[7]==UINT64_MAX-8&&regs[8]==31&&regs[9]==287&&
            regs[10]==41&&regs[11]==130601&&flags.z&&flags.c&&!flags.n&&!flags.v;
    }
    if(r.integerFixture&&r.entryExecuted){
        r.integerVerified=regs[2]==41&&regs[3]==3&&regs[4]==123&&regs[5]==126&&regs[6]==41&&regs[7]==123&&
            regs[8]==2&&regs[9]==12&&regs[10]==3&&regs[11]==UINT64_MAX-11&&regs[12]==UINT64_MAX-2&&
            regs[13]==UINT64_MAX-3&&regs[14]==11&&regs[15]==UINT64_MAX-11&&regs[16]==0x3f&&regs[17]==0xc000000000000000ull;
    }
    if(r.dataFixture&&r.entryExecuted){
        std::uint64_t global=0;
        auto sdk=std::find_if(regions.begin(),regions.end(),[](const auto& v){return v.name=="sdk";});
        r.dataVerified=sdk!=regions.end()&&memory(sdk->base+0x22d0,2,false,global)&&global==0xffff&&
            regs[7]==255&&regs[8]==0x12345678&&regs[11]==0x12345678&&
            regs[12]==sdk->base+0x22d0&&regs[13]==255&&regs[14]==255&&
            regs[15]==UINT64_MAX&&regs[16]==0xffff80ff&&regs[17]==0x80ff;
    }
    return r;
}
Report run(std::uint64_t budget,FixtureMode mode){
    Report r;
    r.guestFixture=mode==FixtureMode::guest||mode==FixtureMode::invalidTarget||mode==FixtureMode::recursion||mode==FixtureMode::clobber||mode==FixtureMode::expanded||mode==FixtureMode::flagFailure||mode==FixtureMode::addressing||mode==FixtureMode::badDataAddress||mode==FixtureMode::badLiteral||mode==FixtureMode::integer||mode==FixtureMode::integerFailure||mode==FixtureMode::logicalExtended||mode==FixtureMode::logicalFailure;
    r.dataFixture=mode==FixtureMode::addressing||mode==FixtureMode::badDataAddress||mode==FixtureMode::badLiteral;
    r.integerFixture=mode==FixtureMode::integer||mode==FixtureMode::integerFailure;
    r.logicalFixture=mode==FixtureMode::logicalExtended||mode==FixtureMode::logicalFailure;
    return executeModules(fixture(mode),budget,std::move(r));
}
Report probeLocal(const std::filesystem::path& root,std::uint64_t budget){
    Report r;r.localProbe=true;
    constexpr std::uint64_t fileCap=128ull*1024*1024,totalCap=256ull*1024*1024;
    std::error_code ec;
    auto status=std::filesystem::symlink_status(root,ec);
    if(ec||!std::filesystem::is_directory(status)){r.detail="Invalid module directory";return r;}
    std::vector<boot::NamedModule> modules;
    std::uint64_t total=0;unsigned visited=0;
    for(std::filesystem::directory_iterator it(root,ec),end;!ec&&it!=end;it.increment(ec)){
        if(++visited>1024){r.detail="Directory entry limit";return r;}
        auto name=it->path().filename().u8string();if(!moduleName(name))continue;
        if(modules.size()>=32){r.detail="Module count limit";return r;}
        auto st=it->symlink_status(ec);
        if(ec||!std::filesystem::is_regular_file(st)){r.detail="Module is not a regular file";return r;}
        auto size=it->file_size(ec);
        if(ec||size<nso::headerSize||size>fileCap||size>totalCap-total){r.detail="Module file size outside diagnostic limits";return r;}
        nso::Bytes data(static_cast<std::size_t>(size));
        std::ifstream in(it->path(),std::ios::binary);
        if(!in.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(size))){r.detail="Module read failed";return r;}
        total+=size;modules.push_back({std::move(name),std::move(data)});
    }
    if(ec||modules.empty()){r.detail="Module directory empty or unreadable";return r;}
    return executeModules(modules,budget,std::move(r));
}
std::string json(const Report& r){
    std::ostringstream s;s<<std::boolalpha<<"{\n\"passed\":"<<r.passed()<<",\n\"synthetic_plan_ready\":"<<r.planReady
       <<",\n\"local_probe\":"<<r.localProbe<<",\n\"entry_attempted\":"<<r.entryAttempted
       <<",\n\"entry_returned\":"<<r.entryExecuted<<",\n\"synthetic_entry_returned\":"<<(!r.localProbe&&r.entryExecuted)
       <<",\n\"last_module\":"<<quoted(r.lastModule)<<",\n\"last_pc\":"<<r.lastPC<<",\n\"last_word\":"<<r.lastWord
       <<",\n\"last_sp\":"<<r.lastSP<<",\n\"fault_address_valid\":"<<r.memoryFaultObserved<<",\n\"fault_address\":"<<r.faultAddress
       <<",\n\"svc_observed\":"<<r.svcObserved<<",\n\"last_svc\":"<<r.lastSvc<<",\n\"detail\":"<<quoted(r.detail)<<",\n\"stop\":\""<<stopName(r.stop)
       <<"\",\n\"constructors_returned\":"<<r.constructorsReturned<<",\n\"steps\":"<<r.steps
       <<",\n\"calls\":"<<r.calls<<",\n\"max_call_depth\":"<<r.maxDepth<<",\n\"module_transitions\":"<<r.moduleTransitions
       <<",\n\"conditional_branches\":"<<r.conditionalBranches<<",\n\"taken_conditions\":"<<r.takenConditions
       <<",\n\"pair_transfers\":"<<r.pairTransfers<<",\n\"flag_updates\":"<<r.flagUpdates
       <<",\n\"address_ops\":"<<r.addressOps<<",\n\"data_loads\":"<<r.dataLoads<<",\n\"data_stores\":"<<r.dataStores
       <<",\n\"signed_loads\":"<<r.signedLoads<<",\n\"literal_loads\":"<<r.literalLoads<<",\n\"register_offsets\":"<<r.registerOffsets
       <<",\n\"writebacks\":"<<r.writebacks<<",\n\"data_verified\":"<<r.dataVerified
       <<",\n\"integer_ops\":"<<r.integerOps<<",\n\"bitfield_ops\":"<<r.bitfieldOps<<",\n\"divide_ops\":"<<r.divideOps
       <<",\n\"select_ops\":"<<r.selectOps<<",\n\"integer_verified\":"<<r.integerVerified
       <<",\n\"immediate_logic_ops\":"<<r.immediateLogicOps<<",\n\"extended_ops\":"<<r.extendedOps
       <<",\n\"bit_branches\":"<<r.bitBranches<<",\n\"taken_bit_branches\":"<<r.takenBitBranches
       <<",\n\"conditional_select_ops\":"<<r.conditionalSelectOps<<",\n\"logical_verified\":"<<r.logicalVerified
       <<",\n\"x0\":"<<r.x0<<",\n\"stack_value\":"<<r.stackValue<<",\n\"game_booted\":false,\n\"blockers\":[";
    bool sep=false;for(auto& x:r.blockers){if(sep)s<<',';sep=true;s<<quoted(x);}
    s<<"],\n\"trace\":[";
    bool first=true;for(const auto& t:r.trace){if(!first)s<<',';first=false;s<<"\n{\"phase\":"<<quoted(t.phase)<<",\"module\":"<<quoted(t.module)<<",\"pc\":"<<t.pc<<",\"word\":"<<t.word<<"}";}
    s<<"\n]}\n";return s.str();
}
}

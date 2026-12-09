#include "port/integration.hpp"
#include "port/a64.hpp"
#include "port/horizon.hpp"
#include "port/graphics.hpp"
#include "port/audio.hpp"
#include "port/input.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <sstream>
namespace port::integration {
namespace {
constexpr std::uint64_t maxSteps=100000;
void put(nso::Bytes& b,std::size_t offset,std::uint32_t word) {
    for(unsigned i=0;i<4;++i)b[offset+i]=static_cast<std::uint8_t>(word>>(8*i));
}
std::uint32_t get(const nso::Bytes& b,std::size_t offset) {
    std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=std::uint32_t(b[offset+i])<<(8*i);return v;
}
const char* stopName(Stop s) {
    switch(s){case Stop::returned:return "returned";case Stop::invalidModule:return "invalid_module";
    case Stop::unsupportedInstruction:return "unsupported_instruction";case Stop::invalidPC:return "invalid_pc";
    case Stop::memoryFault:return "memory_fault";case Stop::syscallFault:return "syscall_fault";case Stop::budget:return "budget";}
    return "unknown";
}
}
nso::Bytes fixture() {
    // MOVZ X1,#4096; SVC 1; MOVZ X2,#42; STR X2,[X1]; LDR X3,[X1]; RET
    const std::array<std::uint32_t,6> code{0xd2820001,0xd4000021,0xd2800542,0xf9000022,0xf9400023,0xd65f03c0};
    nso::Bytes b(0x100+code.size()*4,0);
    b[0]='N';b[1]='S';b[2]='O';b[3]='0';
    put(b,0x10,0x100);put(b,0x18,static_cast<std::uint32_t>(code.size()*4));put(b,0x60,static_cast<std::uint32_t>(code.size()*4));
    for(std::size_t i=0;i<code.size();++i)put(b,0x100+4*i,code[i]);
    return b;
}
Execution runSynthetic(const nso::Bytes& file,std::uint64_t budget) {
    Execution e;
    if(file.size()>1024*1024)return e;
    auto header=nso::inspect(file,file.size());
    if(!header||header.header.imageSize>16ull*1024*1024)return e;
    auto image=nso::loadAnalysisImage(file);
    if(!image)return e;
    const auto& text=image.header.segments[0];
    if(text.memoryOffset%4||text.memorySize%4||!text.memorySize)return e;
    std::array<std::uint64_t,31> x{};
    std::uint64_t sp=0,pc=text.memoryOffset;
    horizon::Kernel kernel;
    auto read=[&](unsigned r,bool stack){return r==31?(stack?sp:0):x[r];};
    auto write=[&](unsigned r,std::uint64_t v,bool wide,bool stack){
        if(!wide)v=static_cast<std::uint32_t>(v);
        if(r==31){if(stack)sp=v;}else x[r]=v;
    };
    auto finish=[&](Stop stop){
        e.stop=stop;e.pc=pc;e.x0=x[0];e.x1=x[1];e.x2=x[2];e.x3=x[3];return e;
    };
    auto end=std::uint64_t(text.memoryOffset)+text.memorySize;
    budget=std::min(budget,maxSteps);
    using a64::Op;
    while(e.steps<budget) {
        if(pc%4||pc<text.memoryOffset||pc>=end)return finish(Stop::invalidPC);
        auto d=a64::decode(get(image.bytes,static_cast<std::size_t>(pc)));
        ++e.steps;auto next=pc+4;
        switch(d.op) {
        case Op::nop:break;
        case Op::movz:write(d.rd,d.immediate,d.wide,false);break;
        case Op::movn:write(d.rd,~d.immediate,d.wide,false);break;
        case Op::movk:write(d.rd,(read(d.rd,false)&~(0xffffULL<<d.shift))|d.immediate,d.wide,false);break;
        case Op::add:write(d.rd,read(d.rn,true)+d.immediate,d.wide,true);break;
        case Op::sub:write(d.rd,read(d.rn,true)-d.immediate,d.wide,true);break;
        case Op::b:next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);break;
        case Op::cbz:case Op::cbnz:{
            auto value=read(d.rd,false);if(!d.wide)value=static_cast<std::uint32_t>(value);
            if((d.op==Op::cbz&&value==0)||(d.op==Op::cbnz&&value!=0))
                next=static_cast<std::uint64_t>(static_cast<std::int64_t>(pc)+d.displacement);
            break;
        }
        case Op::svc:{
            horizon::Registers regs;std::copy_n(x.begin(),8,regs.x.begin());
            auto status=horizon::dispatch(kernel,static_cast<std::uint32_t>(d.immediate),regs);
            std::copy(regs.x.begin(),regs.x.end(),x.begin());++e.syscalls;
            if(status!=horizon::Result::success)return finish(Stop::syscallFault);
            break;
        }
        case Op::ldr:case Op::str:{
            const auto base=read(d.rn,true);
            if(d.immediate>std::numeric_limits<std::uint64_t>::max()-base)return finish(Stop::memoryFault);
            const auto address=base+d.immediate;
            std::array<std::uint8_t,8> bytes{};unsigned count=d.wide?8:4;
            if(d.op==Op::str){
                auto value=read(d.rd,false);
                for(unsigned i=0;i<count;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));
                if(kernel.memory.write(address,bytes.data(),count)!=horizon::Result::success)return finish(Stop::memoryFault);
            }else{
                if(kernel.memory.read(address,bytes.data(),count)!=horizon::Result::success)return finish(Stop::memoryFault);
                std::uint64_t value=0;for(unsigned i=0;i<count;++i)value|=std::uint64_t(bytes[i])<<(8*i);
                write(d.rd,value,d.wide,false);
            }
            break;
        }
        case Op::ret:return finish(Stop::returned);
        default:return finish(Stop::unsupportedInstruction);
        }
        pc=next;
    }
    return finish(Stop::budget);
}
Report selfTest() {
    Report r;auto f=fixture();
    r.module=bool(nso::inspect(f,f.size()));
    r.execution=runSynthetic(f,32);
    r.cpuKernel=r.execution.stop==Stop::returned&&r.execution.steps==6&&r.execution.syscalls==1&&
        r.execution.x0==0&&r.execution.x1==horizon::heapBase&&r.execution.x2==42&&r.execution.x3==42;
    r.graphics=graphics::selfTest();r.audio=audio::selfTest();
    input::State state;state.setTouchMove({1,0});state.setTouchAction(input::Action::interact,true);
    auto frame=state.consume();r.input=frame.move.x==1&&frame.held==1&&frame.pressed==1;
    return r;
}
std::string reportJson(const Report& r) {
    std::ostringstream s;s<<std::boolalpha<<"{\n  \"passed\": "<<r.passed()
       <<",\n  \"synthetic_module\": "<<r.module<<",\n  \"cpu_kernel\": "<<r.cpuKernel
       <<",\n  \"graphics_model\": "<<r.graphics<<",\n  \"pcm_model\": "<<r.audio
       <<",\n  \"input_model\": "<<r.input<<",\n  \"stop\": \""<<stopName(r.execution.stop)<<"\""
       <<",\n  \"steps\": "<<r.execution.steps<<",\n  \"syscalls\": "<<r.execution.syscalls
       <<",\n  \"x3\": "<<r.execution.x3<<",\n  \"game_booted\": false\n}\n";return s.str();
}
Probe inspectModule(const nso::Bytes& file) {
    Probe p;
    auto header=nso::inspect(file,file.size());
    p.headerValid=bool(header);if(!header){p.detail="Invalid or unsupported NSO header";return p;}
    p.textBytes=header.header.segments[0].memorySize;
    if(header.header.imageSize>128ull*1024*1024){p.detail="Image exceeds probe budget";return p;}
    auto image=nso::loadAnalysisImage(file);
    if(!image){p.detail="Module image decoding failed";return p;}
    auto& t=image.header.segments[0];
    if(t.memoryOffset%4||t.memorySize%4){p.detail="Unaligned text segment";return p;}
    auto count=std::min<std::uint64_t>(t.memorySize/4,1000000);
    p.scanned=true;p.truncated=count<t.memorySize/4;
    for(std::uint64_t i=0;i<count;++i) {
        auto d=a64::decode(get(image.bytes,static_cast<std::size_t>(t.memoryOffset+i*4)));
        if(d.op==a64::Op::unsupported){if(!p.unsupportedWords)p.firstUnsupportedOffset=i*4;++p.unsupportedWords;}
        else ++p.decodedWords;
    }
    p.detail="Linear TEXT scan only; data may resemble instructions. Decode count is not execution coverage.";
    return p;
}
std::string probeJson(const Probe& p) {
    std::ostringstream s;s<<std::boolalpha<<"{\n  \"header_valid\": "<<p.headerValid<<",\n  \"scanned\": "<<p.scanned
       <<",\n  \"text_bytes\": "<<p.textBytes<<",\n  \"decoded_words\": "<<p.decodedWords
       <<",\n  \"unsupported_words\": "<<p.unsupportedWords<<",\n  \"first_unsupported_offset\": "<<p.firstUnsupportedOffset
       <<",\n  \"truncated\": "<<p.truncated<<",\n  \"detail\": \""<<p.detail<<"\",\n  \"game_booted\": false\n}\n";return s.str();
}
}

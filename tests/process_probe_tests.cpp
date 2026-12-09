#include "port/startup_execution.hpp"
#include "port/boot.hpp"
#include <fstream>
using namespace port;
int main(){
    auto root=std::filesystem::temp_directory_path()/"skyrim-switch-process-probe-fixture";
    std::error_code ec;std::filesystem::remove_all(root,ec);std::filesystem::create_directories(root);
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{root};
    auto empty=startup_execution::probeLocal(root);
    if(!empty.localProbe||empty.entryAttempted||empty.detail.empty())return 1;
    auto f=boot::startupFixture();
    auto save=[&](){for(auto& m:f){std::ofstream o(root/m.name,std::ios::binary);o.write(reinterpret_cast<const char*>(m.file.data()),m.file.size());}};
    save();
    auto r=startup_execution::probeLocal(root);
    if(!r.localProbe||!r.planReady||!r.entryAttempted||!r.entryExecuted||r.constructorsReturned||r.steps!=2||r.passed())return 2;
    if(r.trace[0].pc!=0x40000000||r.lastPC!=0x40000020||r.lastModule!="main")return 3;
    auto shortRun=startup_execution::probeLocal(root,1);if(shortRun.stop!=startup_execution::Stop::budget||shortRun.steps!=1)return 4;
    auto put=[&](std::uint32_t w){for(unsigned i=0;i<4;++i)f[0].file[0x120+i]=static_cast<std::uint8_t>(w>>(i*8));save();};
    put(0xffffffff);r=startup_execution::probeLocal(root);
    if(r.stop!=startup_execution::Stop::unsupported||r.lastWord!=0xffffffff||r.lastPC!=0x40000020)return 5;
    put(0xd4000021);r=startup_execution::probeLocal(root);
    if(r.stop!=startup_execution::Stop::syscallFault||!r.svcObserved||r.lastSvc!=1)return 6;
    put(0xf9400000);r=startup_execution::probeLocal(root);
    if(r.stop!=startup_execution::Stop::memoryFault||!r.memoryFaultObserved||r.faultAddress)return 7;
    std::filesystem::remove(root/"sdk");r=startup_execution::probeLocal(root);
    if(r.entryAttempted||r.blockers.empty())return 8;
    auto j=startup_execution::json(r);if(j.find("\"local_probe\":true")==std::string::npos||j.find("\"game_booted\":false")==std::string::npos)return 9;
    return 0;
}

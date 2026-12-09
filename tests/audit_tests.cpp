#include "port/audit.hpp"
#include "port/integration.hpp"
#include <filesystem>
#include <fstream>
using namespace port::audit;
int main(){
    auto f=port::integration::fixture();auto c=inspect(f);
    if(!c.scanned||c.truncated||c.words!=6||c.recognized!=6||c.unknown)return 1;
    if(c.svcCandidates.size()!=1||c.svcCandidates.at(1)!=1||c.families.at("memory")!=2)return 2;
    auto shortScan=inspect(f,2);if(!shortScan.scanned||!shortScan.truncated||shortScan.words!=2)return 3;
    auto zero=inspect(f,0);if(zero.scanned||!zero.truncated)return 4;
    auto bad=f;bad[0]=0;if(inspect(bad).scanned)return 5;
    bad=f;for(unsigned i=0;i<4;++i)bad[0x100+i]=255;
    c=inspect(bad);if(c.unknown!=1||c.recognized!=5||c.unknownGroups.at(15)!=1)return 6;
    if(!modeledSvc(1)||modeledSvc(0xffff))return 7;
    auto r=fixture();if(!r.synthetic||!r.complete||r.cpu.size()!=3||r.words!=r.recognized+r.unknown)return 8;
    auto j=json(r);if(j.find("\"source\":\"synthetic_fixture\"")==std::string::npos||j.find("\"game_booted\":false")==std::string::npos||j.find("\"prototype_handler_exists\":true")==std::string::npos)return 9;
    auto root=std::filesystem::temp_directory_path()/"skyrim-switch-audit-fixture";
    std::error_code ec;std::filesystem::remove_all(root,ec);std::filesystem::create_directories(root);
    if(scan(root).complete)return 10;
    auto modules=port::boot::startupFixture();
    for(auto& m:modules){std::ofstream o(root/m.name,std::ios::binary);o.write(reinterpret_cast<const char*>(m.file.data()),m.file.size());}
    r=scan(root);
    std::filesystem::remove_all(root,ec);
    if(r.synthetic||!r.complete||!r.boot.mainPresent||r.cpu.size()!=2||r.words!=r.recognized+r.unknown)return 11;
    return 0;
}

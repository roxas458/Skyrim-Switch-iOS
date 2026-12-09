#include "port/boot.hpp"
#include <filesystem>
#include <fstream>
using namespace port::boot;
int main(){
    auto f=fixture();auto m=inspect(f);
    if(!m.headerValid||!m.mod0||!m.dynamicValid||!m.entryBranch||m.entryCandidate!=32||m.mod0Offset!=8||m.dynamicOffset!=0x2000)return 1;
    if(m.relaCount!=1||m.needed.size()!=1||m.needed[0]!="libfixture.so")return 2;
    auto bad=f;bad[0x104]=0xff;if(inspect(bad).mod0)return 3;
    bad=f;bad[0x10c]=1;if(inspect(bad).dynamicValid)return 4;
    bad=f;bad[0x168]=0xff;if(inspect(bad).dynamicValid)return 5;
    bad=f;bad[0x1a8]=25;if(inspect(bad).dynamicValid)return 6;
    bad=f;bad[0]=0;if(inspect(bad).headerValid)return 7;
    Inventory inv;inv.modules.push_back(m);auto report=json(inv);
    if(report.find("\"game_booted\":false")==std::string::npos||report.find("libfixture.so")==std::string::npos)return 8;
    auto root=std::filesystem::temp_directory_path()/"skyrim-switch-boot-fixture";
    std::error_code ec;std::filesystem::remove_all(root,ec);std::filesystem::create_directories(root);
    {std::ofstream o(root/"main",std::ios::binary);o.write(reinterpret_cast<const char*>(f.data()),f.size());}
    {std::ofstream o(root/"ignore.txt");o<<"not a module";}
    auto scanResult=scan(root);std::filesystem::remove_all(root,ec);
    if(!scanResult.rootValid||!scanResult.complete||!scanResult.mainPresent||scanResult.modules.size()!=1||!scanResult.modules[0].dynamicValid||scanResult.modules[0].missingDependencies!=std::vector<std::string>{"libfixture.so"})return 9;
    return 0;
}

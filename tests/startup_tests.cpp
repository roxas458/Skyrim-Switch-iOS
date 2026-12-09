#include "port/startup.hpp"
#include <algorithm>
using namespace port;
int main(){
    auto f=boot::startupFixture();auto inv=boot::linkModules(f);auto p=startup::plan(inv);
    if(!p.ready||!p.blockers.empty()||p.rtldPresent||p.entryModule!="main")return 1;
    if(p.order!=std::vector<std::string>{"sdk","main"}||p.constructors.size()!=4)return 2;
    if(p.constructors[0].module!="sdk"||p.constructors[0].address!=0x40010020||p.constructors[3].address!=0x40000020)return 3;
    if(p.pc!=0x40000020||p.sp%16||p.stack.size()!=65536||p.tls.size()!=4096||p.tlsBase<=p.stackBase+p.stack.size())return 4;
    if(std::any_of(p.stack.begin(),p.stack.end(),[](auto b){return b!=0;})||std::any_of(p.x.begin(),p.x.end(),[](auto x){return x!=0;}))return 5;
    auto bad=boot::linkModules({f[0]});if(startup::plan(bad).ready)return 6;
    auto cycle=inv;cycle.modules[1].needed.push_back("main");if(startup::plan(cycle).ready)return 7;
    auto invalid=inv;invalid.modules[0].unresolved=1;if(startup::plan(invalid).ready)return 8;
    invalid=inv;invalid.modules[0].preinitArrayCount=1;if(startup::plan(invalid).ready)return 9;
    invalid=inv;invalid.modules[0].initMetadataValid=false;if(startup::plan(invalid).ready)return 10;
    auto extra=inv.modules[1];extra.name="rtld";extra.soname.clear();extra.plannedBase=0x40020000;
    extra.initAddresses.clear();inv.modules.push_back(extra);p=startup::plan(inv);
    if(!p.ready||!p.rtldPresent||p.entryModule!="rtld"||p.pc!=0x40020020)return 11;
    auto broken=f[0].file;broken[0x208]=0xff; // DT_INIT_ARRAY address
    if(boot::inspect(broken).initMetadataValid)return 12;
    if(boot::json(inv).find("\"entry_executed\":false")==std::string::npos)return 13;
    return 0;
}

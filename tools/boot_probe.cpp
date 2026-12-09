#include "port/boot.hpp"
#include "port/startup.hpp"
#include <iostream>
int main(int argc,char** argv){
    try{
        if(argc==1){auto r=port::boot::linkModules(port::boot::startupFixture());std::cout<<port::boot::json(r);return r.complete&&r.modules.size()==2&&r.modules[0].externalApplied==1&&port::startup::plan(r).ready?0:1;}
        if(argc!=2){std::cerr<<"Usage: boot_probe [local module directory]\n";return 2;}
        auto r=port::boot::scan(std::filesystem::u8path(argv[1]));std::cout<<port::boot::json(r);return r.rootValid&&r.complete?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}

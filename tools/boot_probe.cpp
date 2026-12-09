#include "port/boot.hpp"
#include <iostream>
int main(int argc,char** argv){
    try{
        if(argc==1){port::boot::Inventory r;r.rootValid=r.complete=r.mainPresent=true;auto m=port::boot::inspect(port::boot::fixture());m.name="synthetic_fixture";r.modules.push_back(m);std::cout<<port::boot::json(r);return m.dynamicValid?0:1;}
        if(argc!=2){std::cerr<<"Usage: boot_probe [local module directory]\n";return 2;}
        auto r=port::boot::scan(std::filesystem::u8path(argv[1]));std::cout<<port::boot::json(r);return r.rootValid&&r.complete?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}

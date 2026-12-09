#include "port/audit.hpp"
#include <iostream>
#include <fstream>
int main(int argc,char** argv){
    try{
        if(argc==1){auto r=port::audit::fixture();std::cout<<port::audit::json(r);return r.complete&&r.words&&r.words==r.recognized+r.unknown?0:1;}
        if(argc!=2&&argc!=3){std::cerr<<"Usage: module_audit <local module directory> [report.json]\n";return 2;}
        auto r=port::audit::scan(std::filesystem::u8path(argv[1]));auto report=port::audit::json(r);
        if(argc==3){std::ofstream out(std::filesystem::u8path(argv[2]),std::ios::binary);if(!(out<<report)){std::cerr<<"Report write failed\n";return 2;}}
        else std::cout<<report;
        return r.complete?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}

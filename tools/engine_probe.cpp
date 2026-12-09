#include "port/integration.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    try{
        if(argc==1){auto r=port::integration::selfTest();std::cout<<port::integration::reportJson(r);return r.passed()?0:1;}
        if(argc!=2){std::cerr<<"Usage: engine_probe [accessible NSO file]\n";return 2;}
        auto path=std::filesystem::u8path(argv[1]);std::error_code ec;
        auto status=std::filesystem::symlink_status(path,ec);
        if(ec||!std::filesystem::is_regular_file(status)){std::cerr<<"Expected regular file\n";return 2;}
        auto size=std::filesystem::file_size(path,ec);
        if(ec||size>128ull*1024*1024){std::cerr<<"File exceeds probe budget\n";return 2;}
        port::nso::Bytes b(static_cast<std::size_t>(size));std::ifstream in(path,std::ios::binary);
        if(!in.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size())))return 2;
        auto r=port::integration::inspectModule(b);std::cout<<port::integration::probeJson(r);return r.scanned?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}

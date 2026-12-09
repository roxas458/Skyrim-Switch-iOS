#include "port/nso.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=2) {std::cerr<<"Usage: nso_inspect <accessible-module-file>\n";return 2;}
    try {
        auto r=port::nso::inspectFile(std::filesystem::u8path(argv[1]));
        std::cout<<port::nso::report(r);
        return r?0:1;
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}

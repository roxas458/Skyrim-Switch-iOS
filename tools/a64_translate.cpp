#include "port/a64.hpp"
#include <fstream>
#include <iostream>
#include <limits>
int main(int argc,char** argv) {
    try {
        std::vector<std::uint32_t> words;
        if(argc==3 && std::string(argv[1])=="--fixture") {
            // MOVZ X0,#3; SUB X0,X0,#1; CBNZ X0,-4; MOVZ W1,#42; RET
            words={0xd2800060,0xd1000400,0xb5ffffe0,0x52800541,0xd65f03c0};
            auto t=port::a64::translate(words);
            if(!t){std::cerr<<t.error<<'\n';return 1;}
            std::ofstream out(argv[2]);out<<t.source;return out?0:2;
        }
        if(argc<2||argc>4097){std::cerr<<"Usage: a64_translate <hex-word>...\n";return 2;}
        for(int i=1;i<argc;++i) {
            std::size_t pos=0;std::string arg=argv[i];
            auto n=std::stoull(arg,&pos,16);
            if(pos!=arg.size()||n>std::numeric_limits<std::uint32_t>::max())return 2;
            words.push_back(static_cast<std::uint32_t>(n));
        }
        auto t=port::a64::translate(words);
        if(!t){std::cerr<<t.error<<'\n';return 1;}
        std::cout<<t.source;return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}

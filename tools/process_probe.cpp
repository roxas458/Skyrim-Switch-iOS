#include "port/startup_execution.hpp"
#include <iostream>
#include <fstream>
int main(int argc,char** argv){
    if(argc!=3){std::cerr<<"Usage: process_probe <module directory> <report.json>\n";return 2;}
    try{
        auto r=port::startup_execution::probeLocal(std::filesystem::u8path(argv[1]));
        std::ofstream out(std::filesystem::u8path(argv[2]),std::ios::binary);
        if(!(out<<port::startup_execution::json(r)))return 2;
        std::cout<<"Diagnostic report written; instructions attempted: "<<r.steps<<"\n";
        return r.entryExecuted?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}

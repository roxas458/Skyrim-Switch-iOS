#include "generated_a64.hpp"
using namespace translated_a64;
int main(){
    State s; s.x[30]=0x1234;s.x[1]=~0ULL;
    if(run(s,2)!=Status::budget_exhausted||s.x[0]!=2||s.pc!=8)return 1;
    if(run(s,20)!=Status::returned||s.x[0]!=0||s.x[1]!=42||s.returnTarget!=0x1234)return 2;
    s.pc=3;if(run(s,1)!=Status::invalid_pc)return 3;
    return 0;
}

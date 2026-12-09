#include "port/startup_execution.hpp"
#include <iostream>
int main(){auto r=port::startup_execution::run();std::cout<<port::startup_execution::json(r);return r.passed()?0:1;}

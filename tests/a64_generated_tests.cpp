#include "port/native_fixture.hpp"
#include <iostream>
int main() {
    auto report=port::runNativeFixture();
    auto json=port::nativeFixtureJson(report);
    std::cout<<json;
    if(!report.passed())return 1;
    if(json.find("\"passed\": true")==std::string::npos || json.find("\"game_execution\": false")==std::string::npos)return 2;
    return 0;
}

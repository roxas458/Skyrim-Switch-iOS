#include "port/runtime.hpp"
#include <iostream>
#include <string>
int main() {
    port::Runtime runtime;
    if (runtime.state() != port::State::stopped) return 1;
    if (!runtime.initialize() || runtime.state() != port::State::ready) return 2;
    if (!runtime.initialize()) return 3;
    if (runtime.gameExecutableSupported()) return 4;
    if (std::string(port::version()) != "0.12.10") return 5;
    if (port::diagnostics(runtime).find("not implemented") == std::string::npos) return 6;
    runtime.shutdown();
    runtime.shutdown();
    if (runtime.state() != port::State::stopped) return 7;
    std::cout << port::diagnostics(runtime) << '\n';
    return 0;
}

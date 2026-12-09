#include "port/runtime.hpp"
namespace port {
bool Runtime::initialize() noexcept {
    state_ = State::ready;
    return true;
}
void Runtime::shutdown() noexcept { state_ = State::stopped; }
const char* version() noexcept { return PORT_VERSION; }
const char* hostArchitecture() noexcept {
#if defined(__aarch64__) || defined(_M_ARM64)
    return "ARM64";
#elif defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#else
    return "other";
#endif
}
std::string diagnostics(const Runtime& runtime) {
    return std::string("Version: ") + version() + "\nHost: " + hostArchitecture()
        + "\nFoundation: " + (runtime.state() == State::ready ? "ready" : "stopped")
        + "\nGame execution: not implemented";
}
}

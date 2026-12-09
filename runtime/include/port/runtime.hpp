#pragma once
#include <string>
namespace port {
enum class State { stopped, ready };
class Runtime final {
public:
    bool initialize() noexcept;
    void shutdown() noexcept;
    State state() const noexcept { return state_; }
    bool gameExecutableSupported() const noexcept { return false; }
private:
    State state_ = State::stopped;
};
const char* version() noexcept;
const char* hostArchitecture() noexcept;
std::string diagnostics(const Runtime& runtime);
}

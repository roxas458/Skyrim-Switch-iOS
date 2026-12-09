#pragma once
#include <cstdint>
namespace port::input {
struct Axis { float x=0,y=0; };
enum class Action : std::uint32_t { interact=1, jump=2, sprint=4, crouch=8, menu=16, inventory=32 };
struct Frame {
    Axis move, cameraDelta, cameraStick;
    std::uint32_t held=0, pressed=0, released=0;
};
class State {
public:
    void setTouchMove(Axis value) noexcept;
    void setControllerMove(Axis value) noexcept;
    void setControllerLook(Axis value) noexcept;
    void addSwipe(Axis delta) noexcept;
    void setTouchAction(Action action,bool held) noexcept;
    void setControllerActions(std::uint32_t mask) noexcept;
    void setSensitivity(float value) noexcept;
    float sensitivity() const noexcept { return sensitivity_; }
    void resetTouch() noexcept;
    void resetController() noexcept;
    void resetAll() noexcept;
    Frame consume() noexcept;
private:
    void updateActions() noexcept;
    Axis touchMove_, controllerMove_, controllerLook_, swipe_;
    float sensitivity_=1;
    std::uint32_t touchActions_=0, controllerActions_=0, held_=0, pressed_=0, released_=0;
};
}

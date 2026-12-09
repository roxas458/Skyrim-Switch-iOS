#include "port/input.hpp"
#include <algorithm>
#include <cmath>
namespace port::input {
namespace {
constexpr std::uint32_t mask=63;
float finite(float v) noexcept {return std::isfinite(v)?v:0;}
Axis stick(Axis a,float deadZone) noexcept {
    a={std::clamp(finite(a.x),-1.f,1.f),std::clamp(finite(a.y),-1.f,1.f)};
    float length=std::sqrt(a.x*a.x+a.y*a.y);
    if(length<=deadZone)return {};
    float scale=(std::min(length,1.f)-deadZone)/(1.f-deadZone)/length;
    return {a.x*scale,a.y*scale};
}
float lengthSquared(Axis a) noexcept {return a.x*a.x+a.y*a.y;}
}
void State::setTouchMove(Axis a) noexcept {touchMove_=stick(a,0.12f);}
void State::setControllerMove(Axis a) noexcept {controllerMove_=stick(a,0.15f);}
void State::setControllerLook(Axis a) noexcept {controllerLook_=stick(a,0.15f);}
void State::setSensitivity(float v) noexcept {if(std::isfinite(v))sensitivity_=std::clamp(v,0.25f,3.f);}
void State::addSwipe(Axis a) noexcept {
    swipe_.x=std::clamp(swipe_.x+std::clamp(finite(a.x),-1000.f,1000.f)*sensitivity_,-3000.f,3000.f);
    swipe_.y=std::clamp(swipe_.y+std::clamp(finite(a.y),-1000.f,1000.f)*sensitivity_,-3000.f,3000.f);
}
void State::updateActions() noexcept {
    auto next=touchActions_|controllerActions_;
    pressed_|=next&~held_;
    released_|=held_&~next;
    held_=next;
}
void State::setTouchAction(Action a,bool down) noexcept {
    auto bit=static_cast<std::uint32_t>(a);
    if(!(bit&mask)||(bit&(bit-1))||(bit&~mask))return;
    if(down)touchActions_|=bit;else touchActions_&=~bit;
    updateActions();
}
void State::setControllerActions(std::uint32_t v) noexcept {controllerActions_=v&mask;updateActions();}
void State::resetTouch() noexcept {touchMove_={};swipe_={};touchActions_=0;updateActions();}
void State::resetController() noexcept {controllerMove_={};controllerLook_={};controllerActions_=0;updateActions();}
void State::resetAll() noexcept {resetTouch();resetController();}
Frame State::consume() noexcept {
    Frame f;
    f.move=lengthSquared(touchMove_)>=lengthSquared(controllerMove_)?touchMove_:controllerMove_;
    f.cameraDelta=swipe_; f.cameraStick=controllerLook_;
    f.held=held_;f.pressed=pressed_;f.released=released_;
    swipe_={};pressed_=released_=0;return f;
}
}

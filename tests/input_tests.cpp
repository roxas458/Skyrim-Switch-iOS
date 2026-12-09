#include "port/input.hpp"
#include <cmath>
#include <limits>
using namespace port::input;
int main(){
    State s;
    auto f=s.consume();if(f.held||f.move.x||f.cameraDelta.y)return 1;
    s.setTouchMove({0.05f,0});if(s.consume().move.x!=0)return 2;
    s.setTouchMove({1,1});f=s.consume();if(std::abs(f.move.x*f.move.x+f.move.y*f.move.y-1)>0.001f)return 3;
    s.setTouchMove({0,0});s.setControllerMove({-1,0});if(s.consume().move.x!=-1)return 4;
    s.setSensitivity(2);s.addSwipe({4,-3});s.addSwipe({1,1});f=s.consume();
    if(f.cameraDelta.x!=10||f.cameraDelta.y!=-4||s.consume().cameraDelta.x)return 5;
    s.setSensitivity(100);if(s.sensitivity()!=3)return 6;
    s.setTouchAction(Action::jump,true);f=s.consume();if(f.held!=2||f.pressed!=2||f.released)return 7;
    s.setControllerActions(2);s.setTouchAction(Action::jump,false);f=s.consume();if(f.held!=2||f.released)return 8;
    s.resetController();f=s.consume();if(f.held||f.released!=2||f.move.x)return 9;
    s.setTouchAction(Action::menu,true);s.setTouchAction(Action::menu,false);
    f=s.consume();if(f.held||f.pressed!=16||f.released!=16)return 10;
    s.setControllerActions(0xffffffff);if(s.consume().held!=63)return 11;
    s.setControllerLook({0,1});if(s.consume().cameraStick.y!=1)return 12;
    s.resetAll();f=s.consume();if(f.held||f.cameraStick.y||f.released!=63)return 13;
    s.setTouchMove({std::numeric_limits<float>::quiet_NaN(),0});if(s.consume().move.x)return 14;
    return 0;
}

#include "TouchController.hpp"
#include <cassert>
#include <cmath>

using namespace touhou::input;

int main() {
    // NativeTouch::Sample already returns signed axis units.
    struct {
        bool fire=false, focus=false;
        unsigned bomb=0, escape=0;
        float joystickX=12288, joystickY=-4096;
    } controls;
    const auto& touchControls=controls;
    for (int mode : {2,3}) {
        TouchController touch;
        auto& gestures=touch;
        touch.enabled=true;
        touch.mode=mode;
        TouchState s;
        s.context=1;
        s.ready=true;
        s.x=192;
        s.y=300;
        s.fast=4;
        touch.sample(s,0,false,false);
#include "native-axis.inc"
        const auto output=touch.sample(s,1,false,false);
        if (mode==2) {
            assert(output.keys[39] && !output.keys[37] && !output.keys[38] && !output.keys[40]);
        } else {
            assert(output.motion);
            assert(std::abs(output.x-s.x-s.fast*controls.joystickX/32767.f)<.001f);
            assert(std::abs(output.y-s.y-s.fast*controls.joystickY/32767.f)<.001f);
        }
    }
}

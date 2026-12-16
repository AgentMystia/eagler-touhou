#pragma once
#include <algorithm>

namespace eagler::touch::detail {
struct ActionOrigin { float left, top; };

// Logical coordinates. Use the stick's final position after safe-area clamping.
inline ActionOrigin DefaultActionOrigin(float width, float height, float sx, float sy,
                                        float sw, float sh, bool joystick,
                                        float stickRight, float stickTop) {
    constexpr float gap=8, actionsWidth=96+gap+64, actionsHeight=60+gap+56+gap+96;
    const bool portrait=height>width;
    const float left=std::max(portrait?8.f:56.f,sx+6);
    const float top=std::clamp(portrait?height-244:height/2-96,
        sy+6,std::max(sy+6,sy+sh-actionsHeight-6));
    const float above=stickTop-gap-actionsHeight;
    if(!joystick || top<=above || left>=stickRight+gap)return {left,top};

    // Keep the action column above the stick in landscape when it fits.
    // On short windows and phones, keep both thumbs in separate columns.
    const float beside=stickRight+gap;
    const float last=sx+sw-6-actionsWidth;
    if(above>=sy+6 && (!portrait || last<beside))return {left,above};
    // Leave room for the practice and utility buttons along the right edge.
    return {std::clamp(last-(portrait?0.f:104.f),std::min(beside,last),last),top};
}
}

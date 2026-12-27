#pragma once
#include "../imgui/imgui.h"
#include <algorithm>
#include <cmath>

namespace MathCanvasStyle {
// Neutral charcoal and warm paper rather than the old navy-blue canvas.
// Dots deliberately have much lower contrast than mathematical markings.
inline constexpr ImU32 dark=IM_COL32(29,30,29,255);
inline constexpr ImU32 paper=IM_COL32(247,246,242,255);
inline constexpr ImU32 plot=IM_COL32(34,35,34,250);
inline constexpr ImU32 card=IM_COL32(39,40,39,255);
inline ImU32 shade(int alpha=255){return (dark&0xffffff)|IM_COL32(0,0,0,alpha);}
inline float gridStep(float zoom){
    float step=28.f*std::clamp(zoom,.05f,16.f);
    while(step<18.f)step*=2.f;
    while(step>50.f)step*=.5f;
    return step;
}
inline void dots(ImDrawList* dl, ImVec2 min, ImVec2 max, ImVec2 origin, float zoom, bool light){
    if(!(max.x>min.x&&max.y>min.y)||!std::isfinite(origin.x)||!std::isfinite(origin.y)||!std::isfinite(zoom))return;
    float step=gridStep(zoom);
    while((max.x-min.x)*(max.y-min.y)/(step*step)>3500.f)step*=2.f;
    auto first=[&](float lo,float phase){
        float mod=std::fmod(lo-phase,step);
        if(mod<0)mod+=step;
        return lo+(mod==0?0:step-mod);
    };
    const ImU32 color=light?IM_COL32(168,167,160,103):IM_COL32(108,110,105,95);
    // Keep density bounded even when zooming far out. Anchor to world origin
    // so panning/zooming the canvas moves its grid rather than its frame.
    for(float y=first(min.y+2,origin.y);y<max.y-2;y+=step)
        for(float x=first(min.x+2,origin.x);x<max.x-2;x+=step)
            dl->AddCircleFilled({x,y},1.f,color,6);
}
}

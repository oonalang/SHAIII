#pragma once

#include "TriggerRuntime.h"
#include "TriggerDotStyle.h"
#include "../ImGui/imgui.h"
#include <cmath>

namespace PhantomTrigger {

inline void DrawStyledDot(ImDrawList* draw, const ImVec2& center) {
    if (!draw) return;
    auto& style = TriggerDotStyle::appearance;
    TriggerDotStyle::Normalize(style);
    const float r=style.radius;
    const ImU32 color=ImGui::GetColorU32(ImVec4(style.color[0],style.color[1],style.color[2],style.opacity));
    const ImU32 edge=ImGui::GetColorU32(ImVec4(0,0,0,style.opacity));
    auto line=[&](float x1,float y1,float x2,float y2) {
        const ImVec2 a(center.x+x1,center.y+y1), b(center.x+x2,center.y+y2);
        if(style.outline>0) draw->AddLine(a,b,edge,1.5f+2.f*style.outline);
        draw->AddLine(a,b,color,1.5f);
    };
    switch(style.shape) {
        case 1:
            line(-2*r,0,2*r,0); line(0,-2*r,0,2*r); break;
        case 2:
            line(-r,-r,r,r); line(-r,r,r,-r); break;
        case 3:
            if(style.outline>0) draw->AddCircle(center,r*1.8f,edge,24,1.5f+2.f*style.outline);
            draw->AddCircle(center,r*1.8f,color,24,1.5f); break;
        case 4:
            line(-3*r,0,-r,0);line(r,0,3*r,0);line(0,-3*r,0,-r);line(0,r,0,3*r);break;
        default:
            if(style.outline>0) draw->AddCircleFilled(center,r+style.outline,edge,24);
            draw->AddCircleFilled(center,r,color,24);break;
    }
}

inline void DrawTriggerDot(ImDrawList* draw, float width, float height) {
    if (!draw || !GetSettings().showDot || !std::isfinite(width) ||
        !std::isfinite(height) || width <= 0.0f || height <= 0.0f)
        return;

    float normalizedX = 0.5f;
    float normalizedY = 0.5f;
    GetViewportCenter(normalizedX, normalizedY);
    if (!std::isfinite(normalizedX) || !std::isfinite(normalizedY) ||
        normalizedX < 0.0f || normalizedX > 1.0f ||
        normalizedY < 0.0f || normalizedY > 1.0f) {
        normalizedX = 0.5f;
        normalizedY = 0.5f;
    }

    DrawStyledDot(draw, ImVec2(normalizedX * width, normalizedY * height));
}

}

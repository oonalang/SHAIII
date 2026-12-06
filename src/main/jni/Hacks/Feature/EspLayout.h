#pragma once
#include "../../ImGui/imgui.h"
#include <algorithm>
#include <cmath>

namespace esp_layout {
struct Box {
    ImVec2 lo,hi;
    float Height() const {return hi.y-lo.y;}
    float Center() const {return (lo.x+hi.x)*.5f;}
    bool Visible(float width,float height) const {return hi.x>=0 && hi.y>=0 && lo.x<=width && lo.y<=height;}
};
inline float Scale(float density) {return std::isfinite(density) && density>0?std::clamp(density/160.f,1.f,2.5f):1.f;}
inline bool Bounds(ImVec2 head,ImVec2 root,float density,Box& box) {
    if(!std::isfinite(head.x) || !std::isfinite(head.y) || !std::isfinite(root.x) || !std::isfinite(root.y)) return false;
    const float height=std::fabs(root.y-head.y);
    if(height<2 || height>20000) return false;
    const float pad=std::clamp(height*.07f,2.f*Scale(density),14.f*Scale(density));
    const float top=std::min(head.y,root.y)-pad,bottom=std::max(head.y,root.y)+Scale(density);
    const float width=(bottom-top)*.48f,center=(head.x+root.x)*.5f;
    box={{std::floor(center-width*.5f),std::floor(top)},
         {std::floor(center+width*.5f),std::floor(bottom)}};
    return true;
}
inline void Draw(ImDrawList* draw,const Box& box,ImU32 color) {
    draw->AddRect(box.lo,box.hi,IM_COL32(0,0,0,200),0,0,3.f);
    draw->AddRect(box.lo,box.hi,color,0,0,1.f);
}
}

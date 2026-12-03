#pragma once
#include "AssetTextures.h"
namespace shai {
inline constexpr char name[]="SHAI";
inline void Mark(ImDrawList* draw,ImVec2 at,float side,ImU32 color) {
    const ImVec2 points[]={{at.x+side*.82f,at.y+side*.18f},{at.x+side*.36f,at.y+side*.18f},
        {at.x+side*.18f,at.y+side*.34f},{at.x+side*.18f,at.y+side*.43f},
        {at.x+side*.72f,at.y+side*.57f},{at.x+side*.82f,at.y+side*.67f},
        {at.x+side*.64f,at.y+side*.82f},{at.x+side*.18f,at.y+side*.82f}};
    draw->AddPolyline(points,8,color,0,std::max(1.2f,side*.105f));
}
inline void Logo(ImDrawList* draw,ImVec2 lo,ImVec2 hi,float radius) {
    if(ui_assets::DrawLogo(draw,lo,hi,radius)) return;
    draw->AddRectFilled(lo,hi,IM_COL32(173,192,255,20),radius);
    const float side=std::min(hi.x-lo.x,hi.y-lo.y)*.74f;
    Mark(draw,ImVec2((lo.x+hi.x-side)*.5f,(lo.y+hi.y-side)*.5f),side,IM_COL32(173,192,255,255));
}
}

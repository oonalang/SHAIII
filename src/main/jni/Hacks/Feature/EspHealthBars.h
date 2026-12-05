#pragma once
#include "EspSnapshot.h"
#include "../../ImGui/imgui.h"

namespace esp_health {
inline constexpr ImU32 armorColor=IM_COL32(96,170,255,235);
inline void Draw(ImDrawList* draw,ImVec2 head,ImVec2 root,const esp_snapshot::Pawn& pawn,bool battleRoyale,float density) {
    if(!draw || !std::isfinite(head.x) || !std::isfinite(head.y) || !std::isfinite(root.x) || !std::isfinite(root.y) ||
        !std::isfinite(pawn.health) || !std::isfinite(pawn.maxHealth) || pawn.maxHealth<=0) return;
    const float height=std::fabs(root.y-head.y);
    if(height<2 || height>20000) return;
    const float scale=std::isfinite(density) && density>0?std::clamp(density/160.f,1.f,2.5f):1.f;
    const float thickness=2*scale,gap=1.5f*scale,top=std::min(head.y,root.y);
    const float x=head.x-height*.325f-gap-thickness;
    const auto bar=[&](float left,float ratio,ImU32 color) {
        const ImVec2 start(left,top),end(left+thickness,top+height);
        draw->AddRectFilled(ImVec2(start.x-1,start.y-1),ImVec2(end.x+1,end.y+1),IM_COL32(0,0,0,210));
        draw->AddRectFilled(start,end,IM_COL32(30,34,40,210));
        if(ratio>0) draw->AddRectFilled(ImVec2(start.x,end.y-height*ratio),end,color);
    };
    const float health=std::clamp(pawn.health/pawn.maxHealth,0.f,1.f);
    const auto healthColor=IM_COL32(static_cast<int>(255*std::min(2*(1-health),1.f)),
        static_cast<int>(255*std::min(2*health,1.f)),0,235);
    bar(x,health,healthColor);
    if(battleRoyale && std::isfinite(pawn.armor) && std::isfinite(pawn.maxArmor) && pawn.maxArmor>0)
        bar(x-thickness-gap,std::clamp(pawn.armor/pawn.maxArmor,0.f,1.f),armorColor);
}
}

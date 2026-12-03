#pragma once
#include "AssetTextures.h"
namespace StudioUI {
static ImVec2 CompactPosition(-1,-1),CompactDisplay;
static void BrandMark(ImDrawList* draw,ImVec2 at,float side,ImU32 color) {
    const float width=side*.22f;
    draw->AddLine(ImVec2(at.x+width,at.y),ImVec2(at.x+side-width,at.y+side),color,S(2));
    draw->AddLine(ImVec2(at.x+side-width,at.y),ImVec2(at.x+width,at.y+side),color,S(2));
}
static void VerticalBrand(ImDrawList* draw,ImVec2 pos,ImVec2 size,float rail) {
    const auto data=ui_assets::Read();
    const ImVec2 icon(pos.x+(rail-S(14))*.5f,pos.y+size.y-S(22));
    if(!ui_assets::DrawBrandLogo(draw,icon,Add(icon,V(14,14)),S(3))) BrandMark(draw,icon,S(14),Accent(235));
    const auto& name=data->settings.brandLabel;
    float fontSize=S(12);
    auto measured=BodyFont->CalcTextSizeA(fontSize,FLT_MAX,0,name.c_str());
    fontSize*=std::min(1.f,S(68)/std::max(1.f,measured.x));
    measured=BodyFont->CalcTextSizeA(fontSize,FLT_MAX,0,name.c_str());
    const ImVec2 origin(pos.x+rail*.5f,pos.y+size.y-S(30));
    const int first=draw->VtxBuffer.Size;
    // Place the unrotated glyphs inside the panel so CPU clipping keeps every letter.
    draw->AddText(BodyFont,fontSize,origin,Accent(220),name.c_str());
    for(int i=first;i<draw->VtxBuffer.Size;++i) {
        auto& point=draw->VtxBuffer[i].pos;const auto delta=ImVec2(point.x-origin.x,point.y-origin.y);
        point=ImVec2(origin.x+delta.y-measured.y*.5f,origin.y-delta.x);
    }
}
static void CompactPanel() {
    const auto display=UsableDisplaySize();
    const ImVec2 size(std::min(S(880),display.x-S(20)),std::min(S(560),display.y-S(20)));
    if(CompactPosition.x<0 || CompactDisplay.x!=display.x || CompactDisplay.y!=display.y) {
        CompactPosition=ImVec2((display.x-size.x)*.5f,(display.y-size.y)*.5f);CompactDisplay=display;
    }
    if(!ContentVisible) {
        ImGui::SetNextWindowPos(ImVec2(display.x*.5f-S(35),display.y-S(30)));
        ImGui::SetNextWindowSize(V(70,24));
        ImGui::Begin("##extreme_restore",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove);
        ImGui::SetCursorPos(ImVec2(0,0));
        if(Tap("##restore",V(70,24))) ContentVisible=true;
        Glass(ImGui::GetWindowDrawList(),ImGui::GetWindowPos(),V(70,24),8);
        Text(ImGui::GetWindowDrawList(),Add(ImGui::GetWindowPos(),V(9,5)),11,Ink(),"EXTREME");
        ImGui::End();return;
    }
    CompactPosition.x=Clamp(CompactPosition.x,0,std::max(0.f,display.x-size.x));
    CompactPosition.y=Clamp(CompactPosition.y,0,std::max(0.f,display.y-size.y));
    ImGui::SetNextWindowPos(CompactPosition);ImGui::SetNextWindowSize(size);
    ImGui::Begin("##extreme_panel",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove);
    ImGui::SetWindowFontScale(Scale);
    const auto pos=ImGui::GetWindowPos();auto* draw=ImGui::GetWindowDrawList();
    const float rail=S(46),header=S(34),pad=S(8);
    clay::Frosted(draw,pos,Add(pos,size),S(10),.46f);
    clay::Frosted(draw,pos,ImVec2(pos.x+rail,pos.y+size.y),S(10),.57f);
    draw->AddLine(ImVec2(pos.x+rail,pos.y),ImVec2(pos.x+rail,pos.y+size.y),IM_COL32(220,230,255,28));
    draw->AddLine(ImVec2(pos.x+rail,pos.y+header),ImVec2(pos.x+size.x,pos.y+header),IM_COL32(220,230,255,24));
    const ImVec2 badge=Add(pos,V(7,4)),badgeSize=V(32,26);
    if(!ui_assets::DrawLogo(draw,badge,Add(badge,badgeSize),S(5))) BrandMark(draw,Add(badge,V(9,6)),S(14),Accent());
    ImGui::SetCursorScreenPos(badge);Tap("##move_panel",badgeSize);
    if(ImGui::IsItemActive() && ImGui::IsMouseDragging(0,S(3))) {
        const auto delta=ImGui::GetIO().MouseDelta;CompactPosition=Add(CompactPosition,delta);
    }
    if(ImGui::IsItemHovered()) ImGui::SetTooltip("Drag to move");
    const int order[]{6,0,1,2,3,5,4};
    const float row=std::min(S(42),(size.y-header-S(95))/7.f);
    for(int i=0;i<7;++i) {
        const int page=order[i];const ImVec2 at(pos.x+S(5),pos.y+header+S(5)+i*row),bounds(S(36),row-S(3));
        ImGui::SetCursorScreenPos(at);ImGui::PushID(page);
        if(Tap("##page",bounds)) {Page=page;PendingSection=nullptr;ResetGestures();}
        const bool hovered=ImGui::IsItemHovered();
        if(Page==page || hovered) draw->AddRectFilled(at,Add(at,bounds),Page==page?Accent():IM_COL32(225,235,255,18),S(7));
        const auto color=Page==page?IM_COL32(20,22,30,255):Muted();
        const ImVec2 icon(at.x+(bounds.x-S(18))*.5f,at.y+(bounds.y-S(18))*.5f);
        if(page==6) DrawHomeIcon(draw,Add(icon,V(9,9)),S(17),color,Page==page?Accent():IM_COL32(30,35,45,255));
        else Icon(draw,icon,S(18),NavIconIdx(page),color);
        if(hovered) ImGui::SetTooltip("%s",Pages[page]);
        ImGui::PopID();
    }
    VerticalBrand(draw,pos,size,rail);
    Text(draw,ImVec2(pos.x+rail+pad,pos.y+S(9)),12,Muted(),Pages[Page]);
    ImGui::SetCursorScreenPos(ImVec2(pos.x+size.x-S(30),pos.y+S(3)));
    if(Tap("##collapse",V(27,27))) ContentVisible=false;
    const auto x=ImVec2(pos.x+size.x-S(17),pos.y+S(16));
    draw->AddLine(Add(x,V(-3,-3)),Add(x,V(3,3)),Muted(),S(1.3f));
    draw->AddLine(Add(x,V(-3,3)),Add(x,V(3,-3)),Muted(),S(1.3f));
    ImGui::SetCursorScreenPos(ImVec2(pos.x+rail+pad,pos.y+header+pad));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,V(8,6));
    ImGui::PushID(Page);
    ImGui::BeginChild("##compact_content",ImVec2(size.x-rail-pad*2,size.y-header-pad*2),false,
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_AlwaysUseWindowPadding);
    DrawPage();
    ImGui::EndChild();ImGui::PopID();ImGui::PopStyleVar();
    ImGui::End();
}
}

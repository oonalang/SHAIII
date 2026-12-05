#pragma once
#include "AssetTextures.h"
namespace StudioUI {
static ImVec2 CompactPosition(-1,-1),CompactDisplay;
static ImGuiContext* CompactContext=nullptr;
static clay::Spring RestoreLift;
static double CompactRevealStart=-1;
static void SwipeToOpen(ImVec2 display) {
    const ImVec2 targetSize(std::min(S(168),display.x-S(16)),S(48));
    ImGui::SetNextWindowPos(ImVec2((display.x-targetSize.x)*.5f,display.y-S(56)));
    ImGui::SetNextWindowSize(targetSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
    ImGui::Begin("##shai_restore",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|
        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoNav|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    ImGui::SetCursorPos(ImVec2(0,0));
    const auto id=ImGui::GetID("##swipe_open");
    const bool owned=GImGui->ActiveId==id;
    const bool released=ImGui::InvisibleButton("##swipe_open",targetSize,
        ImGuiButtonFlags_MouseButtonLeft|ImGuiButtonFlags_PressedOnClickReleaseAnywhere|ImGuiButtonFlags_NoNavFocus);
    const auto& io=ImGui::GetIO();
    const bool held=ImGui::IsItemActive() && io.MouseDown[0];
    const auto delta=io.MousePos-io.MouseClickedPos[0];
    const bool upward=ImGui::IsMousePosValid() && -delta.y>std::fabs(delta.x)*1.25f;
    RestoreLift.Step(held && upward?Clamp(-delta.y,0,S(80))*.45f:0,io.DeltaTime);
    const float progress=held && upward?Clamp(-delta.y/S(48),0,1):0;
    const ImVec2 center(display.x*.5f,display.y-S(32)-RestoreLift.value);
    const float halfWidth=S(24+6*progress);
    auto* draw=ImGui::GetForegroundDrawList();
    draw->AddRectFilled(ImVec2(center.x-halfWidth-S(1),center.y-S(3)),
        ImVec2(center.x+halfWidth+S(1),center.y+S(3)),IM_COL32(0,0,0,145),S(3));
    draw->AddRectFilled(ImVec2(center.x-halfWidth,center.y-S(2)),
        ImVec2(center.x+halfWidth,center.y+S(2)),held?Accent():Ink(),S(2));
    if(released && owned && upward && -delta.y>=S(48)) {
        ContentVisible=true;CompactRevealStart=ImGui::GetTime();RestoreLift={};ResetGestures();
    }
    ImGui::End();
}
static void VerticalBrand(ImDrawList* draw,ImVec2 pos,ImVec2 size,float rail) {
    const auto data=ui_assets::Read();
    const ImVec2 icon(pos.x+(rail-S(14))*.5f,pos.y+size.y-S(22));
    if(!ui_assets::DrawBrandLogo(draw,icon,Add(icon,V(14,14)),S(3))) shai::Mark(draw,icon,S(14),Accent(235));
    const auto& name=data->settings.brandLabel;
    float fontSize=S(12);
    auto measured=BodyFont->CalcTextSizeA(fontSize,FLT_MAX,0,name.c_str());
    fontSize*=std::min(1.f,S(68)/std::max(1.f,measured.x));
    measured=BodyFont->CalcTextSizeA(fontSize,FLT_MAX,0,name.c_str());
    const ImVec2 origin(pos.x+rail*.5f,pos.y+size.y-S(30));
    const int first=draw->VtxBuffer.Size;
    draw->AddText(BodyFont,fontSize,origin,Accent(220),name.c_str());
    for(int i=first;i<draw->VtxBuffer.Size;++i) {
        auto& point=draw->VtxBuffer[i].pos;const auto delta=ImVec2(point.x-origin.x,point.y-origin.y);
        point=ImVec2(origin.x+delta.y-measured.y*.5f,origin.y-delta.x);
    }
}
static void MoveGrip(const char* id, ImVec2 at, ImVec2 bounds) {
    if (bounds.x <= 0 || bounds.y <= 0) return;
    static ImVec2 anchor;
    ImGui::SetCursorScreenPos(at);
    ImGui::InvisibleButton(id,bounds,ImGuiButtonFlags_MouseButtonLeft);
    if (ImGui::IsItemActivated()) anchor=CompactPosition;
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0,S(3))) {
        const auto& io=ImGui::GetIO();
        if(ImGui::IsMousePosValid()) CompactPosition=Add(anchor,io.MousePos-io.MouseClickedPos[0]);
    }
}
static void CompactPanel() {
    const auto display=UsableDisplaySize();
    const ImVec2 size(std::min(S(704),display.x-S(20)),std::min(S(440),display.y-S(20)));
    const bool displayChanged=CompactContext!=ImGui::GetCurrentContext() || CompactDisplay.x!=display.x || CompactDisplay.y!=display.y;
    if(CompactPosition.x<0 || displayChanged) {
        CompactPosition=ImVec2((display.x-size.x)*.5f,(display.y-size.y)*.5f);CompactDisplay=display;
        CompactContext=ImGui::GetCurrentContext();RestoreLift={};CompactRevealStart=-1;
        if(displayChanged && GImGui->ActiveIdWindow && std::strcmp(GImGui->ActiveIdWindow->Name,"##shai_restore")==0)
            ImGui::ClearActiveID();
    }
    if(!ContentVisible) {
        SwipeToOpen(display);return;
    }
    CompactPosition.x=Clamp(CompactPosition.x,0,std::max(0.f,display.x-size.x));
    CompactPosition.y=Clamp(CompactPosition.y,0,std::max(0.f,display.y-size.y));
    auto panelPosition=CompactPosition;
    if(CompactRevealStart>=0) {
        const float remaining=1-Clamp(static_cast<float>((ImGui::GetTime()-CompactRevealStart)/.24),0,1);
        panelPosition.y+=(display.y-CompactPosition.y)*remaining*remaining*remaining;
        if(remaining==0) CompactRevealStart=-1;
    }
    ImGui::SetNextWindowPos(panelPosition);ImGui::SetNextWindowSize(size);
    ImGui::Begin("##shai_panel",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::SetWindowFontScale(Scale);
    const auto pos=ImGui::GetWindowPos();auto* draw=ImGui::GetWindowDrawList();
    const float rail=S(44),header=S(34),pad=S(8);
    clay::Frosted(draw,pos,Add(pos,size),S(13),.54f);
    clay::Frosted(draw,pos,ImVec2(pos.x+rail,pos.y+size.y),S(13),.68f);
    draw->AddLine(ImVec2(pos.x+rail,pos.y),ImVec2(pos.x+rail,pos.y+size.y),IM_COL32(220,230,255,28));
    draw->AddLine(ImVec2(pos.x+rail,pos.y+header),ImVec2(pos.x+size.x,pos.y+header),IM_COL32(220,230,255,24));
    const ImVec2 badge=Add(pos,V(6,4)),badgeSize=V(32,26);
    shai::Logo(draw,badge,Add(badge,badgeSize),S(6));
    MoveGrip("##move_panel",pos,ImVec2(rail,header));
    const int order[]{6,0,1,2,3,5,4};
    const float row=Clamp((size.y-header-S(90))/7.f,S(6),S(39));
    for(int i=0;i<7;++i) {
        const int page=order[i];const ImVec2 at(pos.x+S(5),pos.y+header+S(5)+i*row),bounds(S(34),row-S(3));
        ImGui::SetCursorScreenPos(at);ImGui::PushID(page);
        if(Tap("##page",bounds)) {Page=page;ResetGestures();}
        const bool hovered=ImGui::IsItemHovered();
        if(Page==page || hovered) draw->AddRectFilled(at,Add(at,bounds),Page==page?Accent():IM_COL32(225,235,255,18),S(7));
        const auto color=Page==page?IM_COL32(20,22,30,255):Muted();
        const ImVec2 icon(at.x+(bounds.x-S(18))*.5f,at.y+(bounds.y-S(18))*.5f);
        if(page==6) DrawHomeIcon(draw,Add(icon,V(9,9)),S(17),color,Page==page?Accent():IM_COL32(30,35,45,255));
        else Icon(draw,icon,S(18),NavIconIdx(page),color);
        if(hovered) ImGui::SetTooltip("%s",Pages[page]);
        ImGui::PopID();
    }
    const float gripTop=header+S(5)+7*row;
    MoveGrip("##sidebar_grip",ImVec2(pos.x,pos.y+gripTop),ImVec2(rail,std::max(0.f,size.y-gripTop)));
    VerticalBrand(draw,pos,size,rail);
    Text(draw,ImVec2(pos.x+rail+pad,pos.y+S(8)),14,Ink(),Pages[Page],0,true);
    ImGui::SetCursorScreenPos(ImVec2(pos.x+size.x-S(30),pos.y+S(3)));
    if(Tap("##collapse",V(27,27))) {ContentVisible=false;CompactRevealStart=-1;RestoreLift={};}
    const auto x=ImVec2(pos.x+size.x-S(17),pos.y+S(16));
    draw->AddLine(Add(x,V(-3,-3)),Add(x,V(3,3)),Muted(),S(1.3f));
    draw->AddLine(Add(x,V(-3,3)),Add(x,V(3,-3)),Muted(),S(1.3f));
    ImGui::SetCursorScreenPos(ImVec2(pos.x+rail+pad,pos.y+header+pad));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,V(3,3));
    ImGui::PushID(Page);
    ImGui::BeginChild("##compact_content",ImVec2(size.x-rail-pad*2,size.y-header-pad*2),false,
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysUseWindowPadding);
    DrawPage();
    ImGui::EndChild();ImGui::PopID();ImGui::PopStyleVar();
    ImGui::End();
}
}

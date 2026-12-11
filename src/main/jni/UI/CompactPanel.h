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
static void PanelSurface(ImDrawList* draw,ImVec2 lo,ImVec2 hi,float radius) {
    draw->PushClipRectFullScreen();
    for(int layer=8;layer>0;--layer) {
        const float spread=S(layer);
        const ImVec2 shadowLo(lo.x-spread,lo.y-spread+S(5));
        const ImVec2 shadowHi(hi.x+spread,hi.y+spread+S(5));
        draw->AddRectFilled(shadowLo,shadowHi,IM_COL32(4,5,10,5),radius+spread);
    }
    draw->PopClipRect();
    clay::Frosted(draw,lo,hi,radius,.56f);
    draw->AddRect(Add(lo,V(1,1)),Add(hi,V(-1,-1)),IM_COL32(239,235,255,18),radius-S(1),0,S(1));
}
static void PageGlyph(ImDrawList* draw,ImVec2 center,float side,int page,ImU32 color) {
    if(page==6) DrawHomeIcon(draw,center,side,color,IM_COL32(44,30,60,255));
    else Icon(draw,ImVec2(center.x-side*.5f,center.y-side*.5f),side,NavIconIdx(page),color);
}
static void StatusRail(ImDrawList* draw,ImVec2 lo,ImVec2 size) {
    const auto hi=Add(lo,size);
    PanelSurface(draw,lo,hi,S(22));
    const ImVec2 logo=Add(lo,V(24,20));
    if(!ui_assets::DrawBrandLogo(draw,logo,Add(logo,V(28,28)),S(7)))
        shai::Mark(draw,logo,S(28),shai::wordmarkPurple);
    const ImVec2 metricSize=V(54,62);
    char value[24];
    const ImVec2 fpsAt=Add(lo,V(11,68));
    clay::Soft(draw,fpsAt,Add(fpsAt,metricSize),S(13),ImVec4(.17f,.17f,.21f,1.f),.45f);
    Text(draw,Add(fpsAt,V(10,10)),10,Muted(),"FPS");
    std::snprintf(value,sizeof(value),"%.0f",ImGui::GetIO().Framerate);
    Text(draw,Add(fpsAt,V(10,29)),18,Ink(),value,0,true);
    const ImVec2 timingAt=Add(lo,V(11,143));
    clay::Soft(draw,timingAt,Add(timingAt,metricSize),S(13),ImVec4(.17f,.17f,.21f,1.f),.45f);
    Text(draw,Add(timingAt,V(9,10)),10,Muted(),"FRAME");
    std::snprintf(value,sizeof(value),"%.1f ms",1000.f/std::max(1.f,ImGui::GetIO().Framerate));
    const float valueWidth=TitleFont->CalcTextSizeA(S(13),FLT_MAX,0,value).x;
    const float valueSize=S(13)*std::min(1.f,(metricSize.x-S(12))/std::max(1.f,valueWidth));
    const float fittedWidth=TitleFont->CalcTextSizeA(valueSize,FLT_MAX,0,value).x;
    draw->AddText(TitleFont,valueSize,Add(timingAt,ImVec2((metricSize.x-fittedWidth)*.5f,S(31))),Ink(),value);

}
static void CompactPanel() {
    const auto display=UsableDisplaySize();
    const bool wide=display.x>=S(900);
    const bool expandedHeader=display.x>=S(650);
    const float outerWidth=wide?S(76):S(48);
    const float mainOffset=outerWidth+S(wide?24:12);
    const float statusWidth=wide?S(104):0;
    const ImVec2 size(std::min(S(792),display.x-S(20)),std::min(S(428),display.y-S(20)));
    const bool displayChanged=CompactContext!=ImGui::GetCurrentContext() || CompactDisplay.x!=display.x || CompactDisplay.y!=display.y;
    if(CompactPosition.x<0 || displayChanged) {
        CompactPosition=ImVec2((display.x-size.x)*.5f+(wide?S(10):0),std::max(0.f,(display.y-size.y)*.5f-S(6)));
        CompactDisplay=display;
        CompactContext=ImGui::GetCurrentContext();
        RestoreLift={};CompactRevealStart=-1;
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
    ImGui::Begin("##shai_panel",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|
        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::SetWindowFontScale(Scale);
    const auto pos=ImGui::GetWindowPos();
    auto* draw=ImGui::GetWindowDrawList();
    const float header=S(50);
    const ImVec2 mainMin(pos.x+mainOffset,pos.y),mainMax(pos.x+size.x-statusWidth,pos.y+size.y);
    PanelSurface(draw,mainMin,mainMax,S(22));
    draw->AddLine(Add(mainMin,ImVec2(S(22),header)),ImVec2(mainMax.x-S(22),mainMin.y+header),
        IM_COL32(230,225,244,25),S(1));
    const float railInset=wide?S(24):S(8);
    const ImVec2 railMin(pos.x,pos.y+railInset),railMax(pos.x+outerWidth,pos.y+size.y-railInset);
    PanelSurface(draw,railMin,railMax,S(wide?22:17));
    const int order[]{6,2,0,1,5,4,3};
    const int railCount=7;
    const float railTop=wide?S(20):S(14);
    const float railBottom=wide?S(26):S(24);
    const float railStep=std::min(S(wide?62:47),(railMax.y-railMin.y-railTop-railBottom)/railCount);
    const float railButton=std::min(S(wide?44:32),railStep-S(6));
    for(int i=0;i<railCount;++i) {
        const int page=order[i];
        const ImVec2 at(railMin.x+(outerWidth-railButton)*.5f,railMin.y+railTop+i*railStep);
        ImGui::SetCursorScreenPos(at);ImGui::PushID(page);
        if(Tap("##page",ImVec2(railButton,railButton))) {Page=page;ResetGestures();}
        const bool active=page==Page;
        const auto tint=active?ImVec4(.56f,.39f,.76f,1.f):
            ImVec4(.18f,.18f,.22f,1.f);
        clay::Soft(draw,at,Add(at,ImVec2(railButton,railButton)),S(12),tint,active?.8f:.45f);
        PageGlyph(draw,Add(at,ImVec2(railButton*.5f,railButton*.5f)),S(wide?22:18),page,active?Ink():Muted());
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("%s",Pages[page]);
        ImGui::PopID();
    }
    const float gripY=railMin.y+railTop+railCount*railStep;
    MoveGrip("##sidebar_grip",ImVec2(railMin.x,gripY),ImVec2(outerWidth,std::max(S(8),railMax.y-gripY)));
    MoveGrip("##move_header",mainMin,ImVec2(mainMax.x-mainMin.x-S(76),header));
    const ImVec2 brand=Add(mainMin,V(expandedHeader?21:13,13));
    const float markSide=S(24);
    if(!ui_assets::DrawLogo(draw,brand,Add(brand,ImVec2(markSide,markSide)),S(5)))
        shai::Mark(draw,brand,markSide,Accent());
    const auto brandText=Add(brand,V(34,0));
    const float brandRoom=mainMax.x-S(94)-brandText.x;
    const float brandWidth=TitleFont->CalcTextSizeA(S(21),FLT_MAX,0,shai::name).x;
    const float brandSize=S(21)*std::min(1.f,brandRoom/std::max(1.f,brandWidth));
    shai::Wordmark(draw,brandText,TitleFont,brandSize,Ink(),shai::wordmarkPurple);
    for(int i=0;i<2;++i) {
        const ImVec2 at(mainMax.x-S(84)+i*S(38),mainMin.y+S(11));
        ImGui::SetCursorScreenPos(at);
        if(Tap(i==0?"##minimize":"##collapse",V(29,29))) {
            ContentVisible=false;CompactRevealStart=-1;RestoreLift={};
        }
        clay::Soft(draw,at,Add(at,V(29,29)),S(10),ImVec4(.19f,.19f,.23f,1.f),
            ImGui::IsItemActive()?-.5f:.6f);
        const auto center=Add(at,V(14.5f,14.5f));
        if(i==0) draw->AddLine(Add(center,V(-5,0)),Add(center,V(5,0)),Ink(),S(1.3f));
        else {
            draw->AddLine(Add(center,V(-4,-4)),Add(center,V(4,4)),Ink(),S(1.3f));
            draw->AddLine(Add(center,V(-4,4)),Add(center,V(4,-4)),Ink(),S(1.3f));
        }
    }
    if(wide) StatusRail(draw,ImVec2(mainMax.x+S(28),mainMin.y+S(20)),V(76,228));
    const float pad=S(expandedHeader?22:12);
    ImGui::SetCursorScreenPos(ImVec2(mainMin.x+pad,mainMin.y+header+S(12)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
    ImGui::PushID(Page);
    ImGui::BeginChild("##compact_content",ImVec2(mainMax.x-mainMin.x-pad*2,size.y-header-S(24)),false,
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysUseWindowPadding);
    DrawPage();
    ImGui::EndChild();ImGui::PopID();ImGui::PopStyleVar();
    ImGui::End();
}
}

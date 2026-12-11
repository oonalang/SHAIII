#pragma once
#include "StudioComponents.h"
#include "Branding.h"
namespace StudioUI {
struct AccessActions {bool paste=false,submit=false,rememberChanged=false;};
inline ImVec2 AccessPosition,AccessSize;
inline AccessActions DrawAccessPanel(char* key,std::size_t capacity,bool& remember,bool pending,const std::string& error) {
    AccessActions actions;
    const auto display=UsableDisplaySize();
    const ImVec2 size(std::min(S(520),display.x-S(24)),std::min(S(338),display.y-S(24)));
    const ImVec2 pos((display.x-size.x)*.5f,(display.y-size.y)*.5f);
    AccessPosition=pos;AccessSize=size;
    ImGui::SetNextWindowPos(pos);ImGui::SetNextWindowSize(size);
    if(ImGui::Begin("##shai_access",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::SetWindowFontScale(Scale);
        auto* draw=ImGui::GetWindowDrawList();
        clay::Frosted(draw,pos,Add(pos,size),S(12),.65f);
        shai::Logo(draw,Add(pos,V(22,22)),Add(pos,V(62,62)),S(9));
        const float titleWidth=TitleFont->CalcTextSizeA(S(26),FLT_MAX,0,shai::name).x;
        const float titleSize=S(26)*std::min(1.f,std::max(1.f,size.x-S(98))/titleWidth);
        shai::Wordmark(draw,Add(pos,V(76,20)),TitleFont,titleSize,Ink(),shai::wordmarkPurple);
        Text(draw,Add(pos,V(76,51)),12,Muted(),"Sign in with your panel key.");
        draw->AddLine(Add(pos,V(22,86)),ImVec2(pos.x+size.x-S(22),pos.y+S(86)),IM_COL32(220,230,255,28));
        Text(draw,Add(pos,V(22,104)),12,Muted(),"LICENSE KEY");
        const float width=size.x-S(44);
        ImGui::BeginDisabled(pending);
        ImGui::SetCursorScreenPos(Add(pos,V(22,125)));ImGui::SetNextItemWidth(width);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,V(10,8));
        const bool enter=ImGui::InputTextWithHint("##shai_key","Enter your access key",key,capacity,ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopStyleVar();
        ImGui::SetCursorScreenPos(Add(pos,V(22,174)));
        actions.rememberChanged=ImGui::Checkbox("Remember key",&remember);
        const float half=(width-S(10))*.5f;
        ImGui::SetCursorScreenPos(Add(pos,V(22,210)));
        actions.paste=Button("Paste key",ImVec2(half,S(36)));
        ImGui::SameLine(0,S(10));
        actions.submit=Button(pending?"Signing in...":"Sign in",ImVec2(half,S(36)),true) || enter;
        ImGui::EndDisabled();
        if(pending) Text(draw,Add(pos,V(22,264)),12,Muted(),"Verifying your NIC X SHAI session...");
        else if(!error.empty() && error!="OK") {
            draw->PushClipRect(Add(pos,V(20,257)),ImVec2(pos.x+size.x-S(20),pos.y+size.y-S(15)),true);
            Text(draw,Add(pos,V(22,264)),12,IM_COL32(255,170,170,255),error.c_str(),width);
            draw->PopClipRect();
        } else Text(draw,Add(pos,V(22,264)),12,Muted(),"Your panel controls key access and expiry.",width);
        const auto footer=Add(pos,V(22,316));
        const float brandWidth=shai::Wordmark(draw,footer,BodyFont,S(10),Ink(),shai::wordmarkPurple);
        Text(draw,Add(footer,ImVec2(brandWidth+S(6),0)),10,Muted(),"1.1");
    }
    ImGui::End();return actions;
}
}

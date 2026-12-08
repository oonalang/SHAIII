#pragma once
#include "StudioComponents.h"
#include "../System/Hooks/SpinToFlex.h"
#include <cstring>

namespace StudioUI {
static bool LocalPreviewOpen=false;
static void PreviewBalanceControls(spin_flex::PreviewSession& session) {
    static char field[64]{},digits[64]{};
    static bool dirty=false,invalid=false;
    const auto apply=[&](const char* text) {
        invalid=session.ApplyBalance(text)!=spin_flex::Status::Ready;
        if(!invalid) dirty=false;
        return !invalid;
    };
    if(!dirty && ImGui::GetActiveID()!=ImGui::GetID("##preview_cp")) {
        const auto current=spin_flex::Decimal(session.Balance());
        std::snprintf(field,sizeof(field),"%s",current.data());
    }
    const float height=std::max(48.f,S(38));
    ImGui::SetNextItemWidth(-1);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(ImGui::GetStyle().FramePadding.x,
        std::max(ImGui::GetStyle().FramePadding.y,(height-ImGui::GetFontSize())*.5f)));
    if(ImGui::InputText("##preview_cp",field,sizeof(field))) {dirty=true;invalid=false;}
    if(ImGui::IsItemClicked() && ImGui::GetIO().MouseSource==ImGuiMouseSource_TouchScreen) {
        std::memcpy(digits,field,sizeof(digits));invalid=false;
        ImGui::ClearActiveID();ImGui::OpenPopup("##preview_amount");
    }
    ImGui::PopStyleVar();
    if(Button("Apply preview CP",ImVec2(-1,height))) apply(field);
    if(invalid) ImGui::TextWrapped("%s",spin_flex::Message(spin_flex::Status::InvalidAmount));
    const auto display=UsableDisplaySize();
    const float width=std::min(S(340),std::max(1.f,display.x-24.f));
    ImGui::SetNextWindowPos(ImVec2(display.x*.5f,display.y*.5f),ImGuiCond_Always,ImVec2(.5f,.5f));
    ImGui::SetNextWindowSize(ImVec2(width,0),ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints(ImVec2(width,0),ImVec2(width,std::max(48.f,display.y-16.f)));
    if(ImGui::BeginPopupModal("##preview_amount",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize|
        ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextUnformatted("LOCAL PREVIEW - Cod Points");
        ImGui::SetNextItemWidth(-1);ImGui::InputText("##preview_digits",digits,sizeof(digits));
        const float gap=ImGui::GetStyle().ItemSpacing.x;
        const float keyWidth=(ImGui::GetContentRegionAvail().x-gap*2)/3;
        constexpr const char* keys[]{"1","2","3","4","5","6","7","8","9","Clear","0","Delete"};
        for(int i=0;i<12;++i) {
            if(Button(keys[i],ImVec2(keyWidth,height))) {
                const auto length=std::strlen(digits);
                if(i==9) digits[0]='\0';
                else if(i==11) {if(length) digits[length-1]='\0';}
                else if(length<sizeof(digits)-1) {digits[length]=keys[i][0];digits[length+1]='\0';}
                invalid=false;
            }
            if(i%3!=2) ImGui::SameLine();
        }
        if(invalid) ImGui::TextWrapped("%s",spin_flex::Message(spin_flex::Status::InvalidAmount));
        const float half=(ImGui::GetContentRegionAvail().x-gap)*.5f;
        if(Button("Cancel",ImVec2(half,height))) {invalid=false;ImGui::CloseCurrentPopup();}
        ImGui::SameLine();
        if(Button("Apply",ImVec2(half,height),true) && apply(digits)) {
            std::memcpy(field,digits,sizeof(field));ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
static void PreviewReveal(spin_flex::PreviewSession& session) {
    const auto& reveal=session.Reveal();const auto* draw=session.Selected();
    if(!draw) return;
    if(reveal.active) {
        ImGui::TextUnformatted("LOCAL PREVIEW - revealing");
        const auto at=ImGui::GetCursorScreenPos();const float width=ImGui::GetContentRegionAvail().x;
        const ImVec2 center(at.x+width*.5f,at.y+S(24));
        auto* list=ImGui::GetWindowDrawList();
        for(int i=0;i<8;++i) {
            const float angle=i*.785398163f+reveal.elapsed*5;
            list->AddCircleFilled(ImVec2(center.x+std::cos(angle)*S(18),center.y+std::sin(angle)*S(18)),
                S(2.5f),Accent(60+i*24),12);
        }
        ImGui::Dummy(ImVec2(width,S(48)));
        ImGui::ProgressBar(reveal.elapsed/spin_flex::revealDuration,ImVec2(-1,S(12)),"");
        ImGui::BeginDisabled(!session.Enabled());
        if(Button("Skip reveal",ImVec2(-1,std::max(48.f,S(38))))) session.SkipReveal();
        ImGui::EndDisabled();
    } else if(draw->lastReward) {
        for(std::size_t i=0;i<draw->rewardCount;++i) if(draw->rewards[i].id==draw->lastReward) {
            ImGui::TextUnformatted("LOCAL PREVIEW - revealed");
            ImGui::TextWrapped("%s x%u",draw->rewards[i].name.data(),draw->rewards[i].quantity);
        }
    }
}
static void PreviewRewardGrid(const spin_flex::PreviewSession& session) {
    const auto* draw=session.Selected();if(!draw || !draw->valid) return;
    ImGui::TextUnformatted("LOCAL PREVIEW - rewards");
    const int columns=ImGui::GetContentRegionAvail().x>=S(280)?2:1;
    if(ImGui::BeginTable("##preview_rewards",columns,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings)) {
        for(std::size_t i=0;i<draw->rewardCount;++i) {
            ImGui::TableNextColumn();ImGui::PushID(static_cast<int>(i));
            const auto at=ImGui::GetCursorScreenPos();const float width=std::max(1.f,ImGui::GetContentRegionAvail().x);
            auto* list=ImGui::GetWindowDrawList();const bool owned=draw->Claimed(i);
            const bool highlight=session.Reveal().active && static_cast<std::size_t>(session.Reveal().elapsed*12)%draw->rewardCount==i;
            list->AddRectFilled(at,Add(at,ImVec2(width,S(78))),owned?IM_COL32(80,97,150,75):IM_COL32(29,33,42,180),S(7));
            if(highlight) list->AddRect(at,Add(at,ImVec2(width,S(78))),Accent(),S(7),0,S(2));
            ImGui::SetCursorScreenPos(Add(at,V(7,6)));ImGui::PushTextWrapPos(at.x+width-S(7));
            ImGui::TextWrapped("%s x%u",draw->rewards[i].name.data(),draw->rewards[i].quantity);
            ImGui::TextWrapped("%s",owned?"Obtained (simulated)":"Available");
            ImGui::PopTextWrapPos();ImGui::SetCursorScreenPos(at);ImGui::Dummy(ImVec2(width,S(82)));ImGui::PopID();
        }
        ImGui::EndTable();
    }
}
static void SpinToFlexControls() {
    auto& session=spin_flex::Current();
    bool enabled=session.Enabled();Toggle("Spin To Flex",&enabled);session.SetEnabled(enabled);
    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark),"LOCAL PREVIEW");
    const float height=std::max(48.f,S(38));
    if(Button(LocalPreviewOpen?"Close local preview":"Open local preview",ImVec2(-1,height))) LocalPreviewOpen=!LocalPreviewOpen;
    if(!LocalPreviewOpen) {ImGui::TextWrapped("%s",spin_flex::Message(session.CurrentStatus()));return;}
    session.Advance(ImGui::GetIO().DeltaTime);
    ImGui::TextWrapped("Demo catalogs. Fictional prices; uniform local selection.");
    const auto balance=spin_flex::Decimal(session.Balance());ImGui::TextWrapped("Simulated CP: %s",balance.data());
    PreviewBalanceControls(session);
    std::array<const char*,spin_flex::maxDraws> titles{};
    for(std::size_t i=0;i<session.DrawCount();++i) titles[i]=session.Draw(i)->title.data();
    auto selected=static_cast<int>(session.SelectedIndex());
    ImGui::BeginDisabled(session.Reveal().active);
    Choice("Local draw",selected,titles.data(),static_cast<int>(session.DrawCount()));
    ImGui::EndDisabled();
    if(selected>=0 && static_cast<std::size_t>(selected)<session.DrawCount() &&
        static_cast<std::size_t>(selected)!=session.SelectedIndex()) session.SelectDraw(session.Draw(selected)->id);
    const auto quote=session.CurrentQuote();
    if(quote.hasPrice) {const auto price=spin_flex::Decimal(quote.cost);ImGui::TextWrapped("Next cost: %s preview CP",price.data());}
    if(const auto* draw=session.Selected()) ImGui::Text("Obtained: %zu / %zu",draw->progress,draw->rewardCount);
    const auto status=session.CurrentStatus();ImGui::TextWrapped("%s",spin_flex::Message(status));
    ImGui::BeginDisabled(quote.status!=spin_flex::Status::Ready);
    if(Button("Spin preview",ImVec2(-1,height),true)) session.Spin(quote);
    ImGui::EndDisabled();PreviewReveal(session);PreviewRewardGrid(session);
}
}

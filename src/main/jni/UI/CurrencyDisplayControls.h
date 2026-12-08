#pragma once
#include "StudioComponents.h"
#include "../System/Hooks/CurrencyDisplay.h"
#include <cstring>

namespace StudioUI {
static void CurrencyDisplayControls() {
    Toggle("Unlimited CP",&Config.ExtraMenu.UnlimitedCP);
    ImGui::TextDisabled("Local CP display for screenshots.");
    static char digits[21]{};
    static bool invalid=false;
    if(Config.ExtraMenu.UnlimitedCP) {
        const auto current=currency_display::Decimal(Config.ExtraMenu.CPDisplayAmount);
        ImGui::TextWrapped("Displayed CP: %s",current.data());
        if(Button("Set CP amount",ImVec2(-1,std::max(48.f,S(38))))) {
            std::memcpy(digits,current.data(),current.size());invalid=false;
            ImGui::OpenPopup("##cp_amount");
        }
        if(currency_display::status.load()==currency_display::Status::Unsupported)
            ImGui::TextWrapped("CP display is unavailable on this game build.");
        ImGui::TextWrapped("Reopen the lobby or store to refresh its CP label.");
    }
    const auto display=UsableDisplaySize();
    const float modalWidth=std::min(S(340),display.x-24.f);
    ImGui::SetNextWindowPos(ImVec2(display.x*.5f,display.y*.5f),ImGuiCond_Always,ImVec2(.5f,.5f));
    ImGui::SetNextWindowSize(ImVec2(modalWidth,0),ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints(ImVec2(modalWidth,0),ImVec2(modalWidth,std::max(48.f,display.y-16.f)));
    if(ImGui::BeginPopupModal("##cp_amount",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize|
        ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextUnformatted("CP amount");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##cp_digits",digits,sizeof(digits),ImGuiInputTextFlags_CharsDecimal|ImGuiInputTextFlags_CharsNoBlank);
        const float gap=ImGui::GetStyle().ItemSpacing.x;
        const float width=(ImGui::GetContentRegionAvail().x-gap*2)/3;
        const float height=std::max(48.f,S(38));
        constexpr const char* keys[]{"1","2","3","4","5","6","7","8","9","Clear","0","Delete"};
        for(int i=0;i<12;++i) {
            if(Button(keys[i],ImVec2(width,height))) {
                const auto length=std::strlen(digits);
                if(i==9) digits[0]='\0';
                else if(i==11) {if(length) digits[length-1]='\0';}
                else if(length<sizeof(digits)-1) {digits[length]=keys[i][0];digits[length+1]='\0';}
                invalid=false;
            }
            if(i%3!=2) ImGui::SameLine();
        }
        if(invalid) ImGui::TextWrapped("Enter a whole number from 0 to 18446744073709551615.");
        const float half=(ImGui::GetContentRegionAvail().x-gap)*.5f;
        if(Button("Cancel",ImVec2(half,height))) ImGui::CloseCurrentPopup();
        ImGui::SameLine();
        if(Button("Apply",ImVec2(half,height),true)) {
            std::uint64_t value=0;
            if(currency_display::Parse(digits,value)) {
                Config.ExtraMenu.CPDisplayAmount=value;
                currency_display::Publish(Config.ExtraMenu.UnlimitedCP,value);
                invalid=false;ImGui::CloseCurrentPopup();
            } else invalid=true;
        }
        ImGui::EndPopup();
    }
}
}

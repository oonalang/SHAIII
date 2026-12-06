#pragma once
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#include "StudioFonts.h"
#include "../ImGui/FrostedGlass.h"
#include "../ImGui/TouchScroll.h"
#include "ControlDescriptions.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdint>

namespace StudioUI {
static ImFont* BodyFont = nullptr;
static ImFont* TitleFont = nullptr;
static float Scale = 1.0f;
static float BottomInset = 0;
static ImVec2 UsableDisplaySize() {
    const ImVec2 size=ImGui::GetIO().DisplaySize;
    return ImVec2(size.x,std::max(0.f,size.y-std::max(0.f,BottomInset)));
}
static float S(float n) { return n * Scale; }
static ImVec2 V(float x, float y) { return ImVec2(S(x), S(y)); }
static ImVec2 Add(ImVec2 a, ImVec2 b) { return ImVec2(a.x+b.x, a.y+b.y); }
static float Clamp(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
static ImU32 Ink() { return IM_COL32(248,250,255,255); }
static ImU32 Muted() { return IM_COL32(187,196,212,255); }
static ImU32 Accent(int alpha=255) {
    ImVec4 c=ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    c.w=alpha/255.f;
    return ImGui::ColorConvertFloat4ToU32(c);
}
static void ResetGestures() {
    custom::touch::gesture = {};
}
static void Initialize(ImGuiIO& io) {
    ImFontConfig config;
    config.FontDataOwnedByAtlas=false;
    config.OversampleH=2; config.OversampleV=1;
    BodyFont=io.Fonts->AddFontFromMemoryTTF((void*)RegularFontData,sizeof(RegularFontData),16,&config);
    TitleFont=io.Fonts->AddFontFromMemoryTTF((void*)HeadingFontData,sizeof(HeadingFontData),24,&config);
    if(!BodyFont) BodyFont=io.Fonts->AddFontDefault();
    if(!TitleFont) TitleFont=BodyFont;
    io.FontDefault=BodyFont;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ResetGestures();
}
struct Theme {
    ImGuiStyle previous;
    explicit Theme(const float* accent) : previous(ImGui::GetStyle()) {
        const ImVec2 display=ImGui::GetIO().DisplaySize;
        Scale=Clamp(std::min(display.x/1000.f,display.y/640.f),.85f,1.35f);
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        style.WindowPadding=ImVec2(10,8);
        style.FramePadding=ImVec2(8,6);
        style.ItemSpacing=ImVec2(8,6);
        style.ItemInnerSpacing=ImVec2(8,6);
        style.CellPadding=ImVec2(8,4);
        style.WindowRounding=18; style.ChildRounding=14;
        style.FrameRounding=9; style.PopupRounding=12;
        style.ScrollbarSize=9; style.ScrollbarRounding=8;
        style.GrabMinSize=12; style.GrabRounding=12;
        style.WindowBorderSize=0; style.ChildBorderSize=1;
        style.WindowMenuButtonPosition=ImGuiDir_None;
        auto* c=style.Colors;
        
        const ImVec4 a(accent?accent[0]:.678f,accent?accent[1]:.753f,accent?accent[2]:1.f,1.f);
        c[ImGuiCol_Text]=ImVec4(.94f,.95f,1.f,1.f);
        c[ImGuiCol_TextDisabled]=ImVec4(.52f,.57f,.70f,1.f);
        c[ImGuiCol_WindowBg]=ImVec4(.065f,.075f,.095f,.45f);
        c[ImGuiCol_ChildBg]=ImVec4(0,0,0,0);
        c[ImGuiCol_PopupBg]=ImVec4(.07f,.08f,.10f,1.f);
        c[ImGuiCol_Border]=ImVec4(.45f,.48f,.54f,.28f);
        c[ImGuiCol_FrameBg]=ImVec4(.11f,.12f,.15f,1.f);
        c[ImGuiCol_FrameBgHovered]=ImVec4(.17f,.18f,.22f,1.f);
        c[ImGuiCol_FrameBgActive]=ImVec4(.21f,.23f,.28f,1.f);
        c[ImGuiCol_Button]=ImVec4(.075f,.09f,.18f,1.f);
        c[ImGuiCol_ButtonHovered]=ImVec4(.15f,.13f,.34f,1.f);
        c[ImGuiCol_ButtonActive]=ImVec4(.39f,.31f,1.f,.85f);
        c[ImGuiCol_Header]=ImVec4(.15f,.17f,.21f,1.f);
        c[ImGuiCol_HeaderHovered]=ImVec4(.22f,.24f,.29f,1.f);
        c[ImGuiCol_HeaderActive]=ImVec4(.29f,.31f,.36f,1.f);
        c[ImGuiCol_CheckMark]=a; c[ImGuiCol_SliderGrab]=a;
        c[ImGuiCol_SliderGrabActive]=ImVec4(.65f,.58f,1.f,1.f); c[ImGuiCol_NavHighlight]=ImVec4(.65f,.58f,1.f,1.f);
        c[ImGuiCol_TextSelectedBg]=ImVec4(a.x,a.y,a.z,.42f);
        c[ImGuiCol_ScrollbarBg]=ImVec4(.02f,.025f,.06f,.8f);
        c[ImGuiCol_ScrollbarGrab]=ImVec4(.55f,.59f,.65f,.70f);
        c[ImGuiCol_ScrollbarGrabHovered]=ImVec4(.66f,.70f,.76f,.85f);
        c[ImGuiCol_ScrollbarGrabActive]=a;
        style.ScaleAllSizes(Scale);
        ImGui::GetStyle()=style;
        ImGui::PushFont(BodyFont);
    }
    ~Theme() { ImGui::PopFont(); ImGui::GetStyle()=previous; }
};
static void Text(ImDrawList* d, ImVec2 p, float size, ImU32 color, const char* value,
                 float wrap=0, bool heading=false) {
    d->AddText(heading?TitleFont:BodyFont,S(size),p,color,value,nullptr,wrap);
}
static float TextHeight(const char* value,float size,float width,bool heading=false) {
    return (heading?TitleFont:BodyFont)->CalcTextSizeA(S(size),FLT_MAX,width,value).y;
}

static void Glass(ImDrawList* d,ImVec2 p,ImVec2 size,float radius=10,bool active=false,bool hovered=false) {
    clay::Frosted(d,p,Add(p,size),S(std::min(radius,10.f)),active?.60f:.52f);
    if(hovered) d->AddRectFilled(p,Add(p,size),IM_COL32(220,230,255,10),S(std::min(radius,10.f)));
}
static bool Tap(const char* id,ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,ImVec4(0,0,0,0));
    const bool pressed=ImGui::Selectable(id,false,ImGuiSelectableFlags_DontClosePopups,size);
    ImGui::PopStyleColor(2);
    
    return pressed && (!custom::touch::Applies() || custom::touch::Tap());
}
static bool Button(const char* label,ImVec2 size=ImVec2(0,0),bool primary=false) {
    if(primary) {
        ImGui::PushStyleColor(ImGuiCol_Button,ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(.06f,.08f,.12f,1.f));
    }
    const bool clicked=ImGui::Button(label,size);
    if(primary) ImGui::PopStyleColor(2);
    if(ImGui::IsItemHovered() && Description(label)[0]) ImGui::SetTooltip("%s",Description(label));
    return clicked && !(ImGui::IsMouseReleased(0) && ImGui::GetIO().MouseDragMaxDistanceSqr[0]>S(8)*S(8));
}
static void Icon(ImDrawList* d, ImVec2 p, float size, int kind, ImU32 color) {
    const float u=size/24.f;
    auto v=[&](float x,float y){return ImVec2(p.x+x*u,p.y+y*u);};
    const float line=std::max(1.f,2*u);
    if(kind==0) { 
        d->AddBezierCubic(v(2,12),v(7,3),v(17,3),v(22,12),color,line);
        d->AddBezierCubic(v(2,12),v(7,21),v(17,21),v(22,12),color,line);
        d->AddCircle(v(12,12),4*u,color,16,line);
    } else if(kind==1) { 
        d->AddCircleFilled(v(14,4),2*u,color,12);
        d->AddLine(v(13,8),v(10,14),color,line);
        d->AddLine(v(13,8),v(7,9),color,line);
        d->AddLine(v(13,8),v(18,13),color,line);
        d->AddLine(v(10,14),v(5,21),color,line);
        d->AddLine(v(10,14),v(16,16),color,line);
        d->AddLine(v(16,16),v(19,22),color,line);
    } else if(kind==2) { 
        d->AddCircle(v(12,12),7*u,color,20,line);
        d->AddCircleFilled(v(12,12),2*u,color,12);
        d->AddLine(v(12,1),v(12,6),color,line); d->AddLine(v(12,18),v(12,23),color,line);
        d->AddLine(v(1,12),v(6,12),color,line); d->AddLine(v(18,12),v(23,12),color,line);
    } else if(kind==3) { 
        for(int i=0;i<3;++i) {
            const float x=i==0?12.f:(i==1?6.f:18.f), y=i==0?3.f:12.f;
            ImVec2 points[]={v(x,y),v(x+5,y+3),v(x+5,y+9),v(x,y+12),v(x-5,y+9),v(x-5,y+3)};
            d->AddPolyline(points,6,color,ImDrawFlags_Closed,line);
            d->AddLine(v(x-5,y+3),v(x,y+6),color,line);
            d->AddLine(v(x+5,y+3),v(x,y+6),color,line);
            d->AddLine(v(x,y+6),v(x,y+12),color,line);
        }
    } else { 
        d->AddCircle(v(12,12),6*u,color,16,line*1.6f);
        d->AddCircle(v(12,12),2*u,color,12,line);
        for(int i=0;i<8;++i) {
            const float a=i*3.14159265f/4;
            d->AddLine(v(12+7*cosf(a),12+7*sinf(a)),v(12+10*cosf(a),12+10*sinf(a)),color,line*1.8f);
        }
    }
}
static int NavIconIdx(int page) {
    return page==0?0:page==1?1:page==2?2:(page==3 || page==5)?3:4;
}
template<class First, class Second> static void ControlColumns(First first, Second second) {
    if (ImGui::GetContentRegionAvail().x < S(490)) {
        first();
        second();
        return;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, V(5, 0));
    if (ImGui::BeginTable("##control_columns", 2, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings)) {
        ImGui::TableNextColumn();
        first();
        ImGui::TableNextColumn();
        second();
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
}
template<class Render> static void ControlCard(const char* title, Render render) {
    ImGui::PushID(title);
    auto* draw = ImGui::GetWindowDrawList();
    ImDrawListSplitter layers;
    layers.Split(draw, 2);
    layers.SetCurrentChannel(draw, 1);
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, V(9, 8));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, V(7, 3));
    const bool visible = ImGui::BeginTable("##card", 1,
        ImGuiTableFlags_PadOuterX | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings);
    if (visible) {
        ImGui::TableNextColumn();
        Text(draw, ImGui::GetCursorScreenPos(), 12, Ink(), title, 0, true);
        ImGui::Dummy(V(1, 17));
        render();
        ImGui::EndTable();
    }
    ImGui::PopStyleVar(2);
    layers.SetCurrentChannel(draw, 0);
    if (visible) {
        const auto lo = ImGui::GetItemRectMin();
        const auto hi = ImGui::GetItemRectMax();
        draw->AddRectFilled(lo, hi, IM_COL32(15, 19, 25, 190), S(9));
        draw->AddRect(lo, hi, IM_COL32(174, 196, 230, 28), S(9));
    }
    layers.Merge(draw);
    ImGui::Dummy(V(0, 3));
    ImGui::PopID();
}
static bool Toggle(const char* label,bool* value) {
    ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    const bool pressed=Tap("##toggle",ImVec2(width,S(26)));
    if(pressed) *value=!*value;
    if (ImGui::IsItemVisible()) {
        auto* draw = ImGui::GetWindowDrawList();
        const auto boxMin = Add(p, V(0, 6));
        const auto boxMax = Add(boxMin, V(14, 14));
        draw->AddRectFilled(boxMin, boxMax, *value ? ImGui::GetColorU32(ImGuiCol_CheckMark) :
            ImGui::GetColorU32(ImVec4(.71f, .78f, .89f, .1f)), S(3));
        if (*value) ImGui::RenderCheckMark(draw, Add(boxMin, V(3, 2.5f)),
            ImGui::GetColorU32(ImVec4(.08f, .12f, .19f, 1.f)), S(8));
        else draw->AddRect(boxMin, boxMax, ImGui::GetColorU32(ImVec4(.71f, .78f, .89f, .28f)), S(3));
        draw->PushClipRect(p, Add(p, ImVec2(width, S(26))), true);
        const auto ink = ImGui::GetColorU32(*value ? Ink() : Muted());
        Text(draw, Add(p, V(22, 5)), 14, ink, label);
        draw->PopClipRect();
    }
    if(ImGui::IsItemHovered() && Description(label)[0]) ImGui::SetTooltip("%s",Description(label));
    ImGui::PopID();return pressed;
}
static bool Slider(const char* label,float* value,float low,float high,const char* format="%.1f") {
    ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();const float width=ImGui::GetContentRegionAvail().x;
    Text(ImGui::GetWindowDrawList(),p,13,Muted(),label);
    char number[64];std::snprintf(number,sizeof(number),format,*value);
    const auto measured=BodyFont->CalcTextSizeA(S(13),FLT_MAX,0,number);
    Text(ImGui::GetWindowDrawList(),ImVec2(p.x+width-measured.x,p.y),13,Ink(),number);
    ImGui::SetCursorScreenPos(Add(p,V(0,18)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,V(0,4));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0,0,0,0));
    ImGui::SetNextItemWidth(width);
    const float previous=*value;
    bool changed=ImGui::SliderFloat("##value",value,low,high,format,ImGuiSliderFlags_AlwaysClamp);
    if(custom::touch::Applies() && !custom::touch::Horizontal() && !custom::touch::Tap()) {*value=previous;changed=false;}
    if(custom::touch::Tap() && ImGui::IsItemHovered()) {
        *value=low+(high-low)*Clamp((ImGui::GetIO().MousePos.x-p.x)/std::max(1.f,width),0,1);changed=*value!=previous;
    }
    const auto lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax();
    const float y=(lo.y+hi.y)*.5f;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(lo.x,y-S(2)),ImVec2(hi.x,y+S(2)),ImGui::GetColorU32(ImVec4(.9f,.94f,1.f,.15f)),S(2));
    const float fraction=high>low?Clamp((*value-low)/(high-low),0,1):0;
    if (fraction>0) ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(lo.x,y-S(2)),ImVec2(lo.x+(hi.x-lo.x)*fraction,y+S(2)),ImGui::GetColorU32(ImGuiCol_CheckMark),S(2));
    ImGui::PopStyleColor(6);ImGui::PopStyleVar();
    ImGui::SetCursorScreenPos(p);ImGui::Dummy(ImVec2(width,S(43)));
    ImGui::PopID();return changed;
}
template<class Enum> static void Choice(const char* label,Enum& value,const char* const* items,int count,
                                       const std::uint32_t* selectionBits=nullptr,const char* preview=nullptr) {
    if(!items || count<=0) return;
    ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();
    Text(ImGui::GetWindowDrawList(),p,13,Muted(),label);
    ImGui::Dummy(V(0,18));
    const float width=std::max(1.f,ImGui::GetContentRegionAvail().x);
    const int selected=static_cast<int>(value);
    const auto at=ImGui::GetCursorScreenPos();
    const float row=std::max(48.f,S(44)),textSize=std::max(16.f,S(16));
    const ImVec2 bounds(width,row);
    if(Tap("##value",bounds)) ImGui::OpenPopup("##choices");
    const bool hovered=ImGui::IsItemHovered();
    const bool open=ImGui::IsPopupOpen("##choices");
    auto* draw=ImGui::GetWindowDrawList();
    if(ImGui::IsItemVisible()) {
        draw->AddRectFilled(at,Add(at,bounds),hovered||open?IM_COL32(38,42,50,255):IM_COL32(25,29,36,255),S(7));
        draw->AddRect(at,Add(at,bounds),open?Accent():IM_COL32(140,150,165,75),S(7));
        draw->PushClipRect(Add(at,V(10,0)),ImVec2(at.x+width-S(32),at.y+bounds.y),true);
        draw->AddText(BodyFont,textSize,ImVec2(at.x+S(12),at.y+(row-textSize)*.5f),Ink(),
            preview?preview:selected>=0&&selected<count?items[selected]:"Select");
        draw->PopClipRect();
        const ImVec2 center(at.x+width-S(17),at.y+bounds.y*.5f);
        draw->AddLine(Add(center,V(-4,-2)),Add(center,V(0,3)),Ink(),S(1.5f));
        draw->AddLine(Add(center,V(0,3)),Add(center,V(4,-2)),Ink(),S(1.5f));
    }
    if(open) {
        const auto display=UsableDisplaySize();
        const float gap=S(4),padding=std::max(8.f,S(8)),spacing=S(4),scrollbar=std::max(14.f,S(14));
        const float below=std::max(0.f,display.y-at.y-bounds.y-gap-S(4));
        const float above=std::max(0.f,at.y-gap-S(4));
        const float desired=count*row+(count-1)*spacing+padding*2;
        const bool down=below>=desired || below>=above;
        const float room=std::max(below,above);
        const float height=std::min(desired,std::max(1.f,std::min(room,6*row+5*spacing+padding*2)));
        float labelWidth=0;
        for(int i=0;i<count;++i) if(items[i])
            labelWidth=std::max(labelWidth,BodyFont->CalcTextSizeA(textSize,FLT_MAX,0,items[i]).x);
        const float popupWidth=std::min(std::max({width,S(224),labelWidth+padding*2+S(32)+scrollbar}),std::max(1.f,display.x-S(8)));
        const float x=Clamp(at.x,S(4),std::max(S(4),display.x-popupWidth-S(4)));
        const float y=Clamp(down?at.y+bounds.y+gap:at.y-gap-height,S(4),std::max(S(4),display.y-height-S(4)));
        ImGui::SetNextWindowPos(ImVec2(x,y));
        ImGui::SetNextWindowSize(ImVec2(popupWidth,height));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(padding,padding));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(0,spacing));
        ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign,ImVec2(0,.5f));
        ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,scrollbar);
        if(ImGui::BeginPopup("##choices",ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings)) {
            auto* popup=ImGui::GetCurrentWindow();
            const float parentScale=popup->ParentWindow?popup->ParentWindow->FontWindowScale:1.f;
            ImGui::SetWindowFontScale(textSize/std::max(1.f,GImGui->FontBaseSize*parentScale));
            for(int i=0;i<count;++i) {
                ImGui::PushID(i);
                const bool active=selectionBits?(selectionBits[i]?(static_cast<std::uint32_t>(selected)&selectionBits[i])!=0:selected==0):i==selected;
                const bool pressed=ImGui::Selectable(items[i],active,ImGuiSelectableFlags_DontClosePopups,ImVec2(0,row));
                if(selectionBits && active) {
                    const auto bounds=ImGui::GetItemRectMax();
                    ImGui::RenderCheckMark(ImGui::GetWindowDrawList(),ImVec2(bounds.x-S(24),bounds.y-row*.5f-S(7)),Accent(),S(14));
                }
                if(pressed && (!custom::touch::Applies() || custom::touch::Tap())) {
                    if(selectionBits) value=static_cast<Enum>(selectionBits[i]?static_cast<std::uint32_t>(selected)^selectionBits[i]:0);
                    else {
                        value=static_cast<Enum>(i);
                        ImGui::CloseCurrentPopup();
                    }
                }
                if(active && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
                ImGui::PopID();
            }
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar(4);
    }
    ImGui::PopID();
}
static void Color(const char* label,float* value) {
    ImGui::PushID(label);
    ImGui::BeginDisabled(!value);
    float rgb[3]{};
    const bool byteRange=value && (value[0]>1 || value[1]>1 || value[2]>1);
    if(value) for(int i=0;i<3;++i) rgb[i]=value[i]/(byteRange?255.f:1.f);
    if(ImGui::ColorEdit3(label,rgb,ImGuiColorEditFlags_NoInputs) && value)
        for(int i=0;i<3;++i) value[i]=rgb[i]*(byteRange?255.f:1.f);
    ImGui::EndDisabled();ImGui::PopID();
}
static void Heading(const char* title,const char* subtitle) {
    const ImVec2 p=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    const float titleHeight=TextHeight(title,28,width,true);
    const float subHeight=TextHeight(subtitle,14,width);
    Text(ImGui::GetWindowDrawList(),p,28,Ink(),title,width,true);
    Text(ImGui::GetWindowDrawList(),ImVec2(p.x,p.y+titleHeight+S(8)),14,Muted(),subtitle,width);
    ImGui::Dummy(ImVec2(width,titleHeight+subHeight+S(18)));
}

}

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

namespace StudioUI {
static ImFont* BodyFont = nullptr;
static ImFont* TitleFont = nullptr;
static float Scale = 1.0f;
static float BottomInset = 0;
static ImVec2 UsableDisplaySize() {
    const ImVec2 size=ImGui::GetIO().DisplaySize;
    return ImVec2(size.x,std::max(0.f,size.y-std::max(0.f,BottomInset)));
}
static bool GridOpen = false;
static bool ExclusiveDrag = false;
static int CurrentIcon = 0;
static const char* PendingSection = nullptr;
static ImGuiID ScrollOwner = 0;
static ImVec2 ScrollStart, ScrollLast;
static bool ScrollDragging = false;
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
    ScrollOwner=0; ScrollDragging=false; ExclusiveDrag=false;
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
    GridOpen=false;
    ResetGestures();
}
struct Theme {
    ImGuiStyle previous;
    explicit Theme(const float* accent) : previous(ImGui::GetStyle()) {
        const ImVec2 display=ImGui::GetIO().DisplaySize;
        const bool portrait=display.y>display.x;
        Scale=Clamp(std::min(display.x/1000.f,display.y/640.f),.85f,1.35f);
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        style.WindowPadding=ImVec2(10,8);
        style.FramePadding=ImVec2(8,4);
        style.ItemSpacing=ImVec2(8,5);
        style.ItemInnerSpacing=ImVec2(8,6);
        style.CellPadding=ImVec2(8,4);
        style.WindowRounding=18; style.ChildRounding=14;
        style.FrameRounding=9; style.PopupRounding=12;
        style.ScrollbarSize=5; style.ScrollbarRounding=8;
        style.GrabMinSize=12; style.GrabRounding=12;
        style.WindowBorderSize=0; style.ChildBorderSize=1;
        style.WindowMenuButtonPosition=ImGuiDir_None;
        auto* c=style.Colors;
        
        const ImVec4 a(accent?accent[0]:.678f,accent?accent[1]:.753f,accent?accent[2]:1.f,1.f);
        c[ImGuiCol_Text]=ImVec4(.94f,.95f,1.f,1.f);
        c[ImGuiCol_TextDisabled]=ImVec4(.52f,.57f,.70f,1.f);
        c[ImGuiCol_WindowBg]=ImVec4(.065f,.075f,.095f,.45f);
        c[ImGuiCol_ChildBg]=ImVec4(0,0,0,0);
        c[ImGuiCol_PopupBg]=ImVec4(.035f,.045f,.095f,.99f);
        c[ImGuiCol_Border]=ImVec4(.34f,.32f,.72f,.50f);
        c[ImGuiCol_FrameBg]=ImVec4(.065f,.085f,.16f,1.f);
        c[ImGuiCol_FrameBgHovered]=ImVec4(.11f,.12f,.25f,1.f);
        c[ImGuiCol_FrameBgActive]=ImVec4(.16f,.14f,.34f,1.f);
        c[ImGuiCol_Button]=ImVec4(.075f,.09f,.18f,1.f);
        c[ImGuiCol_ButtonHovered]=ImVec4(.15f,.13f,.34f,1.f);
        c[ImGuiCol_ButtonActive]=ImVec4(.39f,.31f,1.f,.85f);
        c[ImGuiCol_Header]=ImVec4(.12f,.12f,.27f,1.f);
        c[ImGuiCol_HeaderHovered]=ImVec4(.20f,.17f,.43f,1.f);
        c[ImGuiCol_HeaderActive]=ImVec4(.39f,.31f,1.f,.75f);
        c[ImGuiCol_CheckMark]=a; c[ImGuiCol_SliderGrab]=a;
        c[ImGuiCol_SliderGrabActive]=ImVec4(.65f,.58f,1.f,1.f); c[ImGuiCol_NavHighlight]=ImVec4(.65f,.58f,1.f,1.f);
        c[ImGuiCol_TextSelectedBg]=ImVec4(a.x,a.y,a.z,.42f);
        c[ImGuiCol_ScrollbarBg]=ImVec4(.02f,.025f,.06f,.8f);
        c[ImGuiCol_ScrollbarGrab]=ImVec4(.31f,.28f,.68f,.65f);
        c[ImGuiCol_ScrollbarGrabHovered]=ImVec4(.48f,.40f,.92f,.85f);
        c[ImGuiCol_ScrollbarGrabActive]=ImVec4(.58f,.50f,1.f,1.f);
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
static void EndGrid() {
    if(GridOpen) { ImGui::EndTable(); GridOpen=false; }
}
static int NavIconIdx(int page) {
    return page==0?0:page==1?1:page==2?2:(page==3 || page==5)?3:4;
}
static void NextCell(bool fullWidth=false) {
    if(!GridOpen) {
        const int columns=!fullWidth && ImGui::GetContentRegionAvail().x>=S(570)?2:1;
        GridOpen=ImGui::BeginTable("##glass_grid",columns,ImGuiTableFlags_SizingStretchSame);
    }
    if(GridOpen) ImGui::TableNextColumn();
}
static void Section(const char* title) {
    EndGrid();
    ImGui::PushID(title);
    const ImVec2 p=ImGui::GetCursorScreenPos();
    Text(ImGui::GetWindowDrawList(),Add(p,V(6,12)),12,Muted(),title);
    ImGui::Dummy(V(1,38));
    if(PendingSection && std::strcmp(PendingSection,title)==0) {
        ImGui::SetScrollHereY(0); PendingSection=nullptr;
    }
    ImGui::PopID();
}
static bool Toggle(const char* label,bool* value) {
    NextCell();ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    const bool pressed=Tap("##toggle",ImVec2(width,S(29)));
    if(pressed) *value=!*value;
    auto* draw=ImGui::GetWindowDrawList();
    draw->AddRectFilled(Add(p,V(0,8)),Add(p,V(13,21)),*value?Accent():IM_COL32(220,230,255,28),S(3));
    const float labelSize=S(14);auto* font=BodyFont;
    draw->PushClipRect(p,ImVec2(p.x+width,p.y+S(29)),true);
    draw->AddText(font,labelSize,Add(p,V(22,6)),*value?Ink():Muted(),label);
    draw->PopClipRect();
    if(ImGui::IsItemHovered() && Description(label)[0]) ImGui::SetTooltip("%s",Description(label));
    ImGui::PopID();return pressed;
}
static void Sun(ImDrawList* d,ImVec2 center,float radius,ImU32 color) {
    d->AddCircleFilled(center,radius*.42f,color,24);
    for(int i=0;i<8;++i) {
        const float a=i*3.14159265f/4;
        d->AddLine(ImVec2(center.x+std::cos(a)*radius*.69f,center.y+std::sin(a)*radius*.69f),
                   ImVec2(center.x+std::cos(a)*radius,center.y+std::sin(a)*radius),color,S(2));
    }
}
static bool Slider(const char* label,float* value,float low,float high,const char* format="%.1f") {
    NextCell();ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();const float width=ImGui::GetContentRegionAvail().x;
    Text(ImGui::GetWindowDrawList(),p,13,Muted(),label);
    char number[64];std::snprintf(number,sizeof(number),format,*value);
    const auto measured=BodyFont->CalcTextSizeA(S(13),FLT_MAX,0,number);
    Text(ImGui::GetWindowDrawList(),ImVec2(p.x+width-measured.x,p.y),13,Ink(),number);
    ImGui::SetCursorScreenPos(Add(p,V(0,18)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,V(0,0));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(1,1,1,.08f));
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
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(lo.x,y-S(1.5f)),ImVec2(hi.x,y+S(1.5f)),IM_COL32(230,240,255,22),S(2));
    const float fraction=high>low?Clamp((*value-low)/(high-low),0,1):0;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(lo.x,y-S(1.5f)),ImVec2(lo.x+(hi.x-lo.x)*fraction,y+S(1.5f)),Accent(),S(2));
    ImGui::PopStyleColor(4);ImGui::PopStyleVar();
    ExclusiveDrag|=ImGui::IsItemActive() && (!custom::touch::Applies() || custom::touch::Horizontal());
    ImGui::SetCursorScreenPos(p);ImGui::Dummy(ImVec2(width,S(43)));
    ImGui::PopID();return changed;
}
template<class Enum> static void Choice(const char* label,Enum& value,const char* const* items,int count) {
    NextCell();ImGui::PushID(label);
    Text(ImGui::GetWindowDrawList(),ImGui::GetCursorScreenPos(),13,Muted(),label);
    ImGui::Dummy(V(0,18));ImGui::SetNextItemWidth(-1);
    int selected=static_cast<int>(value);
    if(ImGui::Combo("##value",&selected,items,count)) value=static_cast<Enum>(selected);
    ImGui::PopID();
}
static void Color(const char* label,float* value) {
    NextCell();ImGui::PushID(label);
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

static void ContentScroll() {
    auto* window=ImGui::GetCurrentWindow();
    auto& io=ImGui::GetIO();
    if(ImGui::IsMouseClicked(0) && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && !ExclusiveDrag) {
        ScrollOwner=window->ID; ScrollStart=ScrollLast=io.MousePos; ScrollDragging=false;
    }
    if(ScrollOwner==window->ID) {
        if(ExclusiveDrag || GImGui->ActiveId==ImGui::GetWindowScrollbarID(window,ImGuiAxis_Y)) {
            ScrollOwner=0; ScrollDragging=false;
        } else if(ImGui::IsMouseDown(0)) {
            if(std::fabs(io.MousePos.y-ScrollStart.y)>S(8)) ScrollDragging=true;
            if(ScrollDragging) {
                ImGui::ClearActiveID();
                const float scroll=window->ScrollTarget.y<FLT_MAX?window->ScrollTarget.y:window->Scroll.y;
                ImGui::SetScrollY(window,Clamp(scroll+ScrollLast.y-io.MousePos.y,0,window->ScrollMax.y));
            }
            ScrollLast=io.MousePos;
        } else { ScrollOwner=0; ScrollDragging=false; }
    }
}
} // namespace StudioUI

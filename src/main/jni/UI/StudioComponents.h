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
static ImU32 Ink() { return IM_COL32(242,240,248,255); }
static ImU32 Muted() { return IM_COL32(168,166,183,255); }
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
        style.ItemSpacing=ImVec2(8,5);
        style.ItemInnerSpacing=ImVec2(8,6);
        style.CellPadding=ImVec2(8,4);
        style.WindowRounding=18; style.ChildRounding=14;
        style.FrameRounding=9; style.PopupRounding=12;
        style.ScrollbarSize=9; style.ScrollbarRounding=8;
        style.GrabMinSize=12; style.GrabRounding=12;
        style.WindowBorderSize=0; style.ChildBorderSize=1;
        style.WindowMenuButtonPosition=ImGuiDir_None;
        auto* c=style.Colors;
        
        const bool defaultAccent=!accent ||
            (std::fabs(accent[0]-.678f)<.004f && std::fabs(accent[1]-.753f)<.004f && accent[2]>.996f);
        const ImVec4 a=defaultAccent?ImVec4(.70f,.56f,.90f,1.f):ImVec4(accent[0],accent[1],accent[2],1.f);
        c[ImGuiCol_Text]=ImVec4(.94f,.95f,1.f,1.f);
        c[ImGuiCol_TextDisabled]=ImVec4(.52f,.57f,.70f,1.f);
        c[ImGuiCol_WindowBg]=ImVec4(.065f,.075f,.095f,.45f);
        c[ImGuiCol_ChildBg]=ImVec4(0,0,0,0);
        c[ImGuiCol_PopupBg]=ImVec4(.11f,.105f,.145f,1.f);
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
    ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0,0,0,0));
    const bool clicked=ImGui::Button(label,size);
    ImGui::PopStyleColor(4);
    if(ImGui::IsItemVisible()) {
        auto* draw=ImGui::GetWindowDrawList();
        const auto lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax();
        const bool held=ImGui::IsItemActive();
        const float lift=held?-.4f:1.f;
        const float light=ImGui::IsItemHovered()?.025f:0;
        const auto accent=ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        const ImVec4 tint=primary?ImVec4(accent.x,accent.y,accent.z,1.f):
            ImVec4(.17f+light,.165f+light,.215f+light,1.f);
        clay::Soft(draw,lo,hi,S(10),tint,lift);
        const auto textSize=ImGui::CalcTextSize(label,nullptr,true);
        const ImVec2 at((lo.x+hi.x-textSize.x)*.5f,(lo.y+hi.y-textSize.y)*.5f);
        draw->PushClipRect(lo,hi,true);
        draw->AddText(BodyFont,ImGui::GetFontSize(),at,
            ImGui::GetColorU32(primary?IM_COL32(31,23,44,255):Ink()),label);
        draw->PopClipRect();
    }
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
    } else if(kind==5) {
        d->AddCircle(v(12,6),4*u,color,18,line);
        d->AddBezierCubic(v(4,22),v(4,11),v(20,11),v(20,22),color,line);
        d->AddLine(v(4,22),v(20,22),color,line);
    } else if(kind==6) {
        d->AddRect(v(3,9),v(21,18),color,2*u,0,line);
        d->AddLine(v(5,9),v(8,4),color,line);
        d->AddLine(v(8,4),v(17,4),color,line);
        d->AddLine(v(17,4),v(20,9),color,line);
        d->AddCircleFilled(v(7,13),1.3f*u,color,10);
        d->AddCircleFilled(v(17,13),1.3f*u,color,10);
        d->AddLine(v(6,18),v(6,21),color,line);
        d->AddLine(v(18,18),v(18,21),color,line);
    } else if(kind==7) {
        const ImVec2 corners[]{v(3,16),v(17,3),v(22,8),v(8,21)};
        d->AddPolyline(corners,4,color,ImDrawFlags_Closed,line);
        for(int i=0;i<3;++i) {
            const float offset=4.f*i;
            d->AddLine(v(9+offset,12-offset),v(11+offset,14-offset),color,line);
        }
    } else if(kind==8) {
        d->AddLine(v(3,19),v(9,4),color,line);
        d->AddLine(v(9,4),v(15,19),color,line);
        d->AddLine(v(6,13),v(12,13),color,line);
        d->AddCircle(v(19,15),4*u,color,16,line);
        d->AddLine(v(23,11),v(23,19),color,line);
    } else if(kind==10) {
        const ImVec2 corners[]{v(12,2),v(21,7),v(21,17),v(12,22),v(3,17),v(3,7)};
        d->AddPolyline(corners,6,color,ImDrawFlags_Closed,line);
        d->AddLine(v(3,7),v(12,12),color,line);
        d->AddLine(v(21,7),v(12,12),color,line);
        d->AddLine(v(12,12),v(12,22),color,line);
    } else if(kind==9) {
        for(int row=0;row<2;++row) for(int column=0;column<2;++column) {
            const float x=3.f+11.f*column,y=3.f+11.f*row;
            d->AddRect(v(x,y),v(x+7,y+7),color,1.5f*u,0,line);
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
    return page==0?0:page==1?1:page==2?2:page==3?3:page==5?9:4;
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
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,V(0,3));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,V(7,4));
    if(ImGui::BeginTable("##card",1,
        ImGuiTableFlags_PadOuterX|ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings)) {
        ImGui::TableNextColumn();
        Text(ImGui::GetWindowDrawList(),ImGui::GetCursorScreenPos(),12,Muted(),title,0,true);
        ImGui::Dummy(V(1,20));
        render();
        ImGui::EndTable();
    }
    ImGui::PopStyleVar(2);
    ImGui::Dummy(V(0,5));
    ImGui::PopID();
}
static bool Toggle(const char* label,bool* value,int icon=2,bool detailed=true) {
    ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    const char* description=detailed?Description(label):"";
    const float height=detailed?38.f:28.f;
    const bool pressed=Tap("##toggle",ImVec2(width,S(height)));
    if(pressed) *value=!*value;
    if(ImGui::IsItemVisible()) {
        auto* draw=ImGui::GetWindowDrawList();
        const auto rowEnd=Add(p,ImVec2(width,S(height)));
        const auto track=Add(p,ImVec2(width-S(44),S((height-20)*.5f)));
        const float light=ImGui::IsItemHovered()?.015f:0;
        if(detailed)
            clay::Soft(draw,p,rowEnd,S(11),ImVec4(.17f+light,.165f+light,.215f+light,1.f),.7f);
        Icon(draw,Add(p,V(12,(height-18)*.5f)),S(18),icon,ImGui::GetColorU32(Muted()));
        const auto accent=ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        const ImVec4 tint=*value?ImVec4(accent.x*.43f,accent.y*.43f,accent.z*.43f,1.f):
            ImVec4(.085f,.08f,.115f,1.f);
        clay::Soft(draw,track,Add(track,V(34,20)),S(10),tint,-.8f);
        const ImVec2 thumb=Add(track,V(*value?25:9,10));
        const ImVec4 thumbTint=*value?ImVec4(.80f,.71f,.95f,1.f):ImVec4(.48f,.47f,.55f,1.f);
        clay::Soft(draw,Add(thumb,V(-7.5f,-7.5f)),Add(thumb,V(7.5f,7.5f)),S(7.5f),thumbTint,1.2f);
        draw->PushClipRect(Add(p,V(39,0)),Add(track,V(-7,29)),true);
        Text(draw,Add(p,V(40,description[0]?5:(height-14)*.5f)),14,ImGui::GetColorU32(Ink()),label);
        if(description[0]) Text(draw,Add(p,V(40,22)),11,ImGui::GetColorU32(Muted()),description);
        draw->PopClipRect();
    }
    if(ImGui::IsItemHovered() && description[0]) ImGui::SetTooltip("%s",description);
    ImGui::PopID();return pressed;
}
static bool Slider(const char* label,float* value,float low,float high,const char* format="%.1f") {
    ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();const float width=ImGui::GetContentRegionAvail().x;
    Text(ImGui::GetWindowDrawList(),p,13,ImGui::GetColorU32(Muted()),label);
    char number[64];std::snprintf(number,sizeof(number),format,*value);
    const auto measured=BodyFont->CalcTextSizeA(S(13),FLT_MAX,0,number);
    Text(ImGui::GetWindowDrawList(),ImVec2(p.x+width-measured.x,p.y),13,ImGui::GetColorU32(Ink()),number);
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
    auto* draw=ImGui::GetWindowDrawList();
    const float start=lo.x+S(7),end=std::max(start,hi.x-S(7));
    clay::Soft(draw,ImVec2(start,y-S(3)),ImVec2(end,y+S(3)),S(3),ImVec4(.08f,.075f,.11f,1.f),-.7f);
    const float fraction=high>low?Clamp((*value-low)/(high-low),0,1):0;
    const float knobX=start+(end-start)*fraction;
    if(fraction>0) draw->AddRectFilled(ImVec2(start,y-S(1.5f)),ImVec2(knobX,y+S(1.5f)),
        ImGui::GetColorU32(ImGuiCol_CheckMark),S(1.5f));
    clay::Soft(draw,ImVec2(knobX-S(6),y-S(6)),ImVec2(knobX+S(6),y+S(6)),S(6),
        ImVec4(.77f,.67f,.92f,1.f),1.2f);
    ImGui::PopStyleColor(6);ImGui::PopStyleVar();
    ImGui::SetCursorScreenPos(p);ImGui::Dummy(ImVec2(width,S(40)));
    ImGui::PopID();return changed;
}
template<class Enum> static void Choice(const char* label,Enum& value,const char* const* items,int count,
                                       const std::uint32_t* selectionBits=nullptr,const char* preview=nullptr) {
    if(!items || count<=0) return;
    ImGui::PushID(label);
    const auto p=ImGui::GetCursorScreenPos();
    const float available=std::max(1.f,ImGui::GetContentRegionAvail().x);
    const bool inlineRow=available>=S(320);
    if(inlineRow) {
        auto* draw=ImGui::GetWindowDrawList();
        Text(draw,Add(p,V(0,7)),13,ImGui::GetColorU32(Muted()),label);
        ImGui::SetCursorScreenPos(Add(p,ImVec2(available*.53f,0)));
    } else {
        Text(ImGui::GetWindowDrawList(),p,13,ImGui::GetColorU32(Muted()),label);
        ImGui::Dummy(V(0,18));
    }
    const float width=inlineRow?available*.47f:available;
    const int selected=static_cast<int>(value);
    const auto at=ImGui::GetCursorScreenPos();
    const ImVec2 bounds(width,S(28));
    if(Tap("##value",bounds)) ImGui::OpenPopup("##choices");
    const bool hovered=ImGui::IsItemHovered();
    const bool open=ImGui::IsPopupOpen("##choices");
    auto* draw=ImGui::GetWindowDrawList();
    if(ImGui::IsItemVisible()) {
        const float light=hovered||open?.018f:0;
        clay::Soft(draw,at,Add(at,bounds),S(9),
            ImVec4(.10f+light,.095f+light,.14f+light,1.f),-.8f);
        draw->PushClipRect(Add(at,V(8,0)),ImVec2(at.x+width-S(24),at.y+bounds.y),true);
        Text(draw,Add(at,V(10,7)),13,ImGui::GetColorU32(Ink()),
            preview?preview:selected>=0&&selected<count?items[selected]:"Select");
        draw->PopClipRect();
        const ImVec2 center(at.x+width-S(12),at.y+bounds.y*.5f);
        draw->AddLine(Add(center,V(-3,-2)),Add(center,V(0,2)),ImGui::GetColorU32(Muted()),S(1.3f));
        draw->AddLine(Add(center,V(0,2)),Add(center,V(3,-2)),ImGui::GetColorU32(Muted()),S(1.3f));
    }
    if(open) {
        const auto display=UsableDisplaySize();
        const float gap=S(4),padding=S(6),row=S(32);
        const float below=std::max(0.f,display.y-at.y-bounds.y-gap-S(4));
        const float above=std::max(0.f,at.y-gap-S(4));
        const float desired=count*(row+S(3))+padding*2;
        const bool down=below>=desired || below>=above;
        const float room=std::max(below,above);
        const float height=std::min(desired,std::max(1.f,std::min(room,S(240))));
        const float popupWidth=std::min(std::max(width,S(128)),std::max(1.f,display.x-S(8)));
        const float x=Clamp(at.x,S(4),std::max(S(4),display.x-popupWidth-S(4)));
        const float y=Clamp(down?at.y+bounds.y+gap:at.y-gap-height,S(4),std::max(S(4),display.y-height-S(4)));
        ImGui::SetNextWindowPos(ImVec2(x,y));
        ImGui::SetNextWindowSize(ImVec2(popupWidth,height));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,V(6,6));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,V(0,3));
        if(ImGui::BeginPopup("##choices",ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings)) {
            ImGui::SetWindowFontScale(Scale);
            for(int i=0;i<count;++i) {
                ImGui::PushID(i);
                const bool active=selectionBits?(selectionBits[i]?(static_cast<std::uint32_t>(selected)&selectionBits[i])!=0:selected==0):i==selected;
                const bool pressed=ImGui::Selectable(items[i],active,ImGuiSelectableFlags_DontClosePopups,ImVec2(0,row));
                if(selectionBits && active) {
                    const auto bounds=ImGui::GetItemRectMax();
                    ImGui::RenderCheckMark(ImGui::GetWindowDrawList(),ImVec2(bounds.x-S(19),bounds.y-row*.5f-S(5)),Accent(),S(10));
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
        ImGui::PopStyleVar(2);
    }
    if(inlineRow) {
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(available,S(30)));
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

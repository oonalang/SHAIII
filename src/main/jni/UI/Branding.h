#pragma once
#include "AssetTextures.h"
namespace shai {
inline constexpr char name[]="NIC X SHAI";
inline constexpr ImU32 wordmarkPurple=IM_COL32(184,115,255,255);
inline float Wordmark(ImDrawList* draw,ImVec2 at,ImFont* font,float size,ImU32 white,ImU32 purple) {
    const float prefixWidth=font->CalcTextSizeA(size,FLT_MAX,0,"NIC ").x;
    const float xWidth=font->CalcTextSizeA(size,FLT_MAX,0,"X").x;
    const auto* glyph=font->FindGlyph('X');
    const float split=at.x+prefixWidth+(glyph->X0+glyph->X1)*.5f*size/font->FontSize;
    draw->AddText(font,size,at,white,"NIC ");
    const ImVec2 xAt(at.x+prefixWidth,at.y);
    draw->PushClipRect(xAt,ImVec2(split,at.y+size*1.5f),true);
    draw->AddText(font,size,xAt,white,"X");
    draw->PopClipRect();
    draw->PushClipRect(ImVec2(split,at.y),ImVec2(xAt.x+xWidth,at.y+size*1.5f),true);
    draw->AddText(font,size,xAt,purple,"X");
    draw->PopClipRect();
    draw->AddText(font,size,ImVec2(xAt.x+xWidth,at.y),purple," SHAI");
    return prefixWidth+xWidth+font->CalcTextSizeA(size,FLT_MAX,0," SHAI").x;
}
inline void Mark(ImDrawList* draw,ImVec2 at,float side,ImU32 color) {
    const int alpha=(color>>IM_COL32_A_SHIFT)&255;
    const auto white=IM_COL32(248,248,255,alpha);
    const auto purple=(wordmarkPurple&~IM_COL32_A_MASK)|(color&IM_COL32_A_MASK);
    const float stroke=std::max(1.f,side*.06f);
    auto point=[&](float x,float y) {return ImVec2(at.x+side*x,at.y+side*y);};
    const ImVec2 n[]{point(.06f,.78f),point(.06f,.22f),point(.28f,.78f),point(.28f,.22f)};
    draw->AddPolyline(n,4,white,0,stroke);
    draw->PushClipRect(at,point(.5f,1.f),true);
    draw->AddLine(point(.39f,.22f),point(.61f,.78f),white,stroke);
    draw->AddLine(point(.39f,.78f),point(.61f,.22f),white,stroke);
    draw->PopClipRect();
    draw->PushClipRect(point(.5f,0),point(1.f,1.f),true);
    draw->AddLine(point(.39f,.22f),point(.61f,.78f),purple,stroke);
    draw->AddLine(point(.39f,.78f),point(.61f,.22f),purple,stroke);
    draw->PopClipRect();
    const ImVec2 s[]{point(.94f,.22f),point(.78f,.22f),point(.72f,.28f),point(.72f,.42f),
        point(.94f,.58f),point(.94f,.72f),point(.88f,.78f),point(.72f,.78f)};
    draw->AddPolyline(s,8,purple,0,stroke);
}
inline void Logo(ImDrawList* draw,ImVec2 lo,ImVec2 hi,float radius) {
    if(ui_assets::DrawLogo(draw,lo,hi,radius)) return;
    draw->AddRectFilled(lo,hi,IM_COL32(184,115,255,20),radius);
    const float side=std::min(hi.x-lo.x,hi.y-lo.y)*.74f;
    Mark(draw,ImVec2((lo.x+hi.x-side)*.5f,(lo.y+hi.y-side)*.5f),side,wordmarkPurple);
}
}

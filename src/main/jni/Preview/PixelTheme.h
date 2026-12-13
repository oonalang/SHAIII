#pragma once

#include "imgui.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>

namespace PixelUI {
constexpr ImU32 Ink = IM_COL32(32, 25, 35, 255);
constexpr ImU32 Night = IM_COL32(26, 22, 31, 255);
constexpr ImU32 Plum = IM_COL32(72, 49, 67, 255);
constexpr ImU32 Violet = IM_COL32(139, 110, 143, 255);
constexpr ImU32 Paper = IM_COL32(240, 218, 197, 255);
constexpr ImU32 Cream = IM_COL32(255, 235, 213, 255);
constexpr ImU32 Mauve = IM_COL32(205, 165, 157, 255);
constexpr ImU32 Rose = IM_COL32(235, 119, 136, 255);
constexpr ImU32 Coral = IM_COL32(236, 78, 107, 255);
constexpr ImU32 Wine = IM_COL32(145, 51, 73, 255);
constexpr ImU32 Lime = IM_COL32(210, 223, 131, 255);

struct Rect {
    float x, y, w, h;
    Rect Inset(float n) const { return {x + n, y + n, w - n * 2, h - n * 2}; }
    Rect Shift(float dx, float dy) const { return {x + dx, y + dy, w, h}; }
};

struct Fonts {
    ImFont* body = nullptr;
    ImFont* bold = nullptr;
    ImFont* mono = nullptr;
    ImVec2 mascotLow{}, mascotHigh{};
    bool hasMascot = false;
};

struct Canvas {
    ImDrawList* draw;
    ImVec2 origin;
    float scale;
    const Fonts& fonts;
    float opacity = 1.f;

    ImU32 Tint(ImU32 color) const {
        const auto alpha = static_cast<ImU32>((color >> IM_COL32_A_SHIFT) * opacity + .5f);
        return (color & ~IM_COL32_A_MASK) | (alpha << IM_COL32_A_SHIFT);
    }
    ImVec2 Point(float x, float y) const { return {origin.x + x * scale, origin.y + y * scale}; }
    ImVec2 Size(float w, float h) const { return {w * scale, h * scale}; }
    void Fill(Rect r, ImU32 color, float radius = 0) const {
        draw->AddRectFilled(Point(r.x, r.y), Point(r.x + r.w, r.y + r.h), Tint(color), radius * scale);
    }
    void Border(Rect r, ImU32 color, float weight = 1, float radius = 0) const {
        draw->AddRect(Point(r.x, r.y), Point(r.x + r.w, r.y + r.h), Tint(color), radius * scale, 0, weight * scale);
    }
    void Line(float x, float y, float toX, float toY, ImU32 color, float weight = 1) const {
        draw->AddLine(Point(x, y), Point(toX, toY), Tint(color), weight * scale);
    }
    void Circle(float x, float y, float radius, ImU32 color, float weight = 1) const {
        draw->AddCircle(Point(x, y), radius * scale, Tint(color), 16, weight * scale);
    }
    void Dot(float x, float y, float radius, ImU32 color) const {
        draw->AddCircleFilled(Point(x, y), radius * scale, Tint(color), 12);
    }
    void Path(std::initializer_list<ImVec2> points, ImU32 color, float weight = 1, bool close = false) const {
        for (const auto& point : points) draw->PathLineTo(Point(point.x, point.y));
        draw->PathStroke(Tint(color), close ? ImDrawFlags_Closed : ImDrawFlags_None, weight * scale);
    }
    void Clip(Rect r) const {
        draw->PushClipRect(Point(r.x, r.y), Point(r.x + r.w, r.y + r.h), true);
    }
    void Text(float x, float y, float size, const char* text, ImU32 color, ImFont* font) const {
        draw->AddText(font, size * scale, Point(x, y), Tint(color), text);
    }
    float TextWidth(float size, const char* text, ImFont* font) const {
        return font->CalcTextSizeA(size, 10000.f, 0.f, text).x;
    }
    void Center(Rect r, float size, const char* text, ImU32 color, ImFont* font) const {
        Text(r.x + (r.w - TextWidth(size, text, font)) * .5f, r.y + (r.h - size) * .5f,
             size, text, color, font);
    }
};

inline ImU32 Alpha(ImU32 color, unsigned alpha) { return (color & ~IM_COL32_A_MASK) | (alpha << IM_COL32_A_SHIFT); }

inline uint32_t Hash(uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    return value;
}

inline void Speckle(const Canvas& c, Rect r, uint32_t seed, ImU32 color, int count, float size = 1) {
    for (int i = 0; i < count; ++i) {
        const auto pick = Hash(seed + i);
        c.Fill({r.x + (pick & 1023u) * r.w / 1024.f, r.y + ((pick >> 10) & 1023u) * r.h / 1024.f,
                size + ((pick >> 22) & 3u), size}, color);
    }
}

inline void TornEdge(const Canvas& c, Rect r, ImU32 fill, ImU32 border, uint32_t seed, float tear) {
    std::array<ImVec2, 21> top{}, bottom{};
    for (size_t i = 0; i < top.size(); ++i) {
        const auto pick = Hash(seed + static_cast<uint32_t>(i));
        const float x = r.x + r.w * i / (top.size() - 1);
        top[i] = c.Point(x, r.y + (pick & 7u) * tear / 7);
        bottom[i] = c.Point(x, r.y + r.h - ((pick >> 5) & 7u) * tear / 7);
    }
    for (size_t i = 1; i < top.size(); ++i) {
        c.draw->AddQuadFilled(top[i - 1], top[i], bottom[i], bottom[i - 1], c.Tint(fill));
    }
    if (border) {
        c.draw->AddPolyline(top.data(), top.size(), c.Tint(border), ImDrawFlags_None, c.scale * 1.8f);
        c.draw->AddPolyline(bottom.data(), bottom.size(), c.Tint(border), ImDrawFlags_None, c.scale * 1.8f);
        c.draw->AddLine(top.front(), bottom.front(), c.Tint(border), c.scale * 1.8f);
        c.draw->AddLine(top.back(), bottom.back(), c.Tint(border), c.scale * 1.8f);
    }
}

inline void Page(const Canvas& c, Rect r, uint32_t seed, int grain) {
    const ImDrawListFlags flags = c.draw->Flags;
    c.draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    TornEdge(c, {r.x - 6, r.y + 7, r.w + 11, r.h + 9}, Plum, 0, seed + 6, 16);
    TornEdge(c, r.Shift(3, 5), Mauve, Ink, seed + 2, 10);
    TornEdge(c, r, Paper, Ink, seed, 9);
    c.draw->Flags = flags;
    if (grain > 0) {
        Speckle(c, r.Inset(11), seed, Alpha(Wine, 32), grain);
        Speckle(c, r.Inset(13), seed + 99, Cream, grain / 3);
    }
    c.Path({{r.x + 10, r.y + r.h - 20}, {r.x + r.w * .31f, r.y + r.h - 17},
            {r.x + r.w * .39f, r.y + r.h - 24}, {r.x + r.w * .67f, r.y + r.h - 21}},
           Alpha(Wine, 50));
}

inline void LabelTape(const Canvas& c, Rect r, ImU32 fill, ImU32 edge, uint32_t seed) {
    const ImDrawListFlags flags = c.draw->Flags;
    c.draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    TornEdge(c, r.Shift(2, 3), Ink, 0, seed, 5);
    TornEdge(c, r, fill, edge, seed, 5);
    c.draw->Flags = flags;
    Speckle(c, r.Inset(6), seed + 7, Alpha(edge, 80), static_cast<int>(r.w / 7), 1);
}

inline void Diamond(const Canvas& c, float x, float y, float size, ImU32 color) {
    c.draw->AddQuadFilled(c.Point(x, y - size), c.Point(x + size * .55f, y),
                          c.Point(x, y + size), c.Point(x - size * .55f, y), c.Tint(color));
}

inline void Skyline(const Canvas& c, Rect r) {
    c.Clip(r);
    const float moonX = r.x + r.w * .62f;
    const float moonY = r.y + r.h * .39f;
    const float radius = r.h * .35f;
    for (int i = 0; i < 32; ++i) {
        const uint32_t pick = Hash(0x756c21u + i);
        const float x = r.x + (pick & 255u) * r.w / 256;
        const float y = r.y + 5 + ((pick >> 8) & 63u) * r.h / 128;
        if (i % 5 == 0) Diamond(c, x, y, 4, Paper);
        else c.Fill({x, y, 2, 2}, Alpha(Mauve, 196));
    }
    for (int y = -15; y <= 15; ++y) {
        for (int x = -15; x <= 15; ++x) {
            const int distance = x * x + y * y;
            if (distance > 225) continue;
            const auto pick = Hash(static_cast<uint32_t>((x + 15) * 19 + (y + 15) * 171));
            const bool crater = (x + 6) * (x + 6) + (y + 4) * (y + 4) < 32 ||
                                (x - 4) * (x - 4) + (y - 6) * (y - 6) < 24 ||
                                (x - 2) * (x - 2) + (y + 9) * (y + 9) < 11;
            const float cell = radius / 15.f;
            c.Fill({moonX + x * cell, moonY + y * cell, cell + .07f, cell + .07f},
                   distance > 191 || (crater && pick % 6 > 0) ? Violet : (pick % 11 ? Paper : Mauve));
        }
    }
    const float base = r.y + r.h - 17;
    for (int layer = 0; layer < 2; ++layer) {
        for (int i = 0; i < 34; ++i) {
            const uint32_t pick = Hash(58 + i + layer * 129);
            const float unit = r.w / 34;
            const float x = r.x + i * unit;
            const float fromBase = 4 + (pick % (layer == 0 ? 31u : 25u));
            const float y = base - fromBase + 8 * layer + 5 * std::abs(17 - i) / 8;
            c.Fill({x, y, unit + 2, base + 10 - y}, layer == 0 ? Violet : Plum);
            if (pick % 4 == 0) {
                c.Fill({x + 2, y - 6, unit - 5, 7}, layer == 0 ? Violet : Plum);
                c.Fill({x + unit * .55f, y - 10, 2, 5}, layer == 0 ? Violet : Plum);
            }
            if (layer == 1 && pick % 3 == 0) c.Fill({x + 3, y + 4, 2, 3}, Mauve);
        }
    }
    Speckle(c, {r.x, base + 8, r.w, 8}, 117, Alpha(Violet, 110), 70);
    c.draw->PopClipRect();
}

inline void Mascot(const Canvas& c, Rect r) {
    if (!c.fonts.hasMascot) return;
    c.draw->AddImage(ImGui::GetIO().Fonts->TexID, c.Point(r.x, r.y), c.Point(r.x + r.w, r.y + r.h),
                     c.fonts.mascotLow, c.fonts.mascotHigh, c.Tint(IM_COL32_WHITE));
}

enum class Icon { Aim, Eye, Layers, Rocket, Sliders, Gear, Shot, Lock, Box, Wave, Person,
                  Folder, Disk, Upload, Download, Plus, Expand, Bars, Clock, Chevron, Check };

inline void DrawIcon(const Canvas& c, Icon icon, float x, float y, float size, ImU32 color) {
    const Canvas glyph{c.draw, c.Point(x, y), c.scale * size / 24, c.fonts, c.opacity};
    const auto path = [&](std::initializer_list<ImVec2> points, bool closed = false) {
        glyph.Path(points, color, 1.65f, closed);
    };
    switch (icon) {
        case Icon::Aim:
            glyph.Circle(12, 12, 8, color, 1.6f);
            path({{12,1},{12,8}}); path({{12,16},{12,23}}); path({{1,12},{8,12}}); path({{16,12},{23,12}});
            break;
        case Icon::Eye:
            path({{1,12},{6,7},{10,5},{14,5},{18,7},{23,12},{18,17},{14,19},{10,19},{6,17}}, true);
            glyph.Circle(12, 12, 3.4f, color, 1.6f);
            break;
        case Icon::Layers:
            path({{2,8},{12,2},{22,8},{12,14}}, true);
            path({{2,12},{12,18},{22,12}}); path({{2,16},{12,22},{22,16}});
            break;
        case Icon::Rocket:
            path({{6,14},{9,6},{16,2},{22,2},{22,8},{18,15},{10,18}}, true);
            path({{7,11},{2,13},{2,17},{6,17},{7,22},{11,21},{13,17}});
            glyph.Circle(16, 8, 2.4f, color, 1.5f);
            path({{5,20},{2,23}});
            break;
        case Icon::Sliders:
            path({{2,6},{10,6}}); path({{14,6},{22,6}});
            path({{2,17},{6,17}}); path({{10,17},{22,17}});
            glyph.Circle(12, 6, 2.4f, color, 1.55f); glyph.Circle(8, 17, 2.4f, color, 1.55f);
            break;
        case Icon::Gear:
            path({{3,8},{6,6},{7,2},{11,2},{13,5},{16,5},{20,4},{22,8},{20,11},{20,14},
                  {22,16},{20,20},{16,19},{13,20},{12,23},{8,22},{7,18},{4,17},{1,17},{1,13},{4,12}}, true);
            glyph.Circle(12, 12, 4, color, 1.6f);
            break;
        case Icon::Shot:
            path({{2,20},{4,14},{14,4},{20,2},{22,4},{20,10},{10,20},{4,22}}, true);
            path({{7,12},{12,17}}); path({{10,9},{15,14}});
            break;
        case Icon::Lock:
            glyph.Border({4, 10, 16, 12}, color, 1.6f, 2);
            path({{7,10},{7,5},{9,2},{15,2},{17,5},{17,10}});
            glyph.Dot(12, 15, 1.25f, color); path({{12,16},{12,19}});
            break;
        case Icon::Box:
        case Icon::Expand:
            path({{3,8},{3,3},{8,3}}); path({{16,3},{21,3},{21,8}});
            path({{21,16},{21,21},{16,21}}); path({{8,21},{3,21},{3,16}});
            if (icon == Icon::Expand) path({{8,16},{16,8}});
            break;
        case Icon::Wave:
            path({{1,10},{6,5},{11,10},{16,10},{22,4}});
            path({{1,19},{6,14},{11,19},{16,19},{22,13}});
            break;
        case Icon::Person:
            glyph.Circle(12, 6, 4.5f, color, 1.6f);
            path({{3,22},{4,16},{8,13},{16,13},{20,16},{21,22}}, true);
            break;
        case Icon::Folder:
            path({{2,6},{8,6},{10,9},{22,9},{21,21},{2,21}}, true);
            break;
        case Icon::Disk:
            path({{3,2},{18,2},{22,6},{22,22},{3,22}}, true);
            path({{7,2},{7,10},{17,10},{17,2}}); path({{7,22},{7,15},{18,15},{18,22}});
            break;
        case Icon::Upload:
        case Icon::Download:
            path({{3,16},{3,21},{21,21},{21,16}});
            path({{12,2},{12,17}});
            if (icon == Icon::Upload) path({{6,8},{12,2},{18,8}});
            else path({{6,11},{12,17},{18,11}});
            break;
        case Icon::Plus:
            path({{12,3},{12,21}}); path({{3,12},{21,12}});
            break;
        case Icon::Bars:
            glyph.Fill({2,16,4,6},color); glyph.Fill({8,12,4,10},color);
            glyph.Fill({14,8,4,14},color); glyph.Fill({20,2,3,20},color);
            break;
        case Icon::Clock:
            glyph.Circle(12,12,10,color,1.7f); path({{12,5},{12,12},{17,12}});
            break;
        case Icon::Chevron:
            path({{8,5},{15,12},{8,19}});
            break;
        case Icon::Check:
            path({{3,12},{9,18},{21,5}});
            break;
    }
}
}

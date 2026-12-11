#pragma once

#include "CrosshairStyle.h"
#include "../ImGui/imgui.h"
#include <algorithm>
#include <cmath>

namespace crosshair {

inline void DrawShape(ImDrawList* draw, const ImVec2& center, Appearance style) {
    if (!draw) return;
    Normalize(style);
    const auto color = ImGui::GetColorU32(ImVec4(style.color[0], style.color[1], style.color[2], style.opacity));
    const auto outline = ImGui::GetColorU32(ImVec4(0, 0, 0, style.opacity));
    const auto dot = [&](float radius) {
        if (style.outline > 0) draw->AddCircleFilled(center, radius + style.outline, outline, 32);
        draw->AddCircleFilled(center, radius, color, 32);
    };
    if (style.shape == Shape::Dot) {
        dot(style.radius);
        return;
    }
    const auto line = [&](ImVec2 start, ImVec2 end) {
        if (style.outline > 0) draw->AddLine(start, end, outline, style.thickness + style.outline * 2);
        draw->AddLine(start, end, color, style.thickness);
    };
    if (style.shape == Shape::Circle || style.shape == Shape::CircleCross) {
        if (style.outline > 0)
            draw->AddCircle(center, style.radius, outline, 48, style.thickness + style.outline * 2);
        draw->AddCircle(center, style.radius, color, 48, style.thickness);
    }
    if (style.shape != Shape::Circle) {
        const float inner = style.gap + style.thickness * .5f;
        const float outer = inner + style.radius;
        line({center.x - outer, center.y}, {center.x - inner, center.y});
        line({center.x + inner, center.y}, {center.x + outer, center.y});
        line({center.x, center.y + inner}, {center.x, center.y + outer});
        if (style.shape != Shape::TShape)
            line({center.x, center.y - outer}, {center.x, center.y - inner});
    }
    if (style.centerDot) dot(std::max(1.0f, style.thickness * .5f));
}

inline void Draw(ImDrawList* draw, float width, float height) {
    if (!draw || !enabled || !std::isfinite(width) ||
        !std::isfinite(height) || width <= 0.0f || height <= 0.0f)
        return;

    auto style = appearance;
    Normalize(style);
    const ImVec2 center(width * 0.5f + style.offsetX, height * 0.5f + style.offsetY);
    DrawShape(draw, center, style);
}

}

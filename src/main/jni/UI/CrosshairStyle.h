#pragma once

#include <cmath>

namespace crosshair {
enum class Shape { Dot, Cross, Circle, CircleCross, TShape };

struct Appearance {
    float radius = 3.0f;
    float outline = 1.0f;
    float opacity = 1.0f;
    float color[3] = {1.0f, 1.0f, 1.0f};
    Shape shape = Shape::Dot;
    float gap = 3.0f;
    float thickness = 2.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    bool centerDot = false;
};

inline Appearance appearance{};
inline bool enabled = false;

inline float ClampFinite(float value, float lower, float upper, float fallback) noexcept {
    if (!std::isfinite(value)) return fallback;
    if (value < lower) return lower;
    if (value > upper) return upper;
    return value;
}

inline void Normalize(Appearance& value) noexcept {
    if (value.shape < Shape::Dot || value.shape > Shape::TShape) value.shape = Shape::Dot;
    value.radius = ClampFinite(value.radius, 1.0f, value.shape == Shape::Dot ? 12.0f : 32.0f, 3.0f);
    value.outline = ClampFinite(value.outline, 0.0f, 5.0f, 1.0f);
    value.opacity = ClampFinite(value.opacity, 0.1f, 1.0f, 1.0f);
    value.gap = ClampFinite(value.gap, 0.0f, 24.0f, 3.0f);
    value.thickness = ClampFinite(value.thickness, 1.0f, 8.0f, 2.0f);
    value.offsetX = ClampFinite(value.offsetX, -100.0f, 100.0f, 0.0f);
    value.offsetY = ClampFinite(value.offsetY, -100.0f, 100.0f, 0.0f);
    for (float& channel : value.color)
        channel = ClampFinite(channel, 0.0f, 1.0f, 1.0f);
}

}

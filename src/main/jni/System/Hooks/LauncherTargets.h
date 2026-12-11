#pragma once
#include <cmath>
#include <cstdint>
#include <limits>

namespace launcher_tracking {
struct Point3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

enum class TrackingTargets : std::uint8_t { Players = 1, Vehicles = 2, Both = 3 };
inline bool IncludesTarget(TrackingTargets selected, TrackingTargets kind) noexcept {
    return (static_cast<unsigned>(selected) & static_cast<unsigned>(kind)) != 0;
}
inline double ProjectedTargetDistance(Point3 point, Point3 center, float radius) noexcept {
    const double invalid = std::numeric_limits<double>::infinity();
    if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z) ||
        !std::isfinite(center.x) || !std::isfinite(center.y) || !std::isfinite(center.z) ||
        !std::isfinite(radius) || radius < 0 || point.z <= 0) return invalid;
    const double dx = double(point.x) - center.x, dy = double(point.y) - center.y;
    const double distance = dx * dx + dy * dy;
    return radius != 0 && distance > double(radius) * radius ? invalid : distance;
}
}

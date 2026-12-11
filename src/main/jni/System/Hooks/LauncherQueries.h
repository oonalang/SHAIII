#pragma once
#include "LauncherTargets.h"
#include <cstdint>

namespace launcher_tracking {
struct AutoTrackContext {
    std::uintptr_t base, match, pawn;
    float fov;
    TrackingTargets targets;
    std::uint64_t nowMillis;
};
std::uintptr_t NativeAutoTrackPawn(std::uintptr_t base) noexcept;
std::uintptr_t NativeAutoTrackTarget(const AutoTrackContext& context) noexcept;
std::uintptr_t NativeLauncherTargetInFov(std::uintptr_t base,std::uintptr_t match,
    std::uintptr_t pawn,float fov,TrackingTargets targets) noexcept;
bool NativeLauncherTargetEligible(std::uintptr_t base,std::uintptr_t match,std::uintptr_t pawn,
    std::uintptr_t target,float fov,TrackingTargets targets) noexcept;
bool NativeLauncherTargetPoint(std::uintptr_t base,std::uintptr_t match,
    std::uintptr_t target,Point3& point) noexcept;
}

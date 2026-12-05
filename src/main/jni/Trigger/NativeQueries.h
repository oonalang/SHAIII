#pragma once

#include "TriggerRuntime.h"
#include "TargetFov.h"
#include <cstdint>

namespace PhantomTrigger {
struct AutoTrackContext {
    std::uintptr_t base, match, pawn;
    float fov;
    TrackingTargets targets;
    std::uint64_t nowMillis;
};
std::uintptr_t NativeAutoTrackPawn(std::uintptr_t base) noexcept;
std::uintptr_t NativeAutoTrackTarget(const AutoTrackContext& context) noexcept;



bool NativeEnemyAlive(std::uintptr_t match, std::uintptr_t target) noexcept;
bool NativePawnPoint(std::uintptr_t base, std::uintptr_t pawn, Point3& point) noexcept;
std::uintptr_t NativeEnemyInFov(std::uintptr_t base, std::uintptr_t match,
                              std::uintptr_t pawn, float fov) noexcept;
std::uintptr_t NativeLauncherTargetInFov(std::uintptr_t base, std::uintptr_t match,
    std::uintptr_t pawn, float fov, TrackingTargets targets) noexcept;
bool NativeLauncherTargetEligible(std::uintptr_t base, std::uintptr_t match, std::uintptr_t pawn,
    std::uintptr_t target, float fov, TrackingTargets targets) noexcept;
bool NativeLauncherTargetPoint(std::uintptr_t base, std::uintptr_t match,
    std::uintptr_t target, Point3& point) noexcept;



}

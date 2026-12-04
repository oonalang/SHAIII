#pragma once
#include "../../Trigger/TriggerRuntime.h"
#include "../../Trigger/TargetFov.h"
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace launcher_tracking {
using Address = std::uintptr_t;
using Point = PhantomTrigger::Point3;
using Targets = PhantomTrigger::TrackingTargets;
struct Options { bool enabled; float fov; Targets targets; };
enum class Status { Waiting, Ready, Unsupported, HookFailed };
struct Queries {
    Address (*localPawn)();
    Address (*selectTarget)();
    bool (*eligible)(Address);
    bool (*position)(Address, Point&);
};
inline std::atomic<std::uint64_t> requested{0};
inline std::atomic<bool> available{false};
inline std::atomic<Status> status{Status::Waiting};
inline Targets NormalizeTargets(Targets targets) noexcept {
    const auto value = static_cast<unsigned>(targets);
    return value >= 1 && value <= 3 ? targets : Targets::Both;
}
inline void Publish(bool enabled, float fov, Targets targets = Targets::Players) noexcept {
    if (!std::isfinite(fov) || fov < 0) fov = 0;
    std::uint32_t bits = 0;
    std::memcpy(&bits, &fov, sizeof(bits));
    requested.store(bits | (static_cast<std::uint64_t>(enabled) << 32) |
        (static_cast<std::uint64_t>(NormalizeTargets(targets)) << 33), std::memory_order_release);
}
inline Options Read() noexcept {
    const auto packed = requested.load(std::memory_order_acquire);
    const auto bits = static_cast<std::uint32_t>(packed);
    float fov = 0;
    std::memcpy(&fov, &bits, sizeof(fov));
    return {((packed >> 32) & 1) != 0, fov, NormalizeTargets(static_cast<Targets>((packed >> 33) & 3))};
}
inline const char* StatusText() noexcept {
    switch (status.load()) {
        case Status::Ready: return "Auto Track ready";
        case Status::Unsupported: return "Auto Track requires a compatible game build";
        case Status::HookFailed: return "Auto Track could not start";
        default: return "Waiting for Auto Track runtime";
    }
}
void Configure(Queries queries);
bool Install(Address base);
}

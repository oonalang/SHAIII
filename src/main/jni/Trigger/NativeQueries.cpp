#include "NativeQueries.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace PhantomTrigger {
namespace {
using Address = std::uintptr_t;
using Object = void*;
using Method = const void*;


template<class Function>
Function Bind(Address base, Address rva) noexcept {
    return reinterpret_cast<Function>(base + rva);
}

template<class Value>
Value Read(Address object, std::size_t offset) noexcept {
    Value value{};
    if (object && offset <= std::numeric_limits<Address>::max() - object &&
        sizeof(value) <= std::numeric_limits<Address>::max() - object - offset)
        std::memcpy(&value, reinterpret_cast<const void*>(object + offset), sizeof(value));
    return value;
}

struct NativeCamera {
    Address base;
    Object object;
    explicit NativeCamera(Address library) noexcept : base(library),
        object(base ? Bind<Object(*)(Object, Method)>(base,0x52D5CDC)(nullptr,nullptr) : nullptr) {}
    bool IsValid() const noexcept { return object != nullptr; }
    Point3 ScreenPoint(Point3 center) const noexcept {
        return Bind<Point3(*)(Object, Point3, Method)>(base,0x52D5AC8)(object,center,nullptr);
    }
};

constexpr std::size_t MaximumPawnCount = 512;

bool Finite(const Point3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}



bool Alive(Address pawn) noexcept {
    const auto info = Read<Address>(pawn, 0x78);
    const float health = Read<float>(info, 0x34);
    return info && Read<unsigned char>(pawn, 0x550) != 0 && std::isfinite(health) && health > 0;
}

struct ObjectList {
    Address items = 0;
    int count = 0;
    Address At(int index) const noexcept {
        return Read<Address>(items, 0x20 + static_cast<std::size_t>(index) * sizeof(Address));
    }
    bool Contains(Address object) const noexcept {
        if (!object) return false;
        for (int i = 0; i < count; ++i) if (At(i) == object) return true;
        return false;
    }
};
ObjectList Objects(Address list, std::size_t maximum = MaximumPawnCount) noexcept {
    if (!list) return {};
    const int count = Read<int>(list, 0x18);
    const Address items = Read<Address>(list, 0x10);
    if (count <= 0 || static_cast<std::size_t>(count) > maximum || !items) return {};
    const auto capacity = Read<std::uint64_t>(items, 0x18);
    if (capacity < static_cast<std::uint64_t>(count) || capacity > 4096) return {};
    return {items, count};
}
bool EnemyMember(Address match, Address pawn) noexcept {
    return match && Objects(Read<Address>(match, 0x178)).Contains(pawn);
}
ObjectList Vehicles(Address match) noexcept {
    return Objects(Read<Address>(match, 0x1A0), 4096);
}
bool VehicleEligible(Address base, Address match, Address pawn, Address vehicle) noexcept {
    if (!vehicle || vehicle == Read<Address>(pawn, 0x348) || vehicle == Read<Address>(pawn, 0x340) ||
        vehicle == Read<Address>(pawn, 0x350) ||
        !Bind<bool(*)(Object, Method)>(base, 0x670D614)(reinterpret_cast<Object>(vehicle), nullptr)) return false;
    const auto info = Read<Address>(vehicle, 0x78);
    const auto playerInfo = Read<Address>(pawn, 0x78);
    const auto camp = Read<int>(info, 0x58), playerCamp = Read<int>(playerInfo, 0x58);
    if (!info || !playerInfo || (camp > 0 && camp == playerCamp)) return false;
    const auto seats = Read<Address>(vehicle, 0x2E0);
    if (!seats) return true;
    const auto count = Read<std::uint64_t>(seats, 0x18);
    if (count > 4096) return false;
    const auto friends = Objects(Read<Address>(match, 0x170));
    for (std::uint64_t i = 0; i < count; ++i) {
        const auto seat = Read<Address>(seats, 0x20 + i * sizeof(Address));
        const auto rider = Read<Address>(seat, 0x30), remote = Read<Address>(seat, 0x58);
        if (rider == pawn || remote == pawn || friends.Contains(rider) || friends.Contains(remote)) return false;
    }
    return true;
}


}

bool NativeEnemyAlive(Address match, Address target) noexcept {
    return EnemyMember(match, target) && Alive(target);
}

bool NativePawnPoint(Address base, Address pawn, Point3& point) noexcept {
    point = {};
    const auto bone = Read<Address>(pawn, 0x310);
    if (!base || !bone) return false;
    point = Bind<Point3(*)(Object, Method)>(base, 0x532DF40)(reinterpret_cast<Object>(bone), nullptr);
    return Finite(point);
}

Address NativeEnemyInFov(Address base, Address match, Address pawn, float fov) noexcept {
    return NativeLauncherTargetInFov(base, match, pawn, fov, TrackingTargets::Players);
}

bool NativeLauncherTargetPoint(Address base, Address match, Address target, Point3& point) noexcept {
    if (!base || !match || !target) return false;
    if (Vehicles(match).Contains(target)) {
        point = Bind<Point3(*)(Object, Method)>(base, 0x6700AF4)(reinterpret_cast<Object>(target), nullptr);
        return Finite(point);
    }
    return EnemyMember(match, target) && NativePawnPoint(base, target, point);
}

bool NativeLauncherTargetEligible(Address base, Address match, Address pawn, Address target,
                                 float fov, TrackingTargets targets) noexcept {
    if (!base || !match || !pawn || !target || target == pawn) return false;
    const bool vehicle = Vehicles(match).Contains(target);
    if (vehicle) {
        if (!IncludesTarget(targets, TrackingTargets::Vehicles) || !VehicleEligible(base, match, pawn, target)) return false;
    } else if (!IncludesTarget(targets, TrackingTargets::Players) || !NativeEnemyAlive(match, target)) return false;
    Point3 point{};
    if (!NativeLauncherTargetPoint(base, match, target, point)) return false;
    NativeCamera camera(base);
    if (!camera.IsValid()) return false;
    const auto center = camera.ScreenPoint({.5f, .5f, 0});
    const auto screen = Bind<Point3(*)(Object, Point3, Method)>(base, 0x52D5820)(camera.object, point, nullptr);
    return std::isfinite(ProjectedTargetDistance(screen, center, fov));
}

Address NativeAutoTrackPawn(Address base) noexcept {
    if (!base) return 0;
    const auto brPawn = Bind<Address(*)(Object, Method)>(base, 0x8016060)(nullptr, nullptr);
    return brPawn ? brPawn : Bind<Address(*)(Object, Method)>(base, 0x8012814)(nullptr, nullptr);
}

Address NativeAutoTrackTarget(const AutoTrackContext& context) noexcept {
    struct Cache {
        AutoTrackContext context{};
        Address target = 0;
        bool valid = false;
    };
    static thread_local Cache cache;
    const auto& previous = cache.context;
    const bool sameContext = cache.valid && context.base == previous.base && context.match == previous.match &&
        context.pawn == previous.pawn && context.fov == previous.fov && context.targets == previous.targets;
    const bool fresh = sameContext && context.nowMillis >= previous.nowMillis && context.nowMillis - previous.nowMillis < 16;
    if (fresh && (!cache.target || NativeLauncherTargetEligible(context.base, context.match, context.pawn,
            cache.target, context.fov, context.targets))) return cache.target;
    cache.context = context;
    cache.target = NativeLauncherTargetInFov(context.base, context.match, context.pawn, context.fov, context.targets);
    cache.valid = true;
    return cache.target;
}

Address NativeLauncherTargetInFov(Address base, Address match, Address pawn, float fov,
                                 TrackingTargets targets) noexcept {
    if (!base || !match || !pawn || !std::isfinite(fov) || fov < 0) return 0;
    NativeCamera camera(base);
    if (!camera.IsValid()) return 0;
    const auto center = camera.ScreenPoint({.5f, .5f, 0});
    if (!Finite(center)) return 0;
    Address closest = 0;
    double distance = std::numeric_limits<double>::infinity();
    const auto scan = [&](ObjectList list, bool vehicle) {
        for (int i = 0; i < list.count; ++i) {
            const auto target = list.At(i);
            Point3 point{};
            if (vehicle) {
                if (!VehicleEligible(base, match, pawn, target)) continue;
                point = Bind<Point3(*)(Object, Method)>(base, 0x6700AF4)(reinterpret_cast<Object>(target), nullptr);
            } else if (target == pawn || !Alive(target) || !NativePawnPoint(base, target, point)) continue;
            if (!Finite(point)) continue;
            const auto screen = Bind<Point3(*)(Object, Point3, Method)>(base, 0x52D5820)(camera.object, point, nullptr);
            const double offset = ProjectedTargetDistance(screen, center, fov);
            if (offset < distance) {
                closest = target;
                distance = offset;
            }
        }
    };
    if (IncludesTarget(targets, TrackingTargets::Players)) scan(Objects(Read<Address>(match, 0x178)), false);
    if (IncludesTarget(targets, TrackingTargets::Vehicles)) scan(Vehicles(match), true);
    return closest;
}

}

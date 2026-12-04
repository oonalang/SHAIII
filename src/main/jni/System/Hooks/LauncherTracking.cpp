#include "LauncherTracking.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Trigger/TriggerCompatibility.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <mutex>
#include <unordered_map>

namespace launcher_tracking {
namespace {
using Method = const void*;
using FindTarget = Address(*)(Address, Method);
using Update = void(*)(Address, float, Method);
using Destroy = void(*)(Address, Method);
using PhantomTrigger::NativeProfileDetail::CodeCheck;
constexpr CodeCheck profile[]{
    {"RPG target acquisition differs", 0xD562BE8, {0xff,0xc3,0x04,0xd1,0xef,0x3b,0x09,0x6d,0xed,0x33,0x0a,0x6d,0xeb,0x2b,0x0b,0x6d}},
    {"FHJ target acquisition differs", 0xC2DAAE0, {0xff,0xc3,0x01,0xd1,0xfe,0x67,0x03,0xa9,0xf8,0x5f,0x04,0xa9,0xf6,0x57,0x05,0xa9}},
    {"Waiting for RPG flight simulation", 0x8B5D5D4, {0x39,0x19,0xb9,0x6b,0x10,0xef,0xbb,0x8f,0x79,0x18,0x19,0x2f,0xd8,0x4c,0x9d,0x4b}},
    {"Waiting for RPG projectile lifetime", 0x6EBFCD0, {0xf1,0x19,0x19,0x2e,0x51,0xec,0x1a,0xe9,0x11,0x90,0x5a,0xe0,0x19,0x18,0x59,0xa0}},
    {"Launcher camera differs", 0x52D5CDC, {0xfe,0x0f,0x1f,0xf8,0x18,0xa7,0xae,0x97,0xfe,0x07,0x41,0xf8,0x00,0x00,0x1f,0xd6}},
    {"Launcher projection differs", 0x52D5820, {0xff,0xc3,0x00,0xd1,0xfe,0x4f,0x02,0xa9,0xf3,0x03,0x00,0xaa,0xe0,0x87,0x02,0x2d}},
    {"Launcher viewport differs", 0x52D5AC8, {0xff,0xc3,0x00,0xd1,0xfe,0x4f,0x02,0xa9,0xf3,0x03,0x00,0xaa,0xe0,0x87,0x02,0x2d}},
    {"Waiting for target transforms", 0x532DF40, {0x75,0x21,0x99,0x8e,0x31,0x19,0x99,0x4b,0x71,0xe3,0x2a,0x20,0xf9,0xda,0x9f,0x4b}},
    {"Waiting for vehicle centers", 0x6700AF4, {0x97,0x27,0x2c,0x8e,0xed,0x63,0x6c,0xe1,0xed,0x18,0x19,0xad,0xf9,0x1a,0x0d,0xb3}},
    {"Waiting for vehicle health", 0x670D614, {0x15,0xcf,0x5c,0x0d,0xfa,0x1a,0x06,0xb3,0xb2,0xd4,0x5c,0x0d,0xfb,0x1a,0x06,0xb3}},
    {"BR player lookup differs", 0x8016060, {0xfe,0x4f,0xbf,0xa9,0xd3,0xa4,0x03,0xb0,0x68,0xd6,0x50,0x39,0xe8,0x00,0x00,0x37}},
    {"Player lookup differs", 0x8012814, {0xfe,0x4f,0xbf,0xa9,0xf3,0xa4,0x03,0xb0,0x68,0xca,0x50,0x39,0xe8,0x00,0x00,0x37}},
    {"Match lookup differs", 0x801191C, {0xfe,0x4f,0xbf,0xa9,0xf3,0xa4,0x03,0xd0,0x68,0x5e,0x4f,0x39,0xe8,0x00,0x00,0x37}}
};
struct Record {
    Address owner, projectile, target;
    std::uint32_t created;
};
std::mutex installationMutex, recordsMutex;
Queries queries{};
Address verifiedBase = 0;
FindTarget originalRpg = nullptr, originalFhj = nullptr;
Update originalVelocity = nullptr;
Destroy originalDestroy = nullptr;
bool installed[4]{};
std::unordered_map<Address, Record> records;
Address previousOwner = 0;

template<class T> bool ReadField(Address object, std::size_t offset, T& result) noexcept {
    return object && offset <= std::numeric_limits<Address>::max() - object &&
        PhantomTrigger::CompatibilityDetail::ReadSelf(object + offset, &result, sizeof(result));
}
template<class T> T Field(Address object, std::size_t offset) noexcept {
    T result{};
    ReadField(object, offset, result);
    return result;
}
bool Enabled() noexcept {
    return available.load(std::memory_order_acquire) && Read().enabled &&
        license::Allows(license::Capability::Features);
}
Address Candidate() {
    const auto target = queries.selectTarget();
    return target && queries.eligible(target) ? target : 0;
}
Address Acquire(Address component, Method method, FindTarget original) {
    const auto fallback = original ? original(component, method) : 0;
    if (!Enabled() || !component) return fallback;
    const auto owner = queries.localPawn();
    if (!owner || Field<Address>(component, 0x28) != owner) return fallback;
    return Candidate();
}
Address RpgTarget(Address component, Method method) { return Acquire(component, method, originalRpg); }
Address FhjTarget(Address component, Method method) { return Acquire(component, method, originalFhj); }

bool Finite(Point value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
Point Steer(Point velocity, Point position, Point target, float dt) noexcept {
    if (!Finite(velocity) || !Finite(position) || !Finite(target) || !std::isfinite(dt) || dt <= 0)
        return velocity;
    const double speed = std::hypot(std::hypot(double(velocity.x), double(velocity.y)), double(velocity.z));
    const double dx = double(target.x) - position.x, dy = double(target.y) - position.y, dz = double(target.z) - position.z;
    const double distance = std::hypot(std::hypot(dx, dy), dz);
    if (speed < 1e-6 || distance < 1e-6) return velocity;
    const std::array<double, 3> forward{velocity.x / speed, velocity.y / speed, velocity.z / speed};
    const std::array<double, 3> direction{dx / distance, dy / distance, dz / distance};
    const double cosine = std::clamp(forward[0] * direction[0] + forward[1] * direction[1] + forward[2] * direction[2], -1.0, 1.0);
    const double angle = std::acos(cosine);
    const double step = std::min(angle, 3.141592653589793 * dt);
    if (angle < 1e-8) return velocity;
    std::array<double, 3> tangent{
        direction[0] - forward[0] * cosine, direction[1] - forward[1] * cosine, direction[2] - forward[2] * cosine
    };
    double length = std::hypot(std::hypot(tangent[0], tangent[1]), tangent[2]);
    if (length < 1e-8) {
        const std::array<double, 3> axis = std::fabs(forward[0]) < .9 ?
            std::array<double, 3>{1, 0, 0} : std::array<double, 3>{0, 1, 0};
        tangent = {forward[1] * axis[2] - forward[2] * axis[1],
                   forward[2] * axis[0] - forward[0] * axis[2],
                   forward[0] * axis[1] - forward[1] * axis[0]};
        length = std::hypot(std::hypot(tangent[0], tangent[1]), tangent[2]);
    }
    const double along = std::cos(step), across = std::sin(step) / length;
    const Point result{
        static_cast<float>(speed * (forward[0] * along + tangent[0] * across)),
        static_cast<float>(speed * (forward[1] * along + tangent[1] * across)),
        static_cast<float>(speed * (forward[2] * along + tangent[2] * across))
    };
    return Finite(result) ? result : velocity;
}
bool LauncherProjectile(Address projectile) noexcept {
    const auto klass = Field<Address>(projectile, 0);
    const auto name = Field<Address>(klass, 0x10);
    constexpr char expected[] = "WeaponProjectile_RPG";
    std::array<char, sizeof(expected)> actual{};
    return name && PhantomTrigger::CompatibilityDetail::ReadSelf(name, actual.data(), actual.size()) &&
        std::memcmp(actual.data(), expected, actual.size()) == 0;
}
Address FlightTarget(Address simulator, Address projectile, Address owner) {
    const auto created = Field<std::uint32_t>(projectile, 0x5C);
    Record previous{};
    {
        std::lock_guard<std::mutex> lock(recordsMutex);
        if (previousOwner != owner) { records.clear(); previousOwner = owner; }
        const auto found = records.find(simulator);
        if (found != records.end()) previous = found->second;
    }
    Address target = previous.owner == owner && previous.projectile == projectile && previous.created == created
        ? previous.target : 0;
    if (!target || !queries.eligible(target)) target = Candidate();
    std::lock_guard<std::mutex> lock(recordsMutex);
    if (target) records[simulator] = {owner, projectile, target, created};
    else records.erase(simulator);
    return target;
}
struct NativeTargetScope {
    Address simulator, target = 0, transform = 0;
    bool saved = false;
    explicit NativeTargetScope(Address object) : simulator(object) {
        saved = ReadField(simulator, 0xA8, target) && ReadField(simulator, 0xB8, transform);
        if (!saved) return;
        const Address empty = 0;
        std::memcpy(reinterpret_cast<void*>(simulator + 0xA8), &empty, sizeof(empty));
        std::memcpy(reinterpret_cast<void*>(simulator + 0xB8), &empty, sizeof(empty));
    }
    ~NativeTargetScope() {
        Address currentTarget = 0, currentTransform = 0;
        if (!saved || !ReadField(simulator, 0xA8, currentTarget) ||
            !ReadField(simulator, 0xB8, currentTransform) || currentTarget || currentTransform) return;
        std::memcpy(reinterpret_cast<void*>(simulator + 0xA8), &target, sizeof(target));
        std::memcpy(reinterpret_cast<void*>(simulator + 0xB8), &transform, sizeof(transform));
    }
};
void Velocity(Address simulator, float dt, Method method) {
    const auto projectile = Enabled() ? Field<Address>(simulator, 0x88) : 0;
    const auto owner = projectile ? queries.localPawn() : 0;
    const bool controlled = projectile && owner && Field<Address>(projectile, 0xB8) == owner &&
        Field<bool>(simulator, 0x98) && !Field<bool>(projectile, 0xA1) &&
        !Field<bool>(projectile, 0x18D) && LauncherProjectile(projectile);
    if (controlled) {
        NativeTargetScope scope(simulator);
        if (originalVelocity) originalVelocity(simulator, dt, method);
    } else if (originalVelocity) originalVelocity(simulator, dt, method);
    if (!simulator) return;
    if (!controlled || !Enabled()) {
        std::lock_guard<std::mutex> lock(recordsMutex);
        records.erase(simulator);
        return;
    }
    if (queries.localPawn() != owner || Field<Address>(projectile, 0xB8) != owner ||
        Field<bool>(projectile, 0xA1) || Field<bool>(projectile, 0x18D)) return;
    const auto target = FlightTarget(simulator, projectile, owner);
    Point destination{};
    if (!target || !queries.position(target, destination)) return;
    Point velocity{}, position{};
    if (!ReadField(simulator, 0x24, velocity) || !ReadField(simulator, 0x18, position)) return;
    const auto steered = Steer(velocity, position, destination, dt);
    if (std::memcmp(&steered, &velocity, sizeof(velocity)) != 0)
        std::memcpy(reinterpret_cast<void*>(simulator + 0x24), &steered, sizeof(steered));
}
void ProjectileDestroyed(Address projectile, Method method) {
    const auto simulator = Field<Address>(projectile, 0xD8);
    {
        std::lock_guard<std::mutex> lock(recordsMutex);
        const auto found = records.find(simulator);
        if (found != records.end() && found->second.projectile == projectile) records.erase(found);
    }
    if (originalDestroy) originalDestroy(projectile, method);
}
}
void Configure(Queries callbacks) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if (!available.load()) queries = callbacks;
}
bool Install(Address base) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if (available.load(std::memory_order_acquire)) return base == verifiedBase;
    if (!base || !queries.localPawn || !queries.selectTarget || !queries.eligible || !queries.position ||
        (verifiedBase && verifiedBase != base)) return false;
    if (!verifiedBase) {
        const char* failure = nullptr;
        if (!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base, profile, std::size(profile), failure)) {
            const bool unsupported = failure && (std::strcmp(failure, "Unsupported game library build ID") == 0 ||
                std::any_of(std::begin(profile), std::end(profile), [&](const CodeCheck& entry) { return failure == entry.failure; }));
            status.store(unsupported ? Status::Unsupported : Status::Waiting);
            return false;
        }
        verifiedBase = base;
    }
    const auto install = [base](int index, Address rva, void* replacement, auto& original) {
        if (installed[index]) return true;
        installed[index] = DobbyHook(reinterpret_cast<void*>(base + rva), replacement,
            reinterpret_cast<void**>(&original)) == 0 && original;
        return installed[index];
    };
    const bool rpg = install(0, 0xD562BE8, reinterpret_cast<void*>(RpgTarget), originalRpg);
    const bool fhj = install(1, 0xC2DAAE0, reinterpret_cast<void*>(FhjTarget), originalFhj);
    const bool flight = install(2, 0x8B5D5D4, reinterpret_cast<void*>(Velocity), originalVelocity);
    const bool destroy = install(3, 0x6EBFCD0, reinterpret_cast<void*>(ProjectileDestroyed), originalDestroy);
    const bool ready = rpg && fhj && flight && destroy;
    available.store(ready, std::memory_order_release);
    status.store(ready ? Status::Ready : Status::HookFailed);
    return ready;
}
}

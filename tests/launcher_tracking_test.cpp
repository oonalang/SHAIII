#include "../src/main/jni/System/Hooks/LauncherTracking.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "../src/main/jni/Trigger/TriggerCompatibility.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <sys/mman.h>
#include <unistd.h>

using launcher_tracking::Address;
using launcher_tracking::Point;
using Method = const void*;
constexpr Address base = 0x100000;
static std::vector<std::pair<Address, std::size_t>> readable;
static std::unordered_map<Address, void*> hooks;
static std::unordered_set<Address> enemies{100, 200, 500};
static std::unordered_map<Address, Point> positions{{100, {0, 10, 0}}, {200, {0, -10, 0}}, {500, {0, 80, 0}}};
static Address owner = 0x1000, candidate = 100, fallback = 300;
static bool profileReady = false;
static int hookCalls = 0, findCalls = 0, velocityCalls = 0, destroyCalls = 0, selections = 0;
static Address failHook = 0x8B5D5D4;
static Method lastMethod = nullptr;
static Address originalTarget = 0;
static bool nativeHoming = false;
static Address LocalPawn() { return owner; }
static Address SelectTarget() { ++selections; return candidate; }
static bool Eligible(Address target) {
    if (!enemies.count(target)) return false;
    const auto options = launcher_tracking::Read();
    const auto kind = target == 500 ? launcher_tracking::Targets::Vehicles : launcher_tracking::Targets::Players;
    if (!PhantomTrigger::IncludesTarget(options.targets, kind)) return false;
    const auto position = positions.at(target);
    return std::isfinite(PhantomTrigger::ProjectedTargetDistance({position.x, position.y, 1}, {}, options.fov));
}
static bool Position(Address target, Point& point) { point = positions.at(target); return true; }
static Address OriginalFind(Address, Method method) { ++findCalls; lastMethod = method; return fallback; }
static void OriginalVelocity(Address simulator, float, Method method) {
    ++velocityCalls;
    lastMethod = method;
    originalTarget = 0;
    if (!simulator) return;
    PhantomTrigger::CompatibilityDetail::ReadSelf(simulator + 0xA8, &originalTarget, sizeof(originalTarget));
    if (nativeHoming && originalTarget) {
        const Point velocity{0, 10, 0};
        std::memcpy(reinterpret_cast<void*>(simulator + 0x24), &velocity, sizeof(velocity));
    }
}
static void OriginalDestroy(Address, Method method) { ++destroyCalls; lastMethod = method; }

namespace PhantomTrigger::NativeProfileDetail {
bool ValidateEntrypoints(std::uintptr_t, const CodeCheck*, std::size_t, const char*& failure) noexcept {
    failure = profileReady ? nullptr : "Waiting for decoded RPG projectile velocity";
    return profileReady;
}
}
namespace PhantomTrigger::CompatibilityDetail {
bool ReadSelf(std::uintptr_t address, void* output, std::size_t size) noexcept {
    for (const auto& range : readable) {
        if (address >= range.first && address - range.first <= range.second &&
            size <= range.second - (address - range.first)) {
            std::memcpy(output, reinterpret_cast<void*>(address), size);
            return true;
        }
    }
    return false;
}
}
extern "C" int DobbyHook(void* address, void* replacement, void** original) {
    ++hookCalls;
    const auto rva = reinterpret_cast<Address>(address) - base;
    switch (rva) {
        case 0xD562BE8: case 0xC2DAAE0: *original = reinterpret_cast<void*>(OriginalFind); break;
        case 0x8B5D5D4: *original = reinterpret_cast<void*>(OriginalVelocity); break;
        case 0x6EBFCD0: *original = reinterpret_cast<void*>(OriginalDestroy); break;
        default: assert(false);
    }
    if (rva == failHook) return -1;
    hooks[rva] = replacement;
    return 0;
}

template<class T> static void Register(T& object) {
    readable.emplace_back(reinterpret_cast<Address>(&object), sizeof(object));
}
template<class T, std::size_t Size> static void Put(std::array<unsigned char, Size>& bytes, std::size_t offset, T value) {
    assert(offset + sizeof(value) <= bytes.size());
    std::memcpy(bytes.data() + offset, &value, sizeof(value));
}
template<class T, std::size_t Size> static T Get(const std::array<unsigned char, Size>& bytes, std::size_t offset) {
    T value{};
    assert(offset + sizeof(value) <= bytes.size());
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}
static double Speed(Point velocity) { return std::hypot(std::hypot(velocity.x, velocity.y), velocity.z); }

int main() {
    using namespace launcher_tracking;
    Configure({LocalPawn, SelectTarget, Eligible, Position});
    assert(!Install(base) && hookCalls == 0 && status.load() == Status::Waiting);
    profileReady = true;
    assert(!Install(base) && hookCalls == 4 && status.load() == Status::HookFailed);
    failHook = 0;
    assert(Install(base) && hookCalls == 5 && available.load());
    assert(Install(base) && hookCalls == 5);
    assert(!Install(base + 0x1000));
    auto rpg = reinterpret_cast<Address(*)(Address, Method)>(hooks.at(0xD562BE8));
    auto fhj = reinterpret_cast<Address(*)(Address, Method)>(hooks.at(0xC2DAAE0));
    auto update = reinterpret_cast<void(*)(Address, float, Method)>(hooks.at(0x8B5D5D4));
    auto destroy = reinterpret_cast<void(*)(Address, Method)>(hooks.at(0x6EBFCD0));
    std::array<unsigned char, 0x30> component{};
    Register(component);
    Put(component, 0x28, owner);
    const auto componentAddress = reinterpret_cast<Address>(component.data());
    const Method method = &component;
    Publish(false, 123.5f);
    assert(!Read().enabled && Read().fov == 123.5f);
    assert(rpg(componentAddress, method) == fallback && lastMethod == method);
    Publish(true, 123.5f);
    assert(rpg(componentAddress, method) == candidate && fhj(componentAddress, method) == candidate);
    assert(findCalls == 3);
    candidate = 999;
    assert(rpg(componentAddress, method) == 0);
    candidate = 100;
    Put(component, 0x28, owner + 1);
    assert(fhj(componentAddress, method) == fallback);
    Put(component, 0x28, owner);
    license_test::allowed = false;
    assert(rpg(componentAddress, method) == fallback);
    license_test::allowed = true;

    char className[] = "WeaponProjectile_RPG";
    char otherClassName[] = "WeaponProjectile_Stick";
    std::array<unsigned char, 0x18> klass{};
    std::array<unsigned char, 0x210> projectile{};
    std::array<unsigned char, 0xD0> simulator{};
    Register(className);Register(otherClassName);Register(klass);Register(projectile);Register(simulator);
    Put(klass, 0x10, reinterpret_cast<Address>(className));
    Put(projectile, 0, reinterpret_cast<Address>(klass.data()));
    Put(projectile, 0x5C, 1.f);
    Put(projectile, 0xB8, owner);
    Put(projectile, 0xD8, reinterpret_cast<Address>(simulator.data()));
    Put(simulator, 0x88, reinterpret_cast<Address>(projectile.data()));
    Put(simulator, 0x98, true);
    Put(simulator, 0xA8, Address{400});
    Put(simulator, 0x24, Point{10, 0, 0});
    const auto simulatorAddress = reinterpret_cast<Address>(simulator.data());
    const auto projectileAddress = reinterpret_cast<Address>(projectile.data());
    const auto before = simulator;
    update(simulatorAddress, .1f, method);
    const auto first = Get<Point>(simulator, 0x24);
    assert(first.x > 9 && first.x < 10 && first.y > 3 && first.y < 4);
    assert(std::fabs(Speed(first) - 10) < .0001 && velocityCalls == 1 && lastMethod == method);
    auto expected = before;
    Put(expected, 0x24, first);
    assert(simulator == expected);
    assert(originalTarget == 0 && Get<Address>(simulator, 0xA8) == 400);
    const int acquired = selections;
    candidate = 200;
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(Get<Point>(simulator, 0x24).y > 0 && selections == acquired);
    enemies.erase(100);
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(Get<Point>(simulator, 0x24).y < 0 && selections == acquired + 1);

    const auto unchanged = [&] {
        Put(simulator, 0x24, Point{10, 0, 0});
        const auto prior = simulator;
        update(simulatorAddress, .1f, method);
        assert(simulator == prior);
    };
    Put(projectile, 0xB8, owner + 1);unchanged();Put(projectile, 0xB8, owner);
    Put(simulator,0x98,false);Put(simulator,0x24,Point{10,0,0});
    update(simulatorAddress,.1f,method);assert(std::fabs(Get<Point>(simulator,0x24).y)>1);
    Put(simulator,0x98,true);
    Put(projectile,0xD8,simulatorAddress+16);unchanged();Put(projectile,0xD8,simulatorAddress);
    const auto page=static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    auto* protectedSimulator=static_cast<unsigned char*>(mmap(nullptr,page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
    assert(protectedSimulator!=MAP_FAILED);
    std::memcpy(protectedSimulator,simulator.data(),simulator.size());
    const auto protectedAddress=reinterpret_cast<Address>(protectedSimulator);
    readable.emplace_back(protectedAddress,page);Put(projectile,0xD8,protectedAddress);
    std::array<unsigned char,0xD0> protectedBefore{};std::memcpy(protectedBefore.data(),protectedSimulator,protectedBefore.size());
    assert(mprotect(protectedSimulator,page,PROT_READ)==0);
    update(protectedAddress,.1f,method);
    assert(std::memcmp(protectedBefore.data(),protectedSimulator,protectedBefore.size())==0);
    Put(projectile,0xD8,simulatorAddress);munmap(protectedSimulator,page);
    Put(projectile, 0xA1, true);unchanged();Put(projectile, 0xA1, false);
    Put(projectile, 0x18D, true);unchanged();Put(projectile, 0x18D, false);
    Put(klass, 0x10, reinterpret_cast<Address>(otherClassName));unchanged();
    Put(klass, 0x10, reinterpret_cast<Address>(className));
    Publish(false, 0);unchanged();
    Publish(true, 0);
    license_test::allowed = false;unchanged();license_test::allowed = true;
    candidate = 0;enemies.clear();unchanged();
    candidate = 100;enemies.insert(100);
    positions[100] = {-10, 0, 0};
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    auto opposite = Get<Point>(simulator, 0x24);
    assert(std::isfinite(opposite.x) && std::isfinite(opposite.y) && std::isfinite(opposite.z));
    assert(std::fabs(Speed(opposite) - 10) < .0001);
    update(simulatorAddress, 2.f, method);
    assert(Get<Point>(simulator, 0x24).x < -9.99);
    positions[100] = {};
    unchanged();
    positions[100] = {0, 10, 0};
    Put(simulator, 0x24, Point{10, 0, 0});
    const auto finite = simulator;
    update(simulatorAddress, std::numeric_limits<float>::quiet_NaN(), method);
    assert(simulator == finite);
    update(simulatorAddress, 0, method);
    assert(simulator == finite);
    positions[100].x = std::numeric_limits<float>::infinity();
    unchanged();
    positions[100] = {0, 10, 0};
    destroy(projectileAddress, method);
    assert(destroyCalls == 1 && lastMethod == method);
    enemies.insert(200);
    candidate = 200;
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(Get<Point>(simulator, 0x24).y < 0);
    candidate = 100;
    Put(projectile, 0x5C, 3.f);
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(Get<Point>(simulator, 0x24).y > 0);
    enemies.insert(500);
    candidate = 500;
    Publish(true, 100, Targets::Players);
    assert(rpg(componentAddress, method) == 0);
    Publish(true, 100, Targets::Vehicles);
    assert(Read().targets == Targets::Vehicles && rpg(componentAddress, method) == 500);
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(Get<Point>(simulator, 0x24).y > 0);
    nativeHoming = true;
    Publish(true, 50, Targets::Vehicles);
    assert(rpg(componentAddress, method) == 0 && fhj(componentAddress, method) == 0);
    unchanged();
    assert(originalTarget == 0);
    positions[500] = {0, 30, 0};
    assert(rpg(componentAddress, method) == 500);
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(Get<Point>(simulator, 0x24).y > 0);
    Publish(true, 50, Targets::Players);
    unchanged();
    candidate = 100;
    positions[100] = {0, -10, 0};
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(Get<Point>(simulator, 0x24).y < 0);
    Publish(false, 50, Targets::Both);
    assert(!Read().enabled && Read().targets == Targets::Both);
    Put(simulator, 0x24, Point{10, 0, 0});
    update(simulatorAddress, .1f, method);
    assert(originalTarget == 400 && Get<Point>(simulator, 0x24).y == 10);
    nativeHoming = false;
    owner = 0;
    unchanged();
    update(0, .1f, method);
    assert(rpg(0, method) == fallback);
    Publish(true, std::numeric_limits<float>::quiet_NaN());
    assert(Read().fov == 0);
}

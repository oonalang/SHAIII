#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "license_gate_stub.h"

static std::vector<std::pair<std::uintptr_t, std::size_t>> readable;
namespace Tools {
bool IsPtrValid(void* pointer) {
    const auto address = reinterpret_cast<std::uintptr_t>(pointer);
    return std::any_of(readable.begin(), readable.end(), [address](const auto& range) {
        return address >= range.first && address - range.first < range.second;
    });
}
}
struct Weapon { std::array<unsigned char, 0xA0> bytes{}; };
struct Pawn {
    Weapon* weapon = nullptr;
    Weapon* get_CurrentWeapon() { return weapon; }
};
static Pawn* localPawn = nullptr;
struct GamePlay { static Pawn* get_LocalPawn() { return localPawn; } };
static int hookCalls = 0, failingHook = -1, constructorCalls = 0;
static const void* constructorMethod = nullptr;
static bool validProfile = false;
static void OriginalConstructor(void*, const void* method) {
    ++constructorCalls;
    constructorMethod = method;
}
int DobbyHook(void*, void*, void** original) {
    *original = reinterpret_cast<void*>(OriginalConstructor);
    return hookCalls++ == failingHook ? -1 : 0;
}
#include "../src/main/jni/Hacks/Feature/KillDecorations.h"
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateEntrypoints(std::uintptr_t, const CodeCheck*, std::size_t, const char*&) noexcept {
    return validProfile;
}
}

template<class T> static void Register(T& object) {
    readable.emplace_back(reinterpret_cast<std::uintptr_t>(&object), sizeof(object));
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
static std::unordered_map<void*, void*> names;
static void* GetName(void* object, const void*) { return names.at(object); }

int main() {
    using namespace KillDecorations;
    constexpr std::uintptr_t base = 0x100000;
    assert(!InstallCollectors(base) && hookCalls == 0 && verifiedBase.load() == 0);
    validProfile = true;
    failingHook = 1;
    assert(!InstallCollectors(base) && !collectorsReady.load() && hookCalls == 3);
    assert(InstallCollectors(base) && collectorsReady.load() && hookCalls == 4);
    assert(InstallCollectors(base) && hookCalls == 4);
    assert(!InstallCollectors(base + 0x1000) && hookCalls == 4);
    std::fill(std::begin(nameGetters), std::end(nameGetters), GetName);

    const auto title = std::u16string(u"Cosmetic \u2605");
    std::array<unsigned char, 0x60> name{};
    Put(name, 0x10, static_cast<int>(title.size()));
    std::memcpy(name.data() + 0x14, title.data(), title.size() * sizeof(char16_t));
    Register(name);
    assert(Name(name.data()) == "Cosmetic \xE2\x98\x85");

    std::array<std::array<unsigned char, 0x80>, 3> configs{};
    std::array<unsigned char, 0x28> weapons{};
    Register(weapons);
    Put(weapons, 0x18, std::size_t{2});
    Put(weapons, 0x20, std::uint32_t{100});
    Put(weapons, 0x24, std::uint32_t{1});
    const Values chosen{0xF0000001, 202, 303};
    const Constructor constructors[]{IconConstructor, BoardConstructor, BroadcastConstructor};
    for (int kind = 0; kind < 3; ++kind) {
        auto& config = configs[kind];
        Register(config);
        names[config.data()] = name.data();
        Put(config, schemas[kind].weapons, static_cast<void*>(weapons.data()));
        constructors[kind](config.data(), &base);
        constructors[kind](config.data(), &base);
        assert(instances[kind].size() == 1 && constructorMethod == &base);
    }
    assert(constructorCalls == 6);
    RefreshCatalog(0);
    for (const auto& entries : catalog) assert(entries.empty());
    for (int kind = 0; kind < 3; ++kind) Put(configs[kind], schemas[kind].id, chosen[kind]);
    RefreshCatalog(.2);
    for (const auto& entries : catalog) assert(entries.empty());
    RefreshCatalog(.6);
    for (int kind = 0; kind < 3; ++kind) {
        assert(catalog[kind].size() == 1 && catalog[kind][0].id == chosen[kind]);
        assert(catalog[kind][0].name == "Cosmetic \xE2\x98\x85");
        assert(Compatible(catalog[kind][0], {100, 1}));
        assert(!Compatible(catalog[kind][0], {400}));
        assert(Compatible(catalog[kind][0], {400}, 100));
    }
    Put(weapons, 0x18, std::size_t{4097});
    RefreshCatalog(1.2);
    for (const auto& entries : catalog) assert(entries.empty());
    Put(weapons, 0x18, std::size_t{2});
    RefreshCatalog(1.8);

    std::array<unsigned char, 0xB0> inventory{};
    Register(inventory);
    Put(inventory, 0x10, std::uint32_t{42});
    Put(inventory, 0x14, std::uint32_t{1});
    Put(inventory, 0x38, std::uint32_t{100});
    const Values original{11, 22, 33};
    for (int kind = 0; kind < 3; ++kind) Put(inventory, schemas[kind].inventoryField, original[kind]);
    const auto baseline = inventory;
    Weapon weapon;
    Register(weapon);
    Put(weapon.bytes, 0x98, static_cast<void*>(inventory.data()));
    Pawn pawn{&weapon};
    localPawn = &pawn;
    SelectWeapon(100, {100, 1});
    Tick();
    assert(inventory == baseline && observations.empty());
    preferences[100] = chosen;
    Tick();
    auto expected = baseline;
    for (int kind = 0; kind < 3; ++kind) Put(expected, schemas[kind].inventoryField, chosen[kind]);
    assert(inventory == expected);
    Tick();
    assert(inventory == expected);

    preferences[100][0] = 0;
    Tick();
    assert(Get<std::uint32_t>(inventory, 0x4C) == original[0]);
    assert(Get<std::uint32_t>(inventory, 0x48) == chosen[1]);
    preferences[100] = chosen;
    Tick();
    Put(inventory, 0x48, std::uint32_t{99});
    Tick();
    preferences[100] = {};
    Tick();
    auto updatedBaseline = baseline;
    Put(updatedBaseline, 0x48, std::uint32_t{99});
    assert(inventory == updatedBaseline && observations.empty());

    preferences[100] = chosen;
    Tick();
    Put(inventory, 0x34, std::uint32_t{101});
    Tick();
    preferences[100] = {};
    Tick();
    auto changedSkin = updatedBaseline;
    Put(changedSkin, 0x34, std::uint32_t{101});
    assert(inventory == changedSkin && observations.empty());
    inventory = updatedBaseline;

    preferences[100] = chosen;
    Tick();
    license_test::allowed = false;
    Tick();
    assert(inventory == updatedBaseline && observations.empty());
    license_test::allowed = true;
    Tick();
    SelectWeapon(200, {200, 2});
    Tick();
    assert(inventory == updatedBaseline && observations.empty());
    SelectWeapon(100, {100, 1});
    Tick();
    inventory = baseline;
    Put(inventory, 0x10, std::uint32_t{84});
    Put(inventory, 0x14, std::uint32_t{3});
    Put(inventory, 0x38, std::uint32_t{300});
    const auto replacement = inventory;
    Tick();
    assert(inventory == replacement && observations.empty());
    localPawn = nullptr;
    Tick();
    assert(observedPawn == nullptr && observations.empty());
}

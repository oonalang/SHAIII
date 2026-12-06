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
int main() {
    using namespace KillDecorations;
    constexpr std::uintptr_t base=0x100000;
    assert(!InstallCollectors(base) && hookCalls==0 && verifiedBase.load()==0);
    validProfile=true;failingHook=1;
    assert(!InstallCollectors(base) && !collectorsReady.load() && hookCalls==3);
    assert(InstallCollectors(base) && collectorsReady.load() && hookCalls==4);
    assert(InstallCollectors(base) && hookCalls==4);
    assert(!InstallCollectors(base+0x1000) && hookCalls==4);
    std::array<std::array<unsigned char,0x80>,3> configs{};
    std::array<unsigned char,0x28> weapons{};Register(weapons);
    Put(weapons,0x18,std::size_t{2});Put(weapons,0x20,std::uint32_t{1000});Put(weapons,0x24,std::uint32_t{100});
    const Values chosen{0xF0000001,202,303},original{11,22,33};
    const Constructor constructors[]{IconConstructor,BoardConstructor,BroadcastConstructor};
    for(int kind=0;kind<3;++kind) {
        Register(configs[kind]);Put(configs[kind],schemas[kind].weapons,static_cast<void*>(weapons.data()));
        constructors[kind](configs[kind].data(),&base);constructors[kind](configs[kind].data(),&base);
        assert(instances[kind].size()==1 && constructorMethod==&base);
    }
    assert(constructorCalls==6);
    RegisterWeapon(100,1000,10000,{100,101},true,303);
    RefreshCatalog(0);assert(bindings.at(100).values==Values{});
    for(int kind=0;kind<3;++kind) Put(configs[kind],schemas[kind].id,chosen[kind]);
    RefreshCatalog(.2);assert(bindings.at(100).values==Values{});
    RefreshCatalog(.6);assert(bindings.at(100).values==chosen);
    Put(weapons,0x18,std::size_t{4097});RefreshCatalog(1.2);
    for(const auto& entries:catalog) assert(entries.empty());
    assert(bindings.at(100).values==Values{});
    Put(weapons,0x18,std::size_t{2});RefreshCatalog(1.8);

    std::array<unsigned char,0xB0> inventory{};Register(inventory);
    Put(inventory,0x10,std::uint32_t{42});Put(inventory,0x14,std::uint32_t{100});Put(inventory,0x38,std::uint32_t{1000});
    for(int kind=0;kind<3;++kind) Put(inventory,schemas[kind].inventoryField,original[kind]);
    const auto baseline=inventory;
    Weapon weapon;Register(weapon);Put(weapon.bytes,0x98,static_cast<void*>(inventory.data()));
    Pawn pawn{&weapon};localPawn=&pawn;
    Tick();auto expected=baseline;
    for(int kind=0;kind<3;++kind) Put(expected,schemas[kind].inventoryField,chosen[kind]);
    assert(inventory==expected);Tick();assert(inventory==expected);
    Put(inventory,0x48,std::uint32_t{99});Tick();
    license_test::allowed=false;Tick();
    auto updatedBaseline=baseline;Put(updatedBaseline,0x48,std::uint32_t{99});
    assert(inventory==updatedBaseline && observations.empty());
    license_test::allowed=true;Tick();
    RegisterWeapon(100,1000,10000,{100,101},false);Tick();
    assert(inventory==updatedBaseline && observations.empty());
    RegisterWeapon(100,1000,10000,{100,101},true,303);Tick();
    Put(inventory,0x10,std::uint32_t{84});Put(inventory,0x14,std::uint32_t{1000});Put(inventory,0x38,std::uint32_t{0});
    Tick();for(int kind=0;kind<3;++kind) assert(Get<std::uint32_t>(inventory,schemas[kind].inventoryField)==0);
    assert(observations.empty());

    const Values second{404,505,606};
    for(int kind=0;kind<3;++kind) catalog[kind].push_back({second[kind],{2000,200}});
    RegisterWeapon(200,2000,20000,{200},true,606);
    assert(bindings.at(100).values==chosen && bindings.at(200).values==second);
    inventory=baseline;Put(inventory,0x14,std::uint32_t{200});Put(inventory,0x38,std::uint32_t{2000});
    Tick();for(int kind=0;kind<3;++kind) assert(Get<std::uint32_t>(inventory,schemas[kind].inventoryField)==second[kind]);
    inventory=baseline;Tick();for(int kind=0;kind<3;++kind) assert(Get<std::uint32_t>(inventory,schemas[kind].inventoryField)==chosen[kind]);
    inventory=baseline;Put(inventory,0x38,std::uint32_t{7777});Tick();
    for(int kind=0;kind<3;++kind) assert(Get<std::uint32_t>(inventory,schemas[kind].inventoryField)==original[kind]);
    assert(observations.empty());
    for(int kind=0;kind<3;++kind) {
        catalog[kind].push_back({999u+static_cast<unsigned>(kind),{}});
        catalog[kind].push_back({888u+static_cast<unsigned>(kind),{1000}});
    }
    RegisterWeapon(100,1000,10000,{100},true,303);
    assert((bindings.at(100).values==Values{0,0,303}));
    assert(Desired({1,1000,0,1000,0})==Values{});
    localPawn=nullptr;Tick();assert(observedPawn==nullptr && observations.empty());
    std::puts("Automatic kill cosmetics: late catalogs, two injected guns, ambiguity fallback, knife ID collision, reused inventory, native updates, license restoration and collector retries passed");
}

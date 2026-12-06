#pragma once
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Runtime/ManagedRead.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace KillDecorations {
using Values = std::array<std::uint32_t, 3>;
using Constructor = void (*)(void*, const void*);

struct ConfigSchema {
    std::uintptr_t constructor;
    std::size_t id, weapons, inventoryField;
};
inline constexpr ConfigSchema schemas[]{
    {0xBB09E80, 0x2C, 0x70, 0x4C},
    {0xBB097F8, 0x28, 0x68, 0x48},
    {0xBB09B54, 0x24, 0x60, 0x58}
};
inline constexpr PhantomTrigger::NativeProfileDetail::CodeCheck profile[]{
    {"Kill icon config differs", 0xBB09E80, {0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x34,0xce,0x01,0x90,0xf3,0x03,0x00,0xaa}},
    {"Kill board config differs", 0xBB097F8, {0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x34,0xce,0x01,0x90,0xf3,0x03,0x00,0xaa}},
    {"Kill broadcast config differs", 0xBB09B54, {0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x34,0xce,0x01,0x90,0xf3,0x03,0x00,0xaa}},
};

struct Item {
    std::uint32_t id;
    std::vector<std::uint32_t> weapons;
};
struct InventoryIdentity {
    std::uint32_t actor, item, virtualItem, skin, blueprint;
    bool SameInstance(const InventoryIdentity& other) const {
        return actor == other.actor && item == other.item && virtualItem == other.virtualItem;
    }
};
struct Observation {
    InventoryIdentity identity;
    Values original, applied;
};

inline std::mutex installationMutex, captureMutex, stateMutex;
inline Constructor originals[3]{};
inline bool installed[3]{};
inline std::array<std::vector<void*>, 3> instances;
inline std::array<std::vector<Item>, 3> catalog;
inline std::atomic<std::uintptr_t> verifiedBase{0};
inline std::atomic<bool> collectorsReady{false};
struct Binding {
    std::uint32_t base=0,skin=0,icon=0,broadcast=0;
    std::vector<std::uint32_t> weapons;
    Values values{};
};
inline std::unordered_map<std::uint32_t,Binding> bindings;
inline Values Resolve(const Binding& binding);
inline std::unordered_map<void*, Observation> observations;
inline void* observedPawn = nullptr;
inline double nextCatalogRefresh = 0;

inline bool ReadBytes(const void* object, std::size_t offset, void* result, std::size_t size) {
    const auto base = reinterpret_cast<std::uintptr_t>(object);
    if (!base || !size || offset > std::numeric_limits<std::uintptr_t>::max() - base ||
        size - 1 > std::numeric_limits<std::uintptr_t>::max() - base - offset) return false;
    for(std::size_t done=0;done<size;) {
        const auto count=std::min<std::size_t>(4096,size-done);
        if(!managed_read::Copy(base+offset+done,static_cast<unsigned char*>(result)+done,count)) return false;
        done+=count;
    }
    return true;
}
template<class T> inline bool Read(const void* object, std::size_t offset, T& result) {
    return ReadBytes(object, offset, &result, sizeof(result));
}
inline void Capture(int kind, void* object) {
    if (!object || !Tools::IsPtrValid(object)) return;
    std::lock_guard<std::mutex> lock(captureMutex);
    auto& list = instances[kind];
    if (std::find(list.begin(), list.end(), object) == list.end()) list.push_back(object);
}
inline void IconConstructor(void* object, const void* method) {
    if (originals[0]) originals[0](object, method);
    Capture(0, object);
}
inline void BoardConstructor(void* object, const void* method) {
    if (originals[1]) originals[1](object, method);
    Capture(1, object);
}
inline void BroadcastConstructor(void* object, const void* method) {
    if (originals[2]) originals[2](object, method);
    Capture(2, object);
}
inline bool InstallCollectors(std::uintptr_t base) {
    std::lock_guard<std::mutex> lock(installationMutex);
    const auto verified = verifiedBase.load(std::memory_order_acquire);
    if (!base || (verified && verified != base)) return false;
    if (collectorsReady.load(std::memory_order_acquire)) return true;
    if (!verified) {
        const char* failure = nullptr;
        if (!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base, profile, std::size(profile), failure))
            return false;
        verifiedBase.store(base, std::memory_order_release);
    }
    const Constructor hooks[]{IconConstructor, BoardConstructor, BroadcastConstructor};
    bool ready = true;
    for (int kind = 0; kind < 3; ++kind) {
        if (installed[kind]) continue;
        const int result = DobbyHook(reinterpret_cast<void*>(base + schemas[kind].constructor),
            reinterpret_cast<void*>(hooks[kind]), reinterpret_cast<void**>(&originals[kind]));
        installed[kind] = result == 0 && originals[kind];
        if (!installed[kind]) ready = false;
    }
    collectorsReady.store(ready, std::memory_order_release);
    return ready;
}
inline void RefreshCatalog(double now) {
    const auto base = verifiedBase.load(std::memory_order_acquire);
    if (!base || now < nextCatalogRefresh) return;
    nextCatalogRefresh = now + .5;
    std::array<std::vector<void*>, 3> snapshot;
    {
        std::lock_guard<std::mutex> lock(captureMutex);
        snapshot = instances;
    }
    std::array<std::vector<Item>, 3> updated;
    for (int kind = 0; kind < 3; ++kind) {
        const auto& schema = schemas[kind];
        for (void* object : snapshot[kind]) {
            Item item{};
            void* weapons = nullptr;
            if (!Read(object, schema.id, item.id) || !item.id || !Read(object, schema.weapons, weapons)) continue;
            if (weapons) {
                std::size_t count = 0;
                if (!Read(weapons, 0x18, count) || count > 4096) continue;
                item.weapons.resize(count);
                if (count && !ReadBytes(weapons, 0x20, item.weapons.data(), count * sizeof(std::uint32_t))) continue;
            }
            updated[kind].push_back(std::move(item));
        }
        auto& list = updated[kind];
        std::sort(list.begin(), list.end(), [](const Item& a, const Item& b) { return a.id < b.id; });
        list.erase(std::unique(list.begin(), list.end(), [](const Item& a, const Item& b) { return a.id == b.id; }), list.end());
    }
    std::lock_guard<std::mutex> lock(stateMutex);
    catalog.swap(updated);
    for(auto& entry:bindings) entry.second.values=Resolve(entry.second);
}
inline Values Resolve(const Binding& binding) {
    Values result{};
    for(int kind=0;kind<3;++kind) {
        int best=0;std::uint32_t chosen=0;bool ambiguous=false;
        for(const auto& item:catalog[kind]) {
            const auto has=[&](std::uint32_t id) {return id && std::find(item.weapons.begin(),item.weapons.end(),id)!=item.weapons.end();};
            int rank=has(binding.skin)?4:has(binding.icon)?3:0;
            if(!rank) for(const auto id:binding.weapons) if(has(id)) {rank=2;break;}
            if(!rank) continue;
            if(kind==2 && item.id==binding.broadcast) rank=5;
            if(rank>best) {best=rank;chosen=item.id;ambiguous=false;}
            else if(rank==best && item.id!=chosen) ambiguous=true;
        }
        if(!ambiguous) result[kind]=chosen;
    }
    return result;
}
inline void RegisterWeapon(std::uint32_t base,std::uint32_t skin,std::uint32_t icon,
                           const std::vector<int>& weapons,bool mythic,std::uint32_t broadcast=0) {
    std::lock_guard<std::mutex> lock(stateMutex);
    if(!base) return;
    if(!mythic || !skin) {bindings.erase(base);return;}
    Binding next{base,skin,icon,broadcast,{},{}};
    for(const auto id:weapons) if(id>0 && std::find(next.weapons.begin(),next.weapons.end(),id)==next.weapons.end()) next.weapons.push_back(id);
    if(std::find(next.weapons.begin(),next.weapons.end(),base)==next.weapons.end()) next.weapons.push_back(base);
    next.values=Resolve(next);bindings[base]=std::move(next);
}
inline bool ReadInventory(void* object,InventoryIdentity& identity,Values& values) {
    std::array<unsigned char,0x60> bytes{};
    if(!ReadBytes(object,0,bytes.data(),bytes.size())) return false;
    const auto copy=[&](std::size_t offset,auto& value) {std::memcpy(&value,bytes.data()+offset,sizeof(value));};
    copy(0x10,identity.actor);copy(0x14,identity.item);copy(0x18,identity.virtualItem);
    copy(0x34,identity.skin);copy(0x38,identity.blueprint);
    for(int kind=0;kind<3;++kind) copy(schemas[kind].inventoryField,values[kind]);
    return true;
}
inline Values Desired(const InventoryIdentity& identity) {
    const Binding* chosen=nullptr;
    for(const auto& row:bindings) {
        const auto& binding=row.second;
        if(std::find(binding.weapons.begin(),binding.weapons.end(),identity.item)==binding.weapons.end()) continue;
        if(identity.blueprint && identity.blueprint!=binding.base && identity.blueprint!=binding.skin) continue;
        if(chosen && chosen->skin!=binding.skin) return {};
        chosen=&binding;
    }
    return chosen?chosen->values:Values{};
}
inline void ApplyLocalInventory(void* pawn,void* inventory) {
    InventoryIdentity identity{};Values current{};
    if(inventory && !ReadInventory(inventory,identity,current)) return;
    const bool allowed=license::Allows(license::Capability::Features);
    std::lock_guard<std::mutex> lock(stateMutex);
    if(observedPawn!=pawn) {observations.clear();observedPawn=pawn;}
    if(!pawn || !inventory) return;
    const auto desired=allowed?Desired(identity):Values{};
    auto previous=observations.find(inventory);
    if(previous!=observations.end() && !previous->second.identity.SameInstance(identity)) {
        for(int kind=0;kind<3;++kind) if(current[kind]==previous->second.applied[kind] &&
            previous->second.applied[kind]!=previous->second.original[kind]) {
            const std::uint32_t neutral=0;
            if(managed_read::Copy(reinterpret_cast<std::uintptr_t>(&neutral),
                static_cast<unsigned char*>(inventory)+schemas[kind].inventoryField,sizeof(neutral))) current[kind]=0;
        }
        observations.erase(previous);previous=observations.end();
    }
    const bool overriding=desired!=Values{};
    if(previous==observations.end() && !overriding) return;
    auto& observed=observations.try_emplace(inventory,Observation{identity,current,current}).first->second;
    for(int kind=0;kind<3;++kind) {
        if(current[kind]!=observed.applied[kind]) observed.original[kind]=current[kind];
        const auto value=desired[kind]?desired[kind]:observed.original[kind];
        if(value!=current[kind] && !managed_read::Copy(reinterpret_cast<std::uintptr_t>(&value),
            static_cast<unsigned char*>(inventory)+schemas[kind].inventoryField,sizeof(value))) continue;
        observed.applied[kind]=value;
    }
    if(!overriding) observations.erase(inventory);
}
inline void Tick() {
    if(!verifiedBase.load(std::memory_order_acquire)) return;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        if(bindings.empty() && observations.empty()) return;
    }
    auto* pawn=GamePlay::get_LocalPawn();
    auto* weapon=pawn?pawn->get_CurrentWeapon():nullptr;
    void* inventory=nullptr;
    if(weapon) Read(weapon,0x98,inventory);
    ApplyLocalInventory(pawn,inventory);
}
}

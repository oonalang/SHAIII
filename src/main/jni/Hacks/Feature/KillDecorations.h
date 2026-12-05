#pragma once
#include "../../ImGui/imgui.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Runtime/ManagedRead.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <codecvt>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <locale>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>

namespace KillDecorations {
using Values = std::array<std::uint32_t, 3>;
using Constructor = void (*)(void*, const void*);
using NameGetter = void* (*)(void*, const void*);

struct ConfigSchema {
    const char* label;
    std::uintptr_t constructor, nameGetter;
    std::size_t id, weapons, inventoryField;
};
inline constexpr ConfigSchema schemas[]{
    {"Kill icon", 0xBB09E80, 0xBB09FC0, 0x2C, 0x70, 0x4C},
    {"Kill board", 0xBB097F8, 0xBB09938, 0x28, 0x68, 0x48},
    {"Kill broadcast", 0xBB09B54, 0xBB09C94, 0x24, 0x60, 0x58}
};
inline constexpr PhantomTrigger::NativeProfileDetail::CodeCheck profile[]{
    {"Kill icon config differs", 0xBB09E80, {0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x34,0xce,0x01,0x90,0xf3,0x03,0x00,0xaa}},
    {"Kill icon name getter differs", 0xBB09FC0, {0xe8,0x03,0x00,0xaa,0xe0,0x03,0x1f,0xaa,0xe2,0x03,0x1f,0xaa,0x01,0x31,0x40,0xf9}},
    {"Kill board config differs", 0xBB097F8, {0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x34,0xce,0x01,0x90,0xf3,0x03,0x00,0xaa}},
    {"Kill board name getter differs", 0xBB09938, {0xe8,0x03,0x00,0xaa,0xe0,0x03,0x1f,0xaa,0xe2,0x03,0x1f,0xaa,0x01,0x31,0x40,0xf9}},
    {"Kill broadcast config differs", 0xBB09B54, {0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x34,0xce,0x01,0x90,0xf3,0x03,0x00,0xaa}},
    {"Kill broadcast name getter differs", 0xBB09C94, {0xe8,0x03,0x00,0xaa,0xe0,0x03,0x1f,0xaa,0xe2,0x03,0x1f,0xaa,0x01,0x2d,0x40,0xf9}}
};

struct Item {
    std::uint32_t id;
    std::string name;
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
inline NameGetter nameGetters[3]{};
inline bool installed[3]{};
inline std::array<std::vector<void*>, 3> instances;
inline std::array<std::vector<Item>, 3> catalog;
inline std::shared_ptr<const std::array<std::vector<Item>,3>> catalogView;
inline std::atomic<std::uintptr_t> verifiedBase{0};
inline std::atomic<bool> collectorsReady{false};
inline std::unordered_map<std::uint32_t, Values> preferences;
inline std::unordered_map<void*, Observation> observations;
inline std::vector<int> activeAliases;
inline std::uint32_t activeSkin = 0;
inline void* observedPawn = nullptr;
inline double nextCatalogRefresh = 0;

inline bool ReadBytes(const void* object, std::size_t offset, void* result, std::size_t size) {
    const auto base = reinterpret_cast<std::uintptr_t>(object);
    if (!base || !size || offset > std::numeric_limits<std::uintptr_t>::max() - base ||
        size - 1 > std::numeric_limits<std::uintptr_t>::max() - base - offset) return false;
    return managed_read::Copy(base + offset, result, size);
}
template<class T> inline bool Read(const void* object, std::size_t offset, T& result) {
    return ReadBytes(object, offset, &result, sizeof(result));
}
inline std::string Name(void* object) {
    int length = 0;
    if (!Read(object, 0x10, length) || length <= 0 || length > 1024) return {};
    std::u16string text(static_cast<std::size_t>(length), u'\0');
    if (!ReadBytes(object, 0x14, text.data(), text.size() * sizeof(char16_t))) return {};
    try {
        return std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>{}.to_bytes(text);
    } catch (const std::range_error&) {
        return {};
    }
}
inline bool Compatible(const Item& item, const std::vector<int>& aliases, std::uint32_t weaponIcon = 0) {
    return item.weapons.empty() || std::any_of(item.weapons.begin(), item.weapons.end(),
        [&](std::uint32_t id) {
            return id && (id == weaponIcon || std::find(aliases.begin(), aliases.end(), id) != aliases.end());
        });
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
        for (int kind = 0; kind < 3; ++kind)
            nameGetters[kind] = reinterpret_cast<NameGetter>(base + schemas[kind].nameGetter);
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
        auto getName = nameGetters[kind];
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
            item.name = Name(getName(object, nullptr));
            if (!item.name.empty()) updated[kind].push_back(std::move(item));
        }
        auto& list = updated[kind];
        std::sort(list.begin(), list.end(), [](const Item& a, const Item& b) { return a.id < b.id; });
        list.erase(std::unique(list.begin(), list.end(), [](const Item& a, const Item& b) { return a.id == b.id; }), list.end());
        std::sort(list.begin(), list.end(), [](const Item& a, const Item& b) { return a.name < b.name; });
    }
    std::lock_guard<std::mutex> lock(stateMutex);
    catalog.swap(updated);
    catalogView=std::make_shared<const std::array<std::vector<Item>,3>>(catalog);
}
inline void SelectWeapon(std::uint32_t skin, const std::vector<int>& aliases) {
    std::lock_guard<std::mutex> lock(stateMutex);
    activeSkin = skin;
    activeAliases = aliases;
}
inline bool ReadInventory(void* object, InventoryIdentity& identity, Values& values) {
    if (!Read(object, 0x10, identity.actor) || !Read(object, 0x14, identity.item) ||
        !Read(object, 0x18, identity.virtualItem) || !Read(object, 0x34, identity.skin) ||
        !Read(object, 0x38, identity.blueprint)) return false;
    for (int kind = 0; kind < 3; ++kind)
        if (!Read(object, schemas[kind].inventoryField, values[kind])) return false;
    return true;
}
inline void ApplyLocalInventory(void* pawn, void* inventory) {
    InventoryIdentity identity{};
    Values current{};
    if (inventory && !ReadInventory(inventory, identity, current)) return;
    const bool allowed = license::Allows(license::Capability::Features);
    std::lock_guard<std::mutex> lock(stateMutex);
    if (observedPawn != pawn) {
        observations.clear();
        observedPawn = pawn;
    }
    if (!pawn || !inventory) return;
    const std::array<std::uint32_t, 4> identifiers{
        identity.blueprint, identity.skin, identity.virtualItem, identity.item
    };
    const bool matches = std::any_of(identifiers.begin(), identifiers.end(), [](std::uint32_t id) {
        return id && std::find(activeAliases.begin(), activeAliases.end(), id) != activeAliases.end();
    });
    const auto preference = preferences.find(activeSkin);
    const Values desired = allowed && matches && preference != preferences.end() ? preference->second : Values{};
    auto previous = observations.find(inventory);
    if (previous != observations.end() && !previous->second.identity.SameInstance(identity)) {
        observations.erase(previous);
        previous = observations.end();
    }
    const bool overriding = desired != Values{};
    if (previous == observations.end() && !overriding) return;
    auto& observed = observations.try_emplace(inventory, Observation{identity, current, current}).first->second;
    for (int kind = 0; kind < 3; ++kind) {
        if (current[kind] != observed.applied[kind]) observed.original[kind] = current[kind];
        const auto value = desired[kind] ? desired[kind] : observed.original[kind];
        if (value != current[kind])
            std::memcpy(static_cast<unsigned char*>(inventory) + schemas[kind].inventoryField, &value, sizeof(value));
        observed.applied[kind] = value;
    }
    if (!overriding) observations.erase(inventory);
}
inline void Tick() {
    if (!verifiedBase.load(std::memory_order_acquire)) return;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        const auto selected = preferences.find(activeSkin);
        if (observations.empty() && (selected == preferences.end() || selected->second == Values{})) return;
    }
    auto* pawn = GamePlay::get_LocalPawn();
    auto* weapon = pawn ? pawn->get_CurrentWeapon() : nullptr;
    void* inventory = nullptr;
    if (weapon) Read(weapon, 0x98, inventory);
    ApplyLocalInventory(pawn, inventory);
}
inline void DrawControls(std::uintptr_t base, std::uint32_t skin,
                         const std::vector<int>& aliases, std::uint32_t weaponIcon) {
    InstallCollectors(base);
    if (!collectorsReady.load(std::memory_order_acquire)) {
        ImGui::TextDisabled("Waiting for compatible kill cosmetic data.");
        return;
    }
    if (!skin) {
        ImGui::TextDisabled("Select a weapon skin to choose its kill cosmetics.");
        return;
    }
    RefreshCatalog(ImGui::GetTime());
    Values selected{};
    std::shared_ptr<const std::array<std::vector<Item>,3>> items;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        selected = preferences[skin];
        items = catalogView;
    }
    for (int kind = 0; kind < 3; ++kind) {
        ImGui::PushID(kind);
        static const std::vector<Item> empty;
        const auto& list = items?(*items)[kind]:empty;
        const auto found = std::find_if(list.begin(), list.end(), [&](const Item& item) { return item.id == selected[kind]; });
        const char* name = "Game default";
        if (selected[kind]) name = found == list.end() ? "Selected item is loading" : found->name.c_str();
        ImGui::TextUnformatted(schemas[kind].label);
        ImGui::SetNextItemWidth(-1);
        if (ImGui::BeginCombo("##kill_cosmetic", name)) {
            if (ImGui::Selectable("Game default", selected[kind] == 0)) selected[kind] = 0;
            for (const auto& item : list) {
                if (!Compatible(item, aliases, weaponIcon)) continue;
                ImGui::PushID(static_cast<int>(item.id));
                if (ImGui::Selectable(item.name.c_str(), selected[kind] == item.id)) selected[kind] = item.id;
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::PopID();
    }
    std::lock_guard<std::mutex> lock(stateMutex);
    preferences[skin] = selected;
}
}

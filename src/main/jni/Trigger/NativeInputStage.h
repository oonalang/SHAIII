#pragma once
#include "TriggerCore.h"
#include "../Runtime/ManagedRead.h"
#include <cstdint>
#include <cstring>
#include <limits>

namespace PhantomTrigger {

inline bool PhysicalFireState(std::uintptr_t param) noexcept {
    constexpr std::size_t fields[]{0x18,0x1a,0x1b,0x1c,0x1e,0x1f,0x20,0x24,0x25};
    std::array<unsigned char,0xe> buttons{};
    if(!managed_read::Read(param,0x18,buttons)) return true;
    for(auto offset:fields) if(buttons[offset-0x18]) return true;
    return false;
}

inline bool PreparedFireCheckEnabled(const void* param) noexcept {
    return param && static_cast<const unsigned char*>(param)[0x13] == 1;
}

inline bool IsSupportedPreparation(std::uintptr_t base, std::uintptr_t entry) noexcept {
    if (!base || entry < base) return false;
    const auto rva = entry - base;
    return rva == 0x54A373C || rva == 0xC38D790;
}

inline FireMode PreparedFireMode(bool handler, bool readiness, bool ammo,
                                 bool burst, bool single, bool release) noexcept {
    if (!handler || !readiness || !ammo || burst) return FireMode::Unsupported;
    if (release) return FireMode::SingleRelease;
    return single ? FireMode::Single : FireMode::Automatic;
}

template<class Setter>
void MergePreparedInput(void* param, void* result, const Intent& intent, Setter set) noexcept {
    if (!param || intent.passthrough) return;
    set(0xBA32E68, param, intent.held);
    set(0xBA32E30, param, intent.down);
    std::memcpy(static_cast<unsigned char*>(param) + 0x1A, &intent.up, sizeof(bool));
    set(0xBA32EE0, param, intent.down);
    set(0xBA32EF0, param, intent.up);
    if (result) {
        std::memcpy(static_cast<unsigned char*>(result) + 0x15,
                    static_cast<unsigned char*>(param) + 0x24, sizeof(bool));
        std::memcpy(static_cast<unsigned char*>(result) + 0x16,
                    static_cast<unsigned char*>(param) + 0x25, sizeof(bool));
    }
}
}

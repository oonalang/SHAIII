#pragma once
#include <atomic>
#include <cstdint>

namespace recovery_timing {
using Address=std::uintptr_t;
inline constexpr std::uint32_t reviveFlag=1,medicineFlag=2,armorFlag=4;
inline constexpr float fastSeconds=.05f,fastMilliseconds=fastSeconds*1000;
inline std::atomic<std::uint32_t> requested{0};
inline std::atomic<bool> available{false};
struct Options {bool revive,medicine,armor;};
struct Queries {Address(*match)();Address(*pawn)();};
inline void Publish(bool revive,bool medicine,bool armor) noexcept {
    requested.store((revive?reviveFlag:0)|(medicine?medicineFlag:0)|(armor?armorFlag:0),std::memory_order_release);
}
inline Options Read() noexcept {
    const auto bits=requested.load(std::memory_order_acquire);
    return {bool(bits&reviveFlag),bool(bits&medicineFlag),bool(bits&armorFlag)};
}
inline bool Requested() noexcept {return requested.load(std::memory_order_acquire)!=0;}
void Configure(Queries queries);
bool Install(Address base);
}

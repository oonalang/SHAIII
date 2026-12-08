#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace currency_display {
using Address=std::uintptr_t;
using StringAllocator=void*(*)(void*,int,const void*);
inline constexpr std::uint64_t defaultAmount=99999999;
inline std::atomic<bool> requested{false},available{false};
inline std::atomic<std::uint64_t> amount{defaultAmount};
inline std::atomic<std::uint64_t> configuredAmount{defaultAmount};
inline std::atomic<bool> configuredEnabled{false};
enum class Status {Waiting,Ready,Unsupported,HookFailed,StringUnavailable};
inline std::atomic<Status> status{Status::Waiting};
inline void Publish(bool enabled,std::uint64_t value) noexcept {
    const auto previousAmount=configuredAmount.exchange(value,std::memory_order_relaxed);
    const bool previousEnabled=configuredEnabled.exchange(enabled,std::memory_order_relaxed);
    if(previousAmount!=value || previousEnabled!=enabled) amount.store(value,std::memory_order_relaxed);
    requested.store(enabled,std::memory_order_release);
}
inline void Set(bool enabled,std::uint64_t value) noexcept {
    configuredAmount.store(value,std::memory_order_relaxed);
    configuredEnabled.store(enabled,std::memory_order_relaxed);
    amount.store(value,std::memory_order_relaxed);
    requested.store(enabled,std::memory_order_release);
}
inline bool Spend(std::uint64_t cost) noexcept {
    if(!requested.load(std::memory_order_acquire)) return false;
    auto balance=amount.load(std::memory_order_relaxed);
    while(balance>=cost) {
        if(amount.compare_exchange_weak(balance,balance-cost,std::memory_order_acq_rel)) return true;
    }
    return false;
}
inline bool Parse(const char* text,std::uint64_t& value) noexcept {
    if(!text || !*text) return false;
    std::uint64_t parsed=0;
    for(std::size_t i=0;text[i];++i) {
        if(i>=20 || text[i]<'0' || text[i]>'9') return false;
        const auto digit=static_cast<unsigned>(text[i]-'0');
        if(parsed>(std::numeric_limits<std::uint64_t>::max()-digit)/10) return false;
        parsed=parsed*10+digit;
    }
    value=parsed;return true;
}
inline std::array<char,21> Decimal(std::uint64_t value) noexcept {
    std::array<char,21> output{},reverse{};
    std::size_t count=0;
    do {reverse[count++]=static_cast<char>('0'+value%10);value/=10;} while(value);
    for(std::size_t i=0;i<count;++i) output[i]=reverse[count-i-1];
    return output;
}
bool Install(Address base,StringAllocator allocator=nullptr);
}

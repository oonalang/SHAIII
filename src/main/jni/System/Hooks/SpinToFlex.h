#pragma once
#include <atomic>
#include <cstdint>

namespace spin_flex {
using Address=std::uintptr_t;
using Method=const void*;
inline std::atomic<bool> requested{false},available{false};
inline void Publish(bool enabled) noexcept {requested.store(enabled,std::memory_order_release);}
struct Services {
    Address (*objectNew)(Address)=nullptr;
    Address (*arrayNew)(Address,std::uintptr_t)=nullptr;
    void (*barrier)(Address)=nullptr;
    void (*propConstructor)(Address,Method)=nullptr;
    Address (*propClass)()=nullptr;
    Address (*eventAlloc)(void*,Method)=nullptr;
    void (*eventCreate)(Address,std::uint32_t,int,bool,Address,Method)=nullptr;
    void (*eventRecycle)(void*,Address,Method)=nullptr;
    Address (*currentBox)(void*,Method)=nullptr;
    void (*reveal)(Address,Address,Method)=nullptr;
    bool (*executable)(Address)=nullptr;
};
bool Install(Address base,const Services* services=nullptr);
}

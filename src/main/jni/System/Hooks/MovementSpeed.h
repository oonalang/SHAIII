#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>

namespace movement_speed {
inline constexpr float minimum=.5f,maximum=50.f;
inline std::atomic<float> requested{1.f};
inline float Normalize(bool enabled,float value) noexcept {
    return enabled && std::isfinite(value) && value>0?std::clamp(value,minimum,maximum):1.f;
}
inline float Publish(bool enabled,float value) noexcept {
    const float next=Normalize(enabled,value);
    requested.store(next,std::memory_order_release);return next;
}
inline float Read() noexcept {return requested.load(std::memory_order_acquire);}
struct TimeState {
    float applied=1.f;
    template<class Setter> void Apply(float target,Setter set) {
        if(std::fabs(target-applied)<=.001f) return;
        set(target);applied=target;
    }
};
}

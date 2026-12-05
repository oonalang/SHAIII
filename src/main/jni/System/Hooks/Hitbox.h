#pragma once
#include <atomic>
#include <cstdint>

namespace buyer_donor {
enum class State : unsigned { Waiting, Ready, Unsupported, Failed };
inline std::atomic<State> hitState{State::Waiting}, redState{State::Waiting};
inline std::atomic<bool> hitRequested{false}, redRequested{false};
#if defined(STUDIO_STANDALONE_PREVIEW)
inline void Install(std::uintptr_t) noexcept {}
inline void Update(bool, bool, bool) noexcept {}
#else
void Install(std::uintptr_t base) noexcept;
void Update(bool hit, bool red, bool authorized) noexcept;
#endif
inline bool Pending() noexcept {
    return hitState.load()==State::Waiting || redState.load()==State::Waiting;
}
}

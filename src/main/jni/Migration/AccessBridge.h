#pragma once
#include <atomic>
namespace migration {
inline std::atomic<bool> authorized{false};
}

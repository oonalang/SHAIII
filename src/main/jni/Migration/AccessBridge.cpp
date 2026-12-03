#include "AccessBridge.h"
#include "../Security/Access.h"
#include <time.h>
namespace license {
bool Allows(Capability capability) noexcept {
    const auto requested = static_cast<std::uint32_t>(capability);
    return requested && !(requested & ~allCapabilities) && migration::authorized.load(std::memory_order_acquire);
}
std::uint64_t BootMillis() noexcept {
    timespec value{};
    if (clock_gettime(CLOCK_BOOTTIME, &value) != 0) return 0;
    return std::uint64_t(value.tv_sec) * 1000 + std::uint64_t(value.tv_nsec) / 1000000;
}
}

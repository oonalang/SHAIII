#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <elf.h>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <vector>

struct Vector2 { float x, y; };
struct Vector3 { float x, y, z; };
#include "../src/main/jni/System/Hooks/Pickup.h"

float menu[4]{.6f, .4f, .9f, 1.f};
bool isJumpAdjustmentEnabled = false, SnowB = false, isSpeedHackEnabled = false;
float jumpHeightMultiplier = 1.f, SnowBsize = 0.f, speedHackMultiplier = 1.f;

using Manager = std::array<unsigned char, 0x80>;

static void Float(Manager& manager, std::size_t offset, float value) {
    std::memcpy(manager.data() + offset, &value, sizeof(value));
}

static Manager Stock() {
    Manager manager{};
    manager.fill(0x5a);
    Float(manager, pickup::scanIntervalOffset, .4f);
    Float(manager, pickup::horizontalRangeOffset, 4.f);
    Float(manager, pickup::verticalRangeOffset, 1.5f);
    return manager;
}

static void Overrides() {
    using namespace pickup;
    auto manager = Stock();
    const auto before = manager;
    bool reachable = false;
    const auto checkDistance = [&] { reachable = 9.f <= Field<float>(manager.data(), horizontalRangeOffset); };
    Invoke(manager.data(), {}, checkDistance);
    assert(!reachable);
    Invoke(manager.data(), {false, 2.f}, checkDistance);
    assert(reachable && manager == before);
    Invoke(manager.data(), {}, checkDistance);
    assert(!reachable);
    int calls = 0;
    for (float range : {1.f, 1.25f, 2.f, 3.f}) {
        for (bool fast : {false, true}) {
            for (int repeat = 0; repeat < 3; ++repeat) {
                Invoke(manager.data(), {fast, range}, [&] {
                    ++calls;
                    assert(std::fabs(Field<float>(manager.data(), horizontalRangeOffset) - 4.f * range * range) < .00001f);
                    assert(std::fabs(Field<float>(manager.data(), verticalRangeOffset) - 1.5f * range) < .00001f);
                    assert(Field<float>(manager.data(), scanIntervalOffset) == (fast ? fastInterval : .4f));
                    assert(std::memcmp(manager.data(), before.data(), scanIntervalOffset) == 0);
                    assert(std::memcmp(manager.data() + verticalRangeOffset + 4,
                        before.data() + verticalRangeOffset + 4, manager.size() - verticalRangeOffset - 4) == 0);
                });
                assert(manager == before && !activeManager);
            }
        }
    }
    assert(calls == 24);
    auto other = Stock();
    Invoke(manager.data(), {true, 2.f}, [&] {
        Invoke(manager.data(), {true, 3.f}, [&] {
            assert(Field<float>(manager.data(), horizontalRangeOffset) == 16.f);
        });
        Invoke(other.data(), {true, 3.f}, [&] { assert(other == before); });
        assert(activeManager == manager.data());
    });
    assert(manager == before && other == before && !activeManager);
    try {
        Invoke(manager.data(), {true, 2.f}, [] { throw std::runtime_error("fixture"); });
        assert(false);
    } catch (const std::runtime_error&) {
        assert(manager == before && !activeManager);
    }
    Invoke(manager.data(), {true, 2.f}, [&] {
        Float(manager, horizontalRangeOffset, 12.f);
        Float(manager, scanIntervalOffset, .8f);
    });
    assert(Field<float>(manager.data(), horizontalRangeOffset) == 12.f);
    assert(Field<float>(manager.data(), scanIntervalOffset) == .8f);
    assert(Field<float>(manager.data(), verticalRangeOffset) == 1.5f);
    Invoke(nullptr, {true, 3.f}, [&] { ++calls; });
    assert(calls == 25);

    const float huge = std::numeric_limits<float>::max();
    assert(ScaleLimit(huge, 9.f) == huge && ScaleLimit(-1.f, 9.f) == -1.f);
    assert(ScaleLimit(0.f, 9.f) == 0.f && std::isnan(ScaleLimit(NAN, 9.f)));
    assert(PickupInterval(.01f, true) == .01f && PickupInterval(0.f, true) == 0.f);
    assert(PickupInterval(-1.f, true) == -1.f && std::isnan(PickupInterval(NAN, true)));
    assert(PickupInterval(.4f, false) == .4f);
    assert(NormalizeRange(-2.f) == 1.f && NormalizeRange(99.f) == 3.f);
    assert(NormalizeRange(NAN) == 1.f && NormalizeRange(INFINITY) == 1.f);
    Publish(true, 2.37f);
    assert(Read().fast && Read().range == 2.37f);
    Publish(false, INFINITY);
    assert(!Read().Active() && Read().range == 1.f);
    std::puts("Pickup overrides passed for squared radius, timing, restoration, nested calls and invalid limits");
}

int main() {Overrides();}

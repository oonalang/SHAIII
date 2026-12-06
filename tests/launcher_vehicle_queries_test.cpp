#include "../src/main/jni/Trigger/NativeQueries.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <sys/mman.h>
#include <chrono>
#include <cstdio>

using Address = std::uintptr_t;
using Point = PhantomTrigger::Point3;
template<std::size_t Size> using Block = std::array<unsigned char, Size>;
template<class T, std::size_t Size> static void Put(Block<Size>& block, std::size_t offset, T value) {
    assert(offset + sizeof(value) <= block.size());
    std::memcpy(block.data() + offset, &value, sizeof(value));
}
template<class T> static T Get(Address address, std::size_t offset) {
    T value{};
    std::memcpy(&value, reinterpret_cast<void*>(address + offset), sizeof(value));
    return value;
}
template<class T> static Address At(T& object) { return reinterpret_cast<Address>(&object); }

struct Library {
    static constexpr std::size_t size = 0x8020000;
    unsigned char* memory = static_cast<unsigned char*>(mmap(nullptr, size,
        PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
    Library() { assert(memory != MAP_FAILED); }
    ~Library() { munmap(memory, size); }
    Address Base() const { return reinterpret_cast<Address>(memory); }
    template<class Function> void Bind(Address offset, Function function) {
        const auto target = reinterpret_cast<Address>(function);
        auto* code = memory + offset;
#if defined(__x86_64__)
        const unsigned char prefix[]{0x48, 0xb8};
        const unsigned char suffix[]{0xff, 0xe0};
        std::memcpy(code, prefix, sizeof(prefix));
        std::memcpy(code + 2, &target, sizeof(target));
        std::memcpy(code + 10, suffix, sizeof(suffix));
#elif defined(__aarch64__)
        const std::uint32_t instructions[]{0x58000050, 0xd61f0200};
        std::memcpy(code, instructions, sizeof(instructions));
        std::memcpy(code + 8, &target, sizeof(target));
#else
#error Unsupported native test architecture
#endif
        __builtin___clear_cache(reinterpret_cast<char*>(code), reinterpret_cast<char*>(code + 16));
    }
};
template<std::size_t Count> struct List {
    Block<0x20> list{};
    Block<0x20 + Count * sizeof(Address)> items{};
    explicit List(std::array<Address, Count> values) {
        Put(list, 0x10, At(items));
        Put(list, 0x18, static_cast<int>(Count));
        Put(items, 0x18, std::uint64_t{Count});
        std::memcpy(items.data() + 0x20, values.data(), Count * sizeof(Address));
    }
};
static int camera;
static Address mpPawn = 0, brPawn = 0;
static int vehicleCenters = 0;
static Address MpPawn(void*, const void*) { return mpPawn; }
static Address BrPawn(void*, const void*) { return brPawn; }
static void* Camera(void*, const void*) { return &camera; }
static Point Viewport(void*, Point, const void*) { return {100, 100, 0}; }
static Point Project(void*, Point point, const void*) { return point; }
static Point Transform(void* object, const void*) { return Get<Point>(reinterpret_cast<Address>(object), 0); }
static Point VehicleCenter(void* object, const void*) {
    ++vehicleCenters;
    return Get<Point>(reinterpret_cast<Address>(object), 0x40);
}
static bool VehicleAlive(void* object, const void*) {
    const auto info = Get<Address>(reinterpret_cast<Address>(object), 0x78);
    const auto health = Get<float>(info, 0x34);
    return std::isfinite(health) && health > 0;
}

int main(int argc,char** argv) {
    using namespace PhantomTrigger;
    Library library;
    library.Bind(0x52D5CDC, Camera);
    library.Bind(0x52D5AC8, Viewport);
    library.Bind(0x52D5820, Project);
    library.Bind(0x532DF40, Transform);
    library.Bind(0x6700AF4, VehicleCenter);
    library.Bind(0x670D614, VehicleAlive);
    library.Bind(0x8012814, MpPawn);
    library.Bind(0x8016060, BrPawn);
    Block<0x220> match{};
    Block<0x650> local{}, enemy{}, teammate{};
    Block<0x70> localInfo{}, enemyInfo{}, teammateInfo{};
    Block<0x10> bone{};
    Put(local, 0x78, At(localInfo));Put(localInfo, 0x58, 1);
    Put(enemy, 0x78, At(enemyInfo));Put(enemyInfo, 0x34, 100.f);Put(enemyInfo, 0x58, 2);
    Put(enemy, 0x550, true);Put(enemy, 0x310, At(bone));Put(bone, 0, Point{110, 100, 10});
    Put(teammate, 0x78, At(teammateInfo));Put(teammateInfo, 0x34, 100.f);Put(teammateInfo, 0x58, 1);
    List<1> enemies({At(enemy)}), friends({At(teammate)});
    Put(match, 0x178, At(enemies.list));Put(match, 0x170, At(friends.list));
    const std::array<const char*, 7> types{"Ground", "Boat", "Helicopter", "JetFighter", "Hovercraft", "Drone", "Skis"};
    std::array<Block<0x300>, 7> vehicles{};
    std::array<Block<0x70>, 7> vehicleInfo{};
    std::array<Address, 7> addresses{};
    for (std::size_t i = 0; i < vehicles.size(); ++i) {
        addresses[i] = At(vehicles[i]);
        Put(vehicles[i], 0x78, At(vehicleInfo[i]));
        Put(vehicleInfo[i], 0x34, 100.f);
        Put(vehicleInfo[i], 0x58, 2);
        Put(vehicles[i], 0x40, Point{500, 100, 10});
        Put(vehicles[i], 0x10, types[i]);
    }
    List<7> allVehicles(addresses);
    Put(match, 0x1A0, At(allVehicles.list));
    const auto base = library.Base(), game = At(match), pawn = At(local);
    mpPawn = pawn;
    assert(NativeAutoTrackPawn(base) == pawn);
    brPawn = At(teammate);
    assert(NativeAutoTrackPawn(base) == pawn);
    mpPawn=0;assert(NativeAutoTrackPawn(base)==brPawn);mpPawn=pawn;
    brPawn = 0;
    assert(NativeAutoTrackPawn(base) == pawn);
    for (std::size_t i = 0; i < vehicles.size(); ++i) {
        Put(vehicles[i], 0x40, Point{110, 100, 10});
        assert(NativeLauncherTargetInFov(base, game, pawn, 25, TrackingTargets::Vehicles) == addresses[i]);
        assert(NativeLauncherTargetEligible(base, game, pawn, addresses[i], 25, TrackingTargets::Vehicles));
        Point point{};
        assert(NativeLauncherTargetPoint(base, game, addresses[i], point) && point.x == 110 && point.y == 100);
        Put(vehicles[i], 0x40, Point{500, 100, 10});
    }
    Put(vehicles[0], 0x40, Point{125, 100, 10});
    Put(vehicles[1], 0x40, Point{120, 100, 10});
    assert(NativeLauncherTargetInFov(base, game, pawn, 50, TrackingTargets::Vehicles) == addresses[1]);
    assert(NativeLauncherTargetInFov(base, game, pawn, 50, TrackingTargets::Both) == At(enemy));
    assert(NativeLauncherTargetInFov(base, game, pawn, 10, TrackingTargets::Players) == At(enemy));
    assert(NativeLauncherTargetInFov(base, game, pawn, 9, TrackingTargets::Both) == 0);
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 24, TrackingTargets::Vehicles));
    assert(NativeLauncherTargetEligible(base, game, pawn, addresses[0], 25, TrackingTargets::Vehicles));
    assert(!NativeLauncherTargetEligible(base, game, pawn, At(enemy), 50, TrackingTargets::Vehicles));
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 50, TrackingTargets::Players));
    Put(match, 0x178, Address{0});
    assert(NativeLauncherTargetInFov(base, game, pawn, 50, TrackingTargets::Vehicles) == addresses[1]);
    Put(match, 0x178, At(enemies.list));
    Put(vehicleInfo[1], 0x34, 0.f);
    assert(NativeLauncherTargetInFov(base, game, pawn, 50, TrackingTargets::Vehicles) == addresses[0]);
    Put(vehicleInfo[0], 0x58, 1);
    assert(NativeLauncherTargetInFov(base, game, pawn, 50, TrackingTargets::Vehicles) == 0);
    Put(vehicleInfo[0], 0x58, 0);
    assert(NativeLauncherTargetInFov(base, game, pawn, 50, TrackingTargets::Vehicles) == addresses[0]);
    Put(local, 0x348, addresses[0]);
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 50, TrackingTargets::Vehicles));
    Put(local, 0x348, Address{0});
    Put(local, 0x340, addresses[0]);
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 50, TrackingTargets::Vehicles));
    Put(local, 0x340, Address{0});
    Block<0x68> seat{};
    Block<0x28> seats{};
    Put(seats, 0x18, std::uint64_t{1});Put(seats, 0x20, At(seat));
    Put(vehicles[0], 0x2E0, At(seats));Put(seat, 0x30, At(teammate));
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 50, TrackingTargets::Vehicles));
    Put(seat, 0x30, Address{0});Put(seat, 0x58, pawn);
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 50, TrackingTargets::Vehicles));
    Put(seat, 0x58, At(enemy));
    assert(NativeLauncherTargetEligible(base, game, pawn, addresses[0], 50, TrackingTargets::Vehicles));
    Put(seats, 0x18, std::uint64_t{4097});
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 50, TrackingTargets::Vehicles));
    Put(vehicles[0], 0x2E0, Address{0});
    Put(vehicles[0], 0x40, Point{125, 100, -1});
    assert(!NativeLauncherTargetEligible(base, game, pawn, addresses[0], 0, TrackingTargets::Vehicles));
    Put(vehicles[0], 0x40, Point{125, 100, 10});
    assert(NativeLauncherTargetEligible(base, game, pawn, addresses[0], 0, TrackingTargets::Vehicles));
    AutoTrackContext context{base, game, pawn, 50, TrackingTargets::Both, 1000};
    vehicleCenters = 0;
    assert(NativeAutoTrackTarget(context) == At(enemy));
    const int scanned = vehicleCenters;
    assert(scanned > 1);
    for (int i = 0; i < 10; ++i) assert(NativeAutoTrackTarget(context) == At(enemy));
    assert(vehicleCenters == scanned);
    context.nowMillis += 16;
    assert(NativeAutoTrackTarget(context) == At(enemy) && vehicleCenters > scanned);
    context.targets = TrackingTargets::Vehicles;
    assert(NativeAutoTrackTarget(context) == addresses[0]);
    context.fov = 24;
    assert(NativeAutoTrackTarget(context) == 0);
    context.fov = 50;
    assert(NativeAutoTrackTarget(context) == addresses[0]);
    Put(vehicleInfo[0], 0x34, 0.f);
    assert(NativeAutoTrackTarget(context) == 0);
    context.match = 0;
    assert(NativeAutoTrackTarget(context) == 0);
    Put(allVehicles.list, 0x18, -1);
    assert(NativeLauncherTargetInFov(base, game, pawn, 0, TrackingTargets::Vehicles) == 0);
    Put(allVehicles.list, 0x18, 7);
    Put(allVehicles.items, 0x18, std::uint64_t{1});
    assert(NativeLauncherTargetInFov(base, game, pawn, 0, TrackingTargets::Vehicles) == 0);
    if(argc>1 && std::strcmp(argv[1],"--benchmark")==0) {
        Put(allVehicles.items,0x18,std::uint64_t{7});Put(vehicleInfo[0],0x34,100.f);
        std::array<Address,256> crowded{};crowded.fill(At(enemy));
        List<256> crowdedEnemies(crowded);Put(match,0x178,At(crowdedEnemies.list));
        const auto started=std::chrono::steady_clock::now();Address observed=0;
        for(int frame=0;frame<1000;++frame) observed=NativeLauncherTargetInFov(base,game,pawn,50,TrackingTargets::Both);
        assert(observed==At(enemy));
        std::printf("1000 scans, 256 player entries + 7 vehicles: %.3f ms\n",
            std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count());
    }
}

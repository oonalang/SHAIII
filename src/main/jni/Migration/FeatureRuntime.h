#pragma once
#include "AccessBridge.h"
#include "../Trigger/NativeProfile.h"
#include "../Trigger/NativeDriver.h"
#include "../Trigger/TriggerRuntime.h"
#include "../System/Hooks/Pickup.h"
#include "../System/Hooks/SlideFatigue.h"
#include "../System/Hooks/Hitbox.h"
#include "../System/Hooks/LauncherTracking.h"
#include "../BlueprintTierFilter.h"
#include <atomic>
#include <thread>
#include <chrono>

namespace migration {
inline std::atomic<bool> utilitiesReady{false}, installing{false};
inline bool attempted = false;
#ifndef STUDIO_STANDALONE_PREVIEW
inline MemoryPatch crouchPatch;
inline void Start(std::uintptr_t base) {
    if (!base || !authorized.load() || installing.exchange(true)) return;
    std::thread([base] {
        const auto install = [](void* at, void* replacement, void** original) {
            DobbyHook(at, replacement, original);
        };
        for (unsigned i = 0; i < 80 && authorized.load(); ++i) {
            if (!utilitiesReady.load()) {
                const char* failure = nullptr;
                if (PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,
                    pickup::profile.data(), pickup::profile.size(), failure)) {
                    crouchPatch = MemoryPatch::createWithHex("libunity.so", 0x54A83A4,
                        "00 00 80 D2 C0 03 5F D6");
                    utilitiesReady.store(crouchPatch.isValid(), std::memory_order_release);
                    BlueprintEquipment::Install();
                }
            }
            pickup::Install(base, install);
            const bool launcherReady = launcher_tracking::Install(base);
            buyer_donor::Install(base);
            if (utilitiesReady.load() && pickup::available.load() &&
                (!launcher_tracking::Read().enabled || launcherReady) && !buyer_donor::Pending()) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
        installing = false;
    }).detach();
}
#else
inline void Start(std::uintptr_t) {}
#endif

inline void Tick(std::uintptr_t base, bool validSession) {
    validSession=validSession && license::Allows(license::Capability::Features);
    const bool previous = authorized.exchange(validSession);
    buyer_donor::Update(Config.ExtraMenu.Hit,Config.ExtraMenu.Red,validSession);
    pickup::Publish(Config.ExtraMenu.FastPickup, Config.ExtraMenu.PickupRange);
    launcher_tracking::Publish(Config.Aim.LauncherTracking, Config.Aim.size,
        static_cast<launcher_tracking::Targets>(Config.Aim.LauncherTargets + 1));
    if (validSession && (!attempted || !previous)) {attempted = true; Start(base);}
    if (validSession && Config.Aim.LauncherTracking && !launcher_tracking::available.load()) Start(base);
#ifndef STUDIO_STANDALONE_PREVIEW
    static bool patched = false;
    const bool requested = validSession && Config.ExtraMenu.NoCrouch && utilitiesReady.load(std::memory_order_acquire);
    if (patched != requested) {
        if (requested) crouchPatch.Modify(); else crouchPatch.Restore();
        patched = requested;
    }
    if (validSession) BlueprintEquipment::ApplyPending();
#endif
}
}

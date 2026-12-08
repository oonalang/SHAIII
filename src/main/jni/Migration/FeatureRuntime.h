#pragma once
#include "AccessBridge.h"
#include "../Trigger/NativeProfile.h"
#include "../Trigger/NativeDriver.h"
#include "../Trigger/TriggerRuntime.h"
#include "../System/Hooks/Pickup.h"
#include "../System/Hooks/SlideFatigue.h"
#include "../System/Hooks/Hitbox.h"
#include "../System/Hooks/LauncherTracking.h"
#include "../System/Hooks/RecoveryTiming.h"
#include "../System/Hooks/FrameRate.h"
#include "../System/Hooks/CurrencyDisplay.h"
#include "../System/Hooks/SpinToFlex.h"
#include "../BlueprintTierFilter.h"
#include <atomic>
#include <thread>
#include <chrono>

namespace migration {
inline std::atomic<bool> noSprintRequested{false};
inline std::atomic<bool> utilitiesReady{false}, installing{false};
inline bool attempted = false;
inline float (*originalSprintDelay)(void*, const void*) = nullptr;
inline float SprintDelay(void* instance, const void* metadata) {
    if (instance && license::Allows(license::Capability::Features) && noSprintRequested.load()) return .00001f;
    return originalSprintDelay ? originalSprintDelay(instance, metadata) : 0.f;
}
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
                    if (!originalSprintDelay)
                        install(reinterpret_cast<void*>(base + 0x54C9924),
                            reinterpret_cast<void*>(SprintDelay), reinterpret_cast<void**>(&originalSprintDelay));
                    crouchPatch = MemoryPatch::createWithHex("libunity.so", 0x54A83A4,
                        "00 00 80 D2 C0 03 5F D6");
                    utilitiesReady.store(originalSprintDelay && crouchPatch.isValid(), std::memory_order_release);
                    BlueprintEquipment::Install();
                }
            }
            slide_fatigue::Install(base, install);
            pickup::Install(base, install);
            hitbox::Install(base, install);
            const bool launcherReady = launcher_tracking::Install(base);
            const bool recoveryReady = recovery_timing::Install(base);
            const bool currencyReady = currency_display::Install(base);
            spin_flex::Install(base);
            const bool frameReady = frame_rate::Install(base,[](void* at,void* replacement,void** original) {return DobbyHook(at,replacement,original);});
            const bool triggerReady = PhantomTrigger::InitializeNativeTrigger(base);
            if (triggerReady && utilitiesReady.load() && slide_fatigue::available.load() &&
                pickup::available.load() && hitbox::available.load() && !hitbox::NeedsProbe() &&
                (!launcher_tracking::Read().enabled || launcherReady) &&
                (!recovery_timing::Requested() || recoveryReady) && (!frame_rate::Read().Active() || frameReady) &&
                (!currency_display::requested.load() || currencyReady)) break;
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
    noSprintRequested = Config.ExtraMenu.NoSprintFire;
    slide_fatigue::Publish(Config.ExtraMenu.NoSlideFatigue);
    pickup::Publish(Config.ExtraMenu.FastPickup, Config.ExtraMenu.PickupRange);
    hitbox::Publish(Config.ExtraMenu.Hit, Config.ExtraMenu.HitboxScale);
    launcher_tracking::Publish(Config.Aim.LauncherTracking, Config.Aim.size,
        static_cast<launcher_tracking::Targets>(Config.Aim.LauncherTargets + 1));
    recovery_timing::Publish(validSession && Config.ExtraMenu.Revive, validSession && Config.ExtraMenu.Medicine,
        validSession && Config.ExtraMenu.FastArmorPlate);
    frame_rate::Publish(frame_rate::MaximumOptions(validSession && Config.ExtraMenu.MaxFrameRate));
    currency_display::Publish(validSession && Config.ExtraMenu.UnlimitedCP,Config.ExtraMenu.CPDisplayAmount);
    spin_flex::Publish(Config.ExtraMenu.SpinToFlex);
    if (validSession && (!attempted || !previous)) {attempted = true; Start(base);}
    if (validSession && Config.Aim.LauncherTracking && !launcher_tracking::available.load()) Start(base);
    if (validSession && recovery_timing::Requested() && !recovery_timing::available.load()) Start(base);
    if (validSession && frame_rate::Read().Active() && !frame_rate::available.load()) Start(base);
    if (validSession && currency_display::requested.load() && !currency_display::available.load()) Start(base);
    static auto nextSpinAttempt=std::chrono::steady_clock::time_point{};
    if(validSession && !spin_flex::available.load() && !installing.load() &&
        std::chrono::steady_clock::now()>=nextSpinAttempt) {
        nextSpinAttempt=std::chrono::steady_clock::now()+std::chrono::seconds(5);Start(base);
    }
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

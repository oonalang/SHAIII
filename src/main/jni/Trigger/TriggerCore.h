#pragma once

#include <cstdint>

namespace PhantomTrigger {

enum class Mode : std::uint8_t { Both, ADSOnly };
enum class DelayMode : std::uint8_t { Custom, Randomized };
inline constexpr int MaxDelayMs = 1000;
inline constexpr int UnsetDelayMin = -1;
inline constexpr int RandomDelayMinMs = 10;
inline constexpr int RandomDelayMaxMs = 30;


enum class FireMode : std::uint8_t {
    Unsupported,
    Automatic,
    Single,
    BurstAutomatic,
    BurstSingle,
    SingleRelease
};

struct Settings {
    bool enabled = false;
    Mode mode = Mode::Both;
    bool showDot = false;
    DelayMode delayMode = DelayMode::Custom;
    int delayMinMs = UnsetDelayMin;
    int delayMaxMs = 0;
};

inline void NormalizeDelay(Settings& settings) noexcept {
    if (settings.delayMode != DelayMode::Custom && settings.delayMode != DelayMode::Randomized)
        settings.delayMode = DelayMode::Custom;
    if (settings.delayMaxMs < 0) settings.delayMaxMs = 0;
    if (settings.delayMaxMs > MaxDelayMs) settings.delayMaxMs = MaxDelayMs;
    if (settings.delayMinMs < UnsetDelayMin) settings.delayMinMs = UnsetDelayMin;
    if (settings.delayMinMs > settings.delayMaxMs) settings.delayMinMs = settings.delayMaxMs;
}

struct DelayBounds { int minimum, maximum; };
inline DelayBounds GetDelayBounds(Settings settings) noexcept {
    NormalizeDelay(settings);
    if (settings.delayMode == DelayMode::Randomized)
        return {RandomDelayMinMs, RandomDelayMaxMs};
    return {settings.delayMinMs == UnsetDelayMin ? settings.delayMaxMs : settings.delayMinMs,
            settings.delayMaxMs};
}


struct ContextIdentity {
    std::uint64_t match = 0;
    std::uint64_t pawn = 0;
    std::uint64_t weapon = 0;
    std::uint64_t component = 0;
    std::uint64_t inputMode = 0;

    constexpr bool operator==(const ContextIdentity& other) const noexcept {
        return match == other.match && pawn == other.pawn &&
               weapon == other.weapon && component == other.component &&
               inputMode == other.inputMode;
    }

    constexpr bool operator!=(const ContextIdentity& other) const noexcept {
        return !(*this == other);
    }
};

struct Frame {
    ContextIdentity identity{};
    std::uint64_t updateId = 0;
    bool contextValid = false;
    bool bindingsReady = false;

    bool manualActive = false;
    bool aiming = false;
    bool fullyAimed = false;
    bool ammoAvailable = false;
    bool hardBlocked = false;

    bool targetValid = false;
    bool shotReady = false;
    bool readinessSampled = false;
    std::uint64_t shotSerial = 0;
    FireMode fireMode = FireMode::Unsupported;
    std::uint64_t nowMillis = 0;
    int clipAmmo = -1;
};

struct Intent {
    bool held = false;
    bool down = false;
    bool up = false;

    bool passthrough = true;
    bool commitRelease = false;
};



class Controller {
public:
    static constexpr std::uint64_t shotAcknowledgementTimeoutMillis = 500;
    bool HasOwnedInput() const noexcept { return phase_ == Phase::Held || phase_ == Phase::Primed; }
    bool HasOwnedInputFor(const ContextIdentity& identity) const noexcept {
        return hasContext_ && identity_ == identity && HasOwnedInput();
    }
    bool HasPendingShot() const noexcept { return phase_ == Phase::AwaitShot; }
    bool IsRearming() const noexcept { return phase_ == Phase::Rearm || phase_ == Phase::RejectedRelease; }
    bool NeedsReadinessObservation(const Frame& frame) const noexcept {
        return hasContext_ && identity_ == frame.identity &&
            (!hasUpdate_ || frame.updateId > lastUpdate_) &&
            fireMode_ == FireMode::SingleRelease && frame.fireMode == FireMode::SingleRelease &&
            (phase_ == Phase::AwaitShot || phase_ == Phase::Primed);
    }
    bool CanPrepareFollowup(const Frame& frame) const noexcept {
        return phase_ == Phase::AwaitShot && NeedsReadinessObservation(frame) &&
            frame.readinessSampled && ShotObserved(frame);
    }
    bool NeedsFreshTarget(const Frame& frame) const noexcept {
        if (!hasContext_ || identity_ != frame.identity) return true;
        if (hasUpdate_ && frame.updateId <= lastUpdate_) return false;
        if (phase_ == Phase::RejectedRelease) return false;
        if (phase_ == Phase::AwaitShot) return ShotObserved(frame) || ReadinessRecovered(frame);
        if (phase_ == Phase::Primed) return frame.readinessSampled && frame.shotReady;
        return !NeedsPressCleanup(frame);
    }
    bool RejectPendingShot(const Frame& observation) noexcept {
        if (!hasContext_ || identity_ != observation.identity ||
            phase_ != Phase::AwaitShot || ShotObserved(observation)) return false;
        phase_ = Phase::RejectedRelease;
        return true;
    }
    void Reset() noexcept {
        *this = Controller{};
    }

    Intent Step(const Settings& settings, const Frame& frame) noexcept {
        if (!hasContext_ || identity_ != frame.identity) {

            Reset();
            hasContext_ = true;
            identity_ = frame.identity;
            mode_ = settings.mode;
            fireMode_ = frame.fireMode;
        } else if (hasUpdate_ && frame.updateId <= lastUpdate_) {

            return {};
        }

        const bool prepareFollowup = CanPrepareFollowup(frame);
        hasUpdate_ = true;
        lastUpdate_ = frame.updateId;

        const bool modeChanged = mode_ != settings.mode ||
                                 fireMode_ != frame.fireMode;
        mode_ = settings.mode;
        fireMode_ = frame.fireMode;
        if (modeChanged) ResetDelay();

        if (frame.manualActive) {
            ResetDelay();

            phase_ = Phase::Idle;
            return {};
        }

        if (phase_ == Phase::RejectedRelease) {
            ResetDelay();
            phase_ = Phase::Rearm;
            return {};
        }

        if (phase_ == Phase::AwaitShot) {
            const bool canObserve = !modeChanged && StateEligible(settings, frame);
            if (!canObserve) observedNativeCooldown_ = false;
            if (ShotObserved(frame) || (canObserve && ReadinessRecovered(frame))) {
                phase_ = Phase::Rearm;
            } else if (AcknowledgementExpired(frame)) {
                phase_ = Phase::Rearm;
                return {false, false, false, false};
            } else {
                if (canObserve && frame.readinessSampled && !frame.shotReady)
                    observedNativeCooldown_ = true;
                return {};
            }
        }

        if (phase_ == Phase::Primed && (!frame.readinessSampled || !frame.shotReady)) {
            if (modeChanged || !StateEligible(settings, frame)) return ReleaseOwned();
            return {true, false, false, false};
        }

        if (NeedsPressCleanup(frame)) {
            phase_ = Phase::Rearm;
            return {false, false, true, false};
        }

        if ((modeChanged && IsOwned()) || !Eligible(settings, frame)) {
            return ReleaseOwned();
        }

        if (IsAutomatic(frame.fireMode)) {
            const bool wasHeld = IsOwned();
            if (!wasHeld) {
                if (!frame.shotReady) { ResetDelay(); return {}; }
                if (!DelayReady(settings, frame)) return {};
            }
            phase_ = Phase::Held;


            return {true, !wasHeld, false, false};
        }

        if (frame.fireMode == FireMode::SingleRelease && IsOwned()) {
            if (!frame.shotReady)
                return {true, false, false, false};
            RememberSubmission(frame);
            phase_ = Phase::AwaitShot;
            return {false, false, true, false, true};
        }

        if (phase_ == Phase::Held) {
            return {true, false, false, false};
        }



        if (phase_ == Phase::Rearm) {
            phase_ = Phase::Idle;
        }
        if (!frame.shotReady && !prepareFollowup) {
            ResetDelay();
            return {};
        }
        if (!DelayReady(settings, frame)) return {};

        RememberSubmission(frame);
        phase_ = frame.shotReady ? Phase::Held : Phase::Primed;
        return {true, true, false, false};
    }

private:
    enum class Phase : std::uint8_t { Idle, Held, Primed, AwaitShot, RejectedRelease, Rearm };

    bool ReadinessRecovered(const Frame& frame) const noexcept {
        return observedNativeCooldown_ && frame.readinessSampled && frame.shotReady &&
            fireMode_ == FireMode::SingleRelease && frame.fireMode == FireMode::SingleRelease;
    }

    bool NeedsPressCleanup(const Frame& frame) const noexcept {
        return phase_ == Phase::Held &&
            (frame.fireMode == FireMode::Single || frame.fireMode == FireMode::BurstSingle) &&
            (ShotObserved(frame) || AcknowledgementExpired(frame));
    }

    bool ShotObserved(const Frame& frame) const noexcept {
        return frame.shotSerial != submittedShotSerial_ ||
            (submittedClipAmmo_ >= 0 && frame.clipAmmo >= 0 && frame.clipAmmo < submittedClipAmmo_);
    }
    bool AcknowledgementExpired(const Frame& frame) const noexcept {
        return frame.nowMillis >= submittedMillis_ &&
            frame.nowMillis - submittedMillis_ >= shotAcknowledgementTimeoutMillis;
    }
    void RememberSubmission(const Frame& frame) noexcept {
        submittedShotSerial_ = frame.shotSerial;
        submittedMillis_ = frame.nowMillis;
        submittedClipAmmo_ = frame.clipAmmo;
        observedNativeCooldown_ = false;
    }

    static bool IsAutomatic(FireMode mode) noexcept {
        return mode == FireMode::Automatic || mode == FireMode::BurstAutomatic;
    }

    static bool IsSupported(FireMode mode) noexcept {
        return IsAutomatic(mode) || mode == FireMode::Single ||
               mode == FireMode::BurstSingle || mode == FireMode::SingleRelease;
    }

    static bool HoldEligible(const Settings& settings, const Frame& frame) noexcept {
        const bool validMode = settings.mode == Mode::Both ||
                               settings.mode == Mode::ADSOnly;
        return settings.enabled && validMode && frame.contextValid &&
               frame.bindingsReady && frame.ammoAvailable &&
               IsSupported(frame.fireMode);
    }

    static bool StateEligible(const Settings& settings, const Frame& frame) noexcept {
        const bool validMode = settings.mode == Mode::Both ||
                               settings.mode == Mode::ADSOnly;
        const bool adsReady = (settings.mode == Mode::Both ||
                               (frame.aiming && frame.fullyAimed)) &&
                              (frame.fireMode != FireMode::SingleRelease ||
                               (frame.aiming && frame.fullyAimed));
        return settings.enabled && validMode && frame.contextValid &&
               frame.bindingsReady && frame.ammoAvailable && !frame.hardBlocked &&
               IsSupported(frame.fireMode) && adsReady;
    }

    static bool Eligible(const Settings& settings, const Frame& frame) noexcept {
        return frame.targetValid && StateEligible(settings, frame);
    }

    bool IsOwned() const noexcept {
        return HasOwnedInput();
    }

    void ResetDelay() noexcept { delayPending_ = false; }

    bool DelayReady(const Settings& settings, const Frame& frame) noexcept {
        const auto bounds = GetDelayBounds(settings);
        if (bounds.maximum == 0) { ResetDelay(); return true; }
        if (!delayPending_ || bounds.minimum != delayBounds_.minimum ||
            bounds.maximum != delayBounds_.maximum || frame.nowMillis < delayStarted_) {
            delayPending_ = true;
            delayStarted_ = frame.nowMillis;
            delayBounds_ = bounds;
            std::uint64_t sample = frame.nowMillis ^ (frame.updateId * 0x9e3779b97f4a7c15ULL)
                ^ (++delaySerial_ * 0xbf58476d1ce4e5b9ULL);
            sample ^= sample >> 30;
            sample *= 0xbf58476d1ce4e5b9ULL;
            sample ^= sample >> 27;
            sample *= 0x94d049bb133111ebULL;
            sample ^= sample >> 31;
            delayWait_ = static_cast<std::uint64_t>(bounds.minimum) +
                sample % static_cast<std::uint64_t>(bounds.maximum - bounds.minimum + 1);
        }
        if (frame.nowMillis - delayStarted_ < delayWait_) return false;
        ResetDelay();
        return true;
    }

    Intent ReleaseOwned() noexcept {
        ResetDelay();
        const bool wasHeld = IsOwned();
        phase_ = Phase::Idle;
        return wasHeld ? Intent{false, false, true, false} : Intent{};
    }

    ContextIdentity identity_{};
    DelayBounds delayBounds_{0, 0};
    std::uint64_t delayStarted_ = 0, delayWait_ = 0, delaySerial_ = 0;
    bool delayPending_ = false;
    std::uint64_t lastUpdate_ = 0;
    std::uint64_t submittedShotSerial_ = 0;
    std::uint64_t submittedMillis_ = 0;
    int submittedClipAmmo_ = -1;
    Mode mode_ = Mode::Both;
    FireMode fireMode_ = FireMode::Unsupported;
    Phase phase_ = Phase::Idle;
    bool hasContext_ = false;
    bool hasUpdate_ = false;
    bool observedNativeCooldown_ = false;
};

}

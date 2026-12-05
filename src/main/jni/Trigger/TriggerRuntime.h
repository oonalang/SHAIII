#pragma once
namespace PhantomTrigger {
struct Settings {
    bool showDot = false;
};
inline Settings crosshairSettings{};
inline Settings GetSettings() noexcept { return crosshairSettings; }
inline void SetSettings(const Settings& settings) noexcept { crosshairSettings=settings; }
struct Point3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};
}

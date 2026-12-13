#pragma once

#include <cstdio>

namespace PixelUI {
enum class SourcePage { Visuals, Movement, Aim, Memory, Settings, Skins, Home, About, Build };

inline constexpr const char* SourcePageNames[]{
    "Visuals", "Movement", "Aim", "Memory", "Settings", "Skins", "Home", "About", "Build"
};

inline constexpr SourcePage SourceNavigation[]{
    SourcePage::Home, SourcePage::Visuals, SourcePage::Movement, SourcePage::Aim,
    SourcePage::Memory, SourcePage::Skins, SourcePage::Settings,
};

inline const char* PageName(SourcePage page) {
    return SourcePageNames[static_cast<int>(page)];
}

// The pages mirror UI/ApplicationUI.h using values owned by the preview.
template <typename View>
void DrawSourcePage(View& ui, SourcePage page) {
    switch (page) {
        case SourcePage::Visuals:
            ui.Card(0, "Overlay", [&] {
                ui.Toggle("Enable ESP");
                ui.Toggle("Player lines");
                ui.Toggle("Player boxes");
                ui.Toggle("Health");
                ui.Toggle("Names");
                ui.Toggle("Distance");
                ui.Toggle("Off-screen alerts");
                ui.Toggle("Vehicles");
                ui.Choice("ESP presentation", {"Old type", "Classic", "Modern"});
            });
            ui.Card(1, "Visibility", [&] {
                ui.Toggle("Spectate without delay");
                ui.Toggle("Wallhack glow");
                ui.Toggle("Multiplayer radar");
                ui.Toggle("Royale tags");
            });
            ui.Card(1, "Overlay colors", [&] {
                if (ui.Disclosure("Player colors")) {
                    ui.Color("Player box", {1, 0, 0});
                    ui.Color("Player line", {1, 0, 0});
                    ui.Color("Player name", {1, 0, 0});
                    ui.Color("Player health", {1, 0, 0});
                    ui.Color("Player distance", {1, 0, 0});
                }
                if (ui.Disclosure("Bot colors")) {
                    ui.Color("Bot box", {0, 1, 0});
                    ui.Color("Bot line", {0, 1, 0});
                    ui.Color("Bot name", {0, 1, 0});
                    ui.Color("Bot health", {0, 1, 0});
                    ui.Color("Bot distance", {0, 1, 0});
                }
            });
            break;
        case SourcePage::Movement:
            ui.Card(0, "Movement", [&] {
                ui.Toggle("No Crouch");
                ui.Toggle("No Sprint Fire Delay");
                ui.Toggle("No Slide Fatigue");
                if (ui.Toggle("Long slide")) ui.Slider("Slide range", 0, 30, 0);
                if (ui.Toggle("High jump")) {
                    ui.Slider("Jump multiplier", .5f, 5, 1, "%.1fx");
                } else {
                    ui.ResetNumber("Jump multiplier", 1);
                }
            });
            ui.Card(1, "Pickup", [&] {
                ui.Toggle("Fast Pickup");
                ui.Slider("Pickup Range", 1, 3, 1, "%.2fx");
            });
            ui.Card(1, "Travel", [&] {
                if (ui.Toggle("Snowboard boost")) ui.Slider("Boost", 0, 100, 0);
                if (ui.Toggle("Speed hack")) ui.Slider("Speed multiplier", .5f, 50, 1, "%.1fx");
            });
            break;
        case SourcePage::Aim:
            ui.Card(0, "Triggerbot", [&] {
                ui.Toggle("Triggerbot");
                ui.Choice("Triggerbot Mode", {"Both", "ADS Only"});
                if (ui.Toggle("Crosshair")) {
                    const int shape = ui.Choice("Crosshair style", {"Dot", "Cross", "Circle", "Circle and cross", "T-shape"});
                    ui.Slider("Crosshair size", 1, shape == 0 ? 12 : 32, 3, "%.0f px");
                    ui.Color("Crosshair color", {1, 1, 1});
                    if (ui.Disclosure("Crosshair adjustments")) {
                        if (shape != 0) {
                            if (shape != 2) ui.Slider("Crosshair gap", 0, 24, 3, "%.0f px");
                            ui.Slider("Crosshair thickness", 1, 8, 2, "%.1f px");
                            ui.Toggle("Center dot");
                        }
                        ui.Slider("Crosshair outline", 0, 5, 1, "%.1f px");
                        ui.Slider("Crosshair opacity", 10, 100, 100, "%.0f%%");
                        ui.Slider("Horizontal offset", -100, 100, 0, "%.0f px");
                        ui.Slider("Vertical offset", -100, 100, 0, "%.0f px");
                    }
                    if (ui.Button("Reset crosshair")) ui.ResetCrosshair();
                }
            });
            ui.Card(0, "Additional controls", [&] {
                ui.Toggle("Aimbot 360");
                ui.Toggle("Bullet track");
                if (ui.Toggle("Auto Track")) ui.Choice("Auto Track targets", {"Players", "Vehicles", "Players and vehicles"});
                ui.Toggle("Fast revival");
                ui.Toggle("Fast medicine");
                ui.Toggle("Fast armor plate");
            });
            ui.Card(1, "Assistance", [&] {
                ui.Toggle("Aimlock");
                ui.Slider("Smoothness", 0, 100, 0);
                ui.Slider("Field of view", 0, 500, 0);
                ui.Choice("Target", {"Head", "Chest"});
                ui.Choice("Activation", {"Always", "Fire", "Scope"});
            });
            break;
        case SourcePage::Memory:
            ui.Card(0, "Weapon handling", [&] {
                ui.Toggle("Weapon kinetic");
                ui.Toggle("No recoil");
                ui.Toggle("No spread");
                ui.Toggle("No reload");
                ui.Toggle("No scope");
                ui.Toggle("No switch");
                ui.Toggle("No shake");
                ui.Toggle("Unlimited bullets");
                ui.Toggle("No overheat");
                ui.Toggle("Long range");
                ui.Toggle("Instant shot");
                ui.Toggle("Quick firing");
            });
            ui.Card(1, "Hitbox", [&] {
                if (ui.Toggle("Adjustable Hitbox")) ui.Slider("Hitbox Size", 1, 5, 1, "%.2fx");
            });
            ui.Card(1, "Cod Points", [&] { ui.CodPoints(); });
            ui.Card(1, "Movement and items", [&] {
                ui.Toggle("Jet boost + slide");
                ui.Toggle("Long execute");
                ui.Toggle("No parachute");
                ui.Toggle("Sky diving speed");
                ui.Toggle("Two Gulag tickets");
                ui.Toggle("Jet boost + jump");
            });
            ui.Card(1, "Recording", [&] {
                ui.Toggle("HIDE RECORD", false);
                ui.Text("Recording exclusion is unavailable in the standalone preview.");
            });
            break;
        case SourcePage::Settings:
            ui.Card(0, "Blueprints", [&] {
                ui.Toggle("Equippable Blueprints");
                ui.Blueprints("Blueprint tiers", {"All blueprints", "Mythic", "Legendary", "Epic", "Common"});
            });
            ui.Card(1, "Workspace", [&] {
                ui.Color("Interface accent", {236.f / 255, 78.f / 255, 107.f / 255});
            });
            ui.Card(1, "Performance", [&] {
                ui.Toggle("Anti FPS drop");
                if (ui.Toggle("Maximum frame rate")) ui.Text("Requested ceiling: 99999 FPS");
                const float fps = ui.Fps();
                char value[48];
                std::snprintf(value, sizeof(value), "%.0f FPS  /  %.2f ms per frame", fps, fps > 0 ? 1000.f / fps : 0.f);
                ui.Text(value);
            });
            ui.Card(1, "Rendering", [&] {
                if (ui.Toggle("Stretch Screen")) ui.Slider("Stretch Aspect", .5f, 3.f, 2.f, "%.2f");
            });
            break;
        case SourcePage::Skins:
            ui.Card(0, "Weapon skins", [&] { ui.Skins(); }, true);
            break;
        case SourcePage::Home:
            ui.Card(0, "Your session", [&] { ui.Text("UI preview"); });
            ui.Card(0, "Quick access", [&] {
                for (const auto destination : SourceNavigation) {
                    if (destination != SourcePage::Home) ui.Route(PageName(destination), destination);
                }
                ui.Route("About", SourcePage::About);
            });
            ui.Card(1, "Device", [&] { ui.Device(); });
            break;
        case SourcePage::About:
            ui.Card(0, "SHAI", [&] {
                ui.Text("Your SHAI panel manages license keys, expiry, video and branding.");
                ui.Text("SHAI 1.1");
                ui.Route("Build details", SourcePage::Build);
            }, true);
            break;
        case SourcePage::Build:
            ui.Card(0, "SHAI 1.1", [&] { ui.Build(); });
            ui.Card(1, "Toolchain", [&] { ui.Toolchain(); });
            break;
    }
}
}

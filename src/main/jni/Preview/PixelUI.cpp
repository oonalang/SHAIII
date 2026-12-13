#include "PixelUI.h"
#include "PixelTheme.h"
#include "PixelSourcePages.h"
#include "ImGui/TouchScroll.h"
#include "ImGui/stb_image.h"
#include "UI/StudioFonts.h"
#include <GLES3/gl3.h>
#include <sys/sysinfo.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iterator>
#include <string>
#include <string_view>
#include <unordered_map>
#if defined(__ANDROID__)
#include <sys/system_properties.h>
#endif

extern "C" {
extern const unsigned char pixel_preview_mascot[];
extern const unsigned char pixel_preview_mascot_end[];
}

namespace PixelUI {
namespace {

enum class Access { Ready, Checking, Retry, SignedIn };
constexpr char DemoKey[] = "PIXEL";
constexpr float CheckDuration = .62f;

struct SwitchValue {
    bool enabled = false;
    float position = 0.f;
};

struct Fixture {
    std::unordered_map<std::string_view, SwitchValue> switches;
    std::unordered_map<std::string_view, float> numbers;
    std::unordered_map<std::string_view, int> choices;
    std::unordered_map<std::string_view, bool> sections;
    std::unordered_map<std::string_view, std::array<float, 3>> colors;
    unsigned blueprintTiers = 0;
    char codPoints[21]{};
    char skinSearch[96]{};
    bool focusSkinSearch = false;
};

struct State {
    Fixture fixture;
    SourcePage page = SourcePage::Home;
    bool panelOpen = true;
    Access access = Access::Ready;
    char demoKey[32]{};
    float checkProgress = 0.f;
    float loginReveal = 0.f;
    float panelReveal = 0.f;
    float pageReveal = 1.f;
    bool reduceMotion = false;
};

State state;
Fonts fonts;

ImU32 Accent() {
    const auto it = state.fixture.colors.find("Interface accent");
    if (it == state.fixture.colors.end()) return Coral;
    const auto& color = it->second;
    return ImGui::ColorConvertFloat4ToU32({color[0], color[1], color[2], 1});
}

void Navigate(SourcePage destination) {
    if (state.page == destination) return;
    state.page = destination;
    state.pageReveal = state.reduceMotion ? 1.f : 0.f;
    custom::touch::Cancel();
}

float Ease(float progress) {
    return progress * progress * (3.f - 2.f * progress);
}

float Reveal(float progress, bool open, float seconds) {
    if (state.reduceMotion) return open ? 1.f : 0.f;
    const float step = ImGui::GetIO().DeltaTime / seconds;
    return std::clamp(progress + (open ? step : -step), 0.f, 1.f);
}

void AdvancePresentation() {
    if (state.access == Access::Checking) {
        state.checkProgress = std::min(1.f, state.checkProgress + ImGui::GetIO().DeltaTime / CheckDuration);
        if (state.checkProgress >= 1.f) {
            state.access = std::strcmp(state.demoKey, DemoKey) == 0 ? Access::SignedIn : Access::Retry;
            std::memset(state.demoKey, 0, sizeof(state.demoKey));
            if (state.access == Access::SignedIn) {
                state.panelOpen = true;
                state.page = SourcePage::Home;
                state.pageReveal = 1.f;
            }
        }
    }
    const bool signedIn = state.access == Access::SignedIn;
    state.loginReveal = Reveal(state.loginReveal, !signedIn, .23f);
    state.panelReveal = Reveal(state.panelReveal, signedIn && state.panelOpen, .27f);
    state.pageReveal = Reveal(state.pageReveal, true, .16f);
}

struct HitState {
    bool pressed, hovered, focused;
};
HitState Hit(const Canvas& c, Rect r, const char* id) {
    ImGui::SetCursorScreenPos(c.Point(r.x, r.y));
    const bool pressed = ImGui::InvisibleButton(id, c.Size(r.w, r.h));
    return {pressed, ImGui::IsItemHovered(), ImGui::IsItemFocused()};
}

void Focus(const Canvas& c, Rect r, HitState hit) {
    if (hit.focused) c.Border(r.Inset(2), Coral, 2, 2);
}

void CutButton(const Canvas& c, Rect r, ImU32 fill, ImU32 border) {
    const ImVec2 xy[]{c.Point(r.x + 4, r.y), c.Point(r.x + r.w - 4, r.y),
        c.Point(r.x + r.w, r.y + 4), c.Point(r.x + r.w, r.y + r.h - 4),
        c.Point(r.x + r.w - 4, r.y + r.h), c.Point(r.x + 4, r.y + r.h),
        c.Point(r.x, r.y + r.h - 4), c.Point(r.x, r.y + 4)};
    c.draw->AddConvexPolyFilled(xy, 8, c.Tint(fill));
    c.draw->AddPolyline(xy, 8, c.Tint(border), ImDrawFlags_Closed, c.scale * 1.8f);
}

bool PaperButton(const Canvas& c, Rect r, Icon icon, const char* name, float fontSize = 17) {
    const HitState hit = Hit(c, r, name);
    CutButton(c, r, hit.hovered ? Cream : Paper, Ink);
    DrawIcon(c, icon, r.x + 10, r.y + (r.h - 20) / 2, 20, Ink);
    c.Text(r.x + 36, r.y + (r.h - fontSize) / 2, fontSize, name, Ink, fonts.bold);
    Focus(c, r, hit);
    return hit.pressed;
}

void SwitchArt(const Canvas& c, Rect r, bool enabled, float position) {
    const Rect track{r.x + r.w - 68, r.y + (r.h - 27) * .5f, 56, 27};
    CutButton(c, track.Shift(0, 2), Ink, Ink);
    CutButton(c, track, Violet, Ink);
    if (position > 0) {
        CutButton(c, track.Inset(1), Alpha(Accent(), static_cast<unsigned>(position * 255)), 0);
    }
    const Rect thumb{track.x + 4 + position * 28, track.y + 3, 20, 20};
    CutButton(c, thumb, Cream, enabled ? Wine : Plum);
    if (position > .35f) {
        DrawIcon(c, Icon::Check, thumb.x + 3, thumb.y + 3, 14, Alpha(Wine, static_cast<unsigned>(position * 255)));
    }
}

void AccessMotionToggle(const Canvas& c, Rect r) {
    const auto hit = Hit(c, r, "Reduce motion");
    if (hit.pressed) state.reduceMotion = !state.reduceMotion;
    if (hit.hovered) c.Fill(r.Inset(2), Alpha(Cream, 170));
    DrawIcon(c, Icon::Wave, r.x + 12, r.y + 13, 29, Ink);
    c.Text(r.x + 55, r.y + 8, 19, "Reduce motion", Ink, fonts.bold);
    c.Text(r.x + 55, r.y + 32, 14, "Skip interface transitions", Plum, fonts.body);
    SwitchArt(c, r, state.reduceMotion, state.reduceMotion ? 1.f : 0.f);
    Focus(c, r, hit);
}

void Brand(const Canvas& c, bool compact, bool showTagline = true) {
    constexpr const char* letters[][7]{
        {"01111","11000","11000","01110","00011","00011","11110"},
        {"11011","11011","11011","11111","11011","11011","11011"},
        {"01110","11011","11011","11111","11011","11011","11011"},
        {"11111","00100","00100","00100","00100","00100","11111"},
    };
    const float cell = compact ? 5 : 7;
    const float left = compact ? 24 : 81;
    const float top = compact ? 17 : 19;
    const auto mark = [&](float offset, ImU32 color) {
        for (int g = 0; g < 4; ++g) {
            for (int y = 0; y < 7; ++y) {
                for (int x = 0; x < 5; ++x) {
                    if (letters[g][y][x] == '0') continue;
                    const float px = left + (g * 6 + x + (6 - y) * .23f) * cell;
                    const float py = top + (y - g * .17f) * cell + offset;
                    c.Fill({px, py, cell + .2f, cell + .2f}, color);
                }
            }
        }
    };
    mark(4, Wine);
    mark(0, Cream);
    if (!compact) {
        c.Path({{35,24},{46,49},{78,35},{79,13},{64,29},{55,13},{53,35},{35,24}}, Cream, 3);
        c.Path({{44,57},{75,44},{52,63},{66,61},{47,77},{72,69}}, Coral, 2);
        c.Dot(35,24,2,Cream); c.Dot(55,13,2,Cream); c.Dot(79,13,2,Cream);
    }
    const float stampX = compact ? 160 : 286;
    const Rect stamp{stampX, compact ? 17.f : 24.f, compact ? 92.f : 119.f, compact ? 33.f : 43.f};
    c.Line(stampX - 19, stamp.y + stamp.h, stampX - 7, stamp.y + 1, Paper, 3);
    LabelTape(c, stamp, Coral, Rose, 93);
    c.Center(stamp, compact ? 23 : 30, "PIXEL", Ink, fonts.mono);
    if (showTagline) {
        c.Text(compact ? 25 : 101, compact ? 59 : 80, compact ? 13 : 15,
               "M O D U L E   I N T E R F A C E", Paper, fonts.mono);
    }
}

void AccessHeader(const Canvas& c, bool compact) {
    const float width = compact ? 512.f : 1280.f;
    const float bottom = compact ? 91.f : 104.f;
    if (!compact) Skyline(c, {425, 3, 420, 98});
    Brand(c, compact);

    const Rect badge{width - (compact ? 129.f : 311.f), compact ? 22.f : 29.f, compact ? 106.f : 160.f, 37};
    CutButton(c, badge, Night, Paper);
    c.Fill({badge.x + 11, badge.y + 13, 10, 10}, Lime);
    c.Center({badge.x + 20, badge.y, badge.w - 20, badge.h}, compact ? 15.f : 20.f, "PREVIEW", Lime, fonts.mono);

    if (!compact) {
        LabelTape(c, {829, 27, 122, 40}, Paper, Ink, 190);
        c.Center({829, 26, 122, 42}, 20, "v1.6.59", Ink, fonts.mono);
    }
    c.Path({{14,bottom + 4},{width * .2f,bottom},{width * .32f,bottom + 4},
            {width * .41f,bottom - 3},{width * .56f,bottom + 5},{width * .79f,bottom - 2},
            {width - 12,bottom + 3}}, Mauve, 1.5f);
}

void AccessArtwork(const Canvas& c, Rect r, bool compact, int grain) {
    Page(c, r, 727, grain / 2);
    const Rect print = r.Inset(12);
    c.Fill(print, Night);
    c.Border(print, Plum, 3);
    c.Clip(print);
    Skyline(c, {print.x + 4, print.y + 4, compact ? print.w * .68f : print.w - 8, compact ? 87.f : 130.f});
    Speckle(c, print.Inset(5), 872, Alpha(Mauve, 48), 190);
    const float floatY = state.reduceMotion ? 0.f : std::sin(static_cast<float>(ImGui::GetTime()) * 2.1f) * 2.f;
    const float side = compact ? 158.f : r.w - 31;
    const float x = compact ? print.x + print.w - side + 1 : r.x + 14;
    const float y = print.y + print.h - side + (compact ? 15.f : 3.f) + floatY;
    Diamond(c, x + 22, print.y + (compact ? 90 : 149), 7, Coral);
    Diamond(c, x + 42, print.y + (compact ? 76 : 133), 4, Paper);
    Mascot(c, {x, y, side, side});
    c.draw->PopClipRect();
    LabelTape(c, {r.x + 16, r.y - 7, 47, 21}, Mauve, Ink, 281);
}

void AccessCard(const Canvas& c, Rect r, int grain, bool leaving) {
    Page(c, r, 682, grain);
    const Rect heading{r.x + 12, r.y - 14, 241, 62};
    LabelTape(c, heading, Night, Cream, 252);
    DrawIcon(c, Icon::Lock, heading.x + 13, heading.y + 11, 37, Coral);
    c.Text(heading.x + 66, heading.y + 14, 34, "SIGN IN", Cream, fonts.bold);
    const float x = r.x + 25;
    const float width = r.w - 50;
    c.Text(x, r.y + 69, 18, "Enter the demo key to open the preview.", Ink, fonts.body);
    c.Text(x, r.y + 110, 16, "DEMO KEY", Plum, fonts.mono);

    const bool checking = state.access == Access::Checking;
    ImGui::BeginDisabled(checking || leaving);
    const Rect input{x, r.y + 137, width, 44};
    ImGui::SetCursorScreenPos(c.Point(input.x, input.y));
    ImGui::SetNextItemWidth(input.w * c.scale);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, c.Size(12, 13));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, Night);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Ink);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Ink);
    const bool enter = ImGui::InputText("##demo-key", state.demoKey, sizeof(state.demoKey),
        ImGuiInputTextFlags_CharsUppercase | ImGuiInputTextFlags_CharsNoBlank | ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    c.Border(input, ImGui::IsItemActive() ? Coral : Plum, 2, 2);

    const Rect fill{x, r.y + 202, width * .49f, 43};
    if (PaperButton(c, fill, Icon::Plus, "Use demo key", 16)) {
        std::memcpy(state.demoKey, DemoKey, sizeof(DemoKey));
        state.access = Access::Ready;
    }
    const Rect submit{x + width * .53f, fill.y, width * .47f, fill.h};
    const auto signIn = Hit(c, submit, "Sign in");
    CutButton(c, submit.Shift(2, 3), Ink, Ink);
    CutButton(c, submit, checking ? Mauve : (signIn.hovered ? Rose : Coral), Ink);
    DrawIcon(c, Icon::Chevron, submit.x + 12, submit.y + 11, 20, Ink);
    c.Center({submit.x + 20, submit.y, submit.w - 20, submit.h}, 20, "Sign in", Ink, fonts.bold);
    Focus(c, submit, signIn);
    if (signIn.pressed || enter) {
        ImGui::ClearActiveID();
        state.checkProgress = 0.f;
        state.access = Access::Checking;
    }
    ImGui::EndDisabled();

    const Rect status{x, r.y + 259, width, 47};
    if (state.access == Access::Checking) {
        CutButton(c, status, Night, Plum);
        c.Text(status.x + 11, status.y + 7, 15, "Checking demo key", Paper, fonts.body);
        const float block = (status.w - 23) / 12;
        for (int i = 0; i < 12; ++i) {
            const bool done = state.checkProgress * 12 > i;
            c.Fill({status.x + 11 + i * block, status.y + 30, block - 3, 7}, done ? Coral : Plum);
        }
    } else if (state.access == Access::Retry) {
        CutButton(c, status, Rose, Wine);
        DrawIcon(c, Icon::Lock, status.x + 10, status.y + 13, 20, Ink);
        c.Text(status.x + 42, status.y + 13, 17, "Use PIXEL as the demo key.", Ink, fonts.bold);
    } else {
        const bool signedIn = state.access == Access::SignedIn;
        CutButton(c, status, signedIn ? Lime : Alpha(Mauve, 180), Plum);
        DrawIcon(c, signedIn ? Icon::Check : Icon::Lock, status.x + 10, status.y + 13, 20, Ink);
        c.Text(status.x + 42, status.y + 13, 17, signedIn ? "Preview ready" : "Local preview access", Ink, fonts.body);
    }

    ImGui::BeginDisabled(leaving);
    AccessMotionToggle(c, {x - 5, r.y + 311, width + 9, 51});
    ImGui::EndDisabled();
}

void DrawAccess(const Canvas& c, float width, float height, bool compact, int grain) {
    constexpr float cardHeight = 377;
    const float top = compact ? 104.f : 112.f;
    const float viewHeight = height - top - 82;
    ImGui::SetCursorScreenPos(c.Point(0, top));
    const bool leaving = state.access == Access::SignedIn;
    const auto flags = ImGuiWindowFlags_NoBackground | (leaving ? ImGuiWindowFlags_NoInputs : 0);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c.opacity);
    const bool visible = ImGui::BeginChild("##pixel-access", c.Size(width, viewHeight), false, flags);
    if (visible) {
        ImGui::SetWindowFontScale(c.scale * .75f);
        const auto origin = ImGui::GetCursorScreenPos();
        const Canvas body{ImGui::GetWindowDrawList(), origin, c.scale, fonts, c.opacity};
        const float slide = 28 * (1 - Ease(state.loginReveal));
        const bool compactArtwork = compact && viewHeight >= 560;
        const float artworkHeight = compactArtwork ? 148.f : 0.f;
        const float cardTop = std::max(18.f, (viewHeight - cardHeight - artworkHeight) * .5f);
        if (compactArtwork) AccessArtwork(body, {31, cardTop + slide, 444, 118}, true, grain);
        if (!compact) AccessArtwork(body, {209, cardTop + slide, 344, cardHeight}, false, grain);
        const Rect card{compact ? 31.f : 583.f, cardTop + artworkHeight + slide, compact ? 444.f : 478.f, cardHeight};
        AccessCard(body, card, grain, leaving);
        if (cardTop + artworkHeight + cardHeight + 19 > viewHeight) {
            ImGui::SetCursorScreenPos(body.Point(0, cardTop + artworkHeight + cardHeight + 19));
            ImGui::Dummy(body.Size(1, 1));
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void AccessFooter(const Canvas& c, Rect r, bool compact) {
    LabelTape(c, r, Ink, Paper, 191);
    const float x = r.x + 21;
    const float y = r.y + 14;
    DrawIcon(c, Icon::Bars, x, y, 28, Coral);
    c.Text(x + 43, y + 3, 17, "STATUS", Cream, fonts.mono);
    const Rect status{x + 119, y - 2, 111, 31};
    const bool signedIn = state.access == Access::SignedIn;
    LabelTape(c, status, signedIn ? Lime : Rose, Plum, 82);
    c.Text(status.x + 13, status.y + 6, 19, signedIn ? "LOCAL" : "GUEST", Ink, fonts.mono);
    DrawIcon(c, signedIn ? Icon::Check : Icon::Lock, status.x + 81, status.y + 7, 17, Ink);

    char fps[24];
    std::snprintf(fps, sizeof(fps), "FPS  %d", static_cast<int>(ImGui::GetIO().Framerate + .5f));
    const float fpsX = compact ? r.x + 263 : r.x + 389;
    c.Line(fpsX - 11, y - 3, fpsX - 11, y + 31, Violet);
    c.Text(fpsX, y + 3, compact ? 15.f : 17.f, fps, Cream, fonts.mono);
    if (!compact) {
        char resolution[35];
        const auto display = ImGui::GetIO().DisplaySize;
        std::snprintf(resolution, sizeof(resolution), "SURFACE  %dx%d", static_cast<int>(display.x), static_cast<int>(display.y));
        c.Line(r.x + 549, y - 3, r.x + 549, y + 31, Violet);
        c.Text(r.x + 572, y + 3, 17, resolution, Paper, fonts.mono);
        c.Line(r.x + 838, y - 3, r.x + 838, y + 31, Violet);
        c.Text(r.x + 860, y + 3, 17, "DEAR IMGUI", Paper, fonts.mono);
    }
    {
        const float xClock = r.x + r.w - (compact ? 99 : 153);
        const std::time_t now = std::time(nullptr);
        std::tm local{};
        char time[12] = "--:--";
        if (localtime_r(&now, &local)) std::strftime(time, sizeof(time), "%H:%M", &local);
        DrawIcon(c, Icon::Clock, xClock, y + 1, 21, Cream);
        c.Text(xClock + 29, y + 2, 19, time, Cream, fonts.mono);
    }
}

#include "PixelSourceView.inc"

void MenuHeader(const Canvas& c, float width) {
    const Canvas mark{c.draw, c.Point(3, 0), c.scale * .82f, fonts, c.opacity};
    Brand(mark, true, false);

    const Rect preview{width - 173, 10, 107, 34};
    const auto previewHit = Hit(c, preview, "Preview options");
    CutButton(c, preview, previewHit.hovered ? Plum : Night, Mauve);
    c.Fill({preview.x + 10, preview.y + 12, 8, 8}, Lime);
    c.Center({preview.x + 17, preview.y, preview.w - 17, preview.h}, 15, "PREVIEW", Lime, fonts.mono);
    Focus(c, preview, previewHit);
    if (previewHit.pressed) ImGui::OpenPopup("##preview-options");
    if (ImGui::BeginPopup("##preview-options")) {
        ImGui::MenuItem("Reduce motion", nullptr, &state.reduceMotion);
        if (ImGui::MenuItem("Sign out")) state.access = Access::Ready;
        ImGui::EndPopup();
    }

    const Rect minimize{width - 53, 9, 41, 37};
    const HitState hit = Hit(c, minimize, "Minimize dashboard");
    CutButton(c, minimize, hit.hovered ? Cream : Paper, Ink);
    c.Line(minimize.x + 11, minimize.y + 19, minimize.x + 30, minimize.y + 19, Ink, 3);
    Focus(c, minimize, hit);
    if (hit.pressed) state.panelOpen = false;
    if (hit.hovered) ImGui::SetTooltip("Minimize menu");

    c.Line(12, 52, width - 12, 52, Alpha(Mauve, 130), 1.5f);
}

void ReopenMenu(ImDrawList* draw, float width, float height) {
    const float scale = std::clamp(std::min(width / 1050.f, height / 520.f), .9f, 1.5f);
    const Canvas c{draw, {width - 124 * scale, 16 * scale}, scale, fonts};
    const Rect button{0, 0, 108, 39};
    const HitState hit = Hit(c, button, "Open dashboard");
    CutButton(c, button.Shift(1, 3), Ink, Ink);
    CutButton(c, button, hit.hovered ? Plum : Ink, Mauve);
    DrawIcon(c, Icon::Layers, 12, 9, 21, Rose);
    c.Text(41, 10, 17, "MENU", Cream, fonts.bold);
    Focus(c, button, hit);
    if (hit.pressed) state.panelOpen = true;
}

void DrawDashboard(ImDrawList* draw, float width, float height, bool compact, int grain) {
    const bool signedIn = state.access == Access::SignedIn;
    if (state.panelReveal <= 0.f) {
        if (signedIn && !state.panelOpen) ReopenMenu(draw, width, height);
        return;
    }

    const float panelWidth = compact ? 512.f : 1280.f;
    const float maxHeight = height * .77f;
    const float scale = compact ? std::min(width * .93f / panelWidth, maxHeight / 285.f)
                                : std::min(width * .82f / panelWidth, maxHeight / 562.f);
    const float panelHeight = compact ? maxHeight / scale : 562.f;
    const float reveal = Ease(state.panelReveal);
    const ImVec2 origin{(width - scale * panelWidth) * .5f,
                       (height - scale * panelHeight) * .5f + (1 - reveal) * 34};
    const Canvas c{draw, origin, scale, fonts, reveal};
    const Rect shell{0, 0, panelWidth, panelHeight};
    CutButton(c, shell.Shift(2, 5), Alpha(Ink, 165), 0);
    CutButton(c, shell, Ink, Alpha(Mauve, 175));
    if (grain) Speckle(c, shell.Inset(9), 7693, Alpha(Violet, 44), grain, 1.f);

    ImGui::SetWindowFontScale(scale * .75f);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, reveal);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10 * scale);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, c.Size(9, 7));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, c.Size(8, 6));
    ImGui::BeginDisabled(!signedIn || !state.panelOpen);
    MenuHeader(c, panelWidth);

    ImGui::PushClipRect(c.Point(2, 54), c.Point(panelWidth - 2, panelHeight - 2), true);
    if (compact) {
        Navigation(c, {18, 63, 473, 142}, true, grain);
        PageContents(c, {13, 267, 486, panelHeight - 271}, true, grain);
    } else {
        Navigation(c, {23, 65, 239, 341}, false, grain);
        Mascot(c, {36, 398, 149, 149});
        PageContents(c, {282, 119, 982, panelHeight - 123}, false, grain);
    }
    ImGui::PopClipRect();
    ImGui::EndDisabled();
    ImGui::PopStyleVar(4);
}

void Style() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark(&style);
    style.WindowPadding = {0, 0};
    style.WindowBorderSize = 0;
    style.FrameRounding = 2;
    style.PopupRounding = 3;
    style.GrabRounding = 2;
    style.ScrollbarRounding = 2;
    style.Colors[ImGuiCol_Text] = ImColor(Cream);
    style.Colors[ImGuiCol_TextDisabled] = ImColor(Mauve);
    style.Colors[ImGuiCol_WindowBg] = ImColor(Ink);
    style.Colors[ImGuiCol_PopupBg] = ImColor(Night);
    style.Colors[ImGuiCol_Border] = ImColor(Mauve);
    style.Colors[ImGuiCol_FrameBg] = ImColor(Plum);
    style.Colors[ImGuiCol_FrameBgHovered] = ImColor(Wine);
    style.Colors[ImGuiCol_FrameBgActive] = ImColor(Wine);
    style.Colors[ImGuiCol_Button] = ImColor(Plum);
    style.Colors[ImGuiCol_ButtonHovered] = ImColor(Wine);
    style.Colors[ImGuiCol_ButtonActive] = ImColor(Wine);
    style.Colors[ImGuiCol_Header] = ImColor(Plum);
    style.Colors[ImGuiCol_HeaderHovered] = ImColor(Wine);
    style.Colors[ImGuiCol_HeaderActive] = ImColor(Wine);
    style.Colors[ImGuiCol_Separator] = ImColor(Violet);
    style.Colors[ImGuiCol_ScrollbarBg] = ImColor(Night);
    style.Colors[ImGuiCol_ScrollbarGrab] = ImColor(Violet);
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImColor(Rose);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImColor(Coral);
    style.Colors[ImGuiCol_NavHighlight] = ImColor(Rose);
    style.Colors[ImGuiCol_ModalWindowDimBg] = ImColor(Alpha(Night, 182));
}
}

void Initialize(ImGuiIO& io) {
    Style();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    ResetTouch();

    ImFontConfig settings;
    settings.FontDataOwnedByAtlas = false;
    settings.OversampleH = 2;
    settings.OversampleV = 2;
    auto& atlas = *io.Fonts;
    fonts = {};
    fonts.body = atlas.AddFontFromMemoryTTF(const_cast<unsigned char*>(StudioUI::RegularFontData),
        static_cast<int>(sizeof(StudioUI::RegularFontData)), 24.f, &settings);
    fonts.bold = atlas.AddFontFromMemoryTTF(const_cast<unsigned char*>(StudioUI::HeadingFontData),
        static_cast<int>(sizeof(StudioUI::HeadingFontData)), 33.f, &settings);
    ImFontConfig mono;
    mono.SizePixels = 19.f;
    fonts.mono = atlas.AddFontDefault(&mono);
    io.FontDefault = fonts.body;

    const auto bytes = reinterpret_cast<uintptr_t>(pixel_preview_mascot_end) -
                       reinterpret_cast<uintptr_t>(pixel_preview_mascot);
    int width = 0, height = 0;
    unsigned char* mascot = stbi_load_from_memory(pixel_preview_mascot, static_cast<int>(bytes),
                                                &width, &height, nullptr, STBI_rgb_alpha);
    if (!mascot) return;
    const int sprite = atlas.AddCustomRectRegular(width, height);
    unsigned char* pixels = nullptr;
    int atlasWidth = 0;
    atlas.GetTexDataAsRGBA32(&pixels, &atlasWidth, nullptr);
    const auto* rect = atlas.GetCustomRectByIndex(sprite);
    if (pixels && rect->IsPacked()) {
        for (int y = 0; y < height; ++y) {
            std::memcpy(pixels + 4 * ((rect->Y + y) * atlasWidth + rect->X),
                        mascot + 4 * y * width, 4 * width);
        }
        atlas.CalcCustomRectUV(rect, &fonts.mascotLow, &fonts.mascotHigh);
        fonts.hasMascot = true;
    }
    stbi_image_free(mascot);
}

void ResetTouch() {
    custom::touch::gesture = {};
}

void Draw(float bottomInset) {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float height = display.y - bottomInset;
    if (display.x < 150 || height < 150) return;
    const bool compact = display.x / height < 1.45f;
    const float scale = compact ? std::min(display.x / 512, height / 268)
                                : std::min(display.x / 1280, height / 720);
    const float virtualWidth = compact ? 512.f : 1280.f;
    const float virtualHeight = compact ? height / scale : 720.f;
    const ImVec2 origin{(display.x - virtualWidth * scale) / 2, (height - virtualHeight * scale) / 2};
    AdvancePresentation();
    custom::touch::Update();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize(display);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10 * scale);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {9 * scale, 7 * scale});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {8 * scale, 6 * scale});
    const auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                       ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                       ImGuiWindowFlags_NoScrollWithMouse;
    if (ImGui::Begin("SHAI Pixel##pixel-root", nullptr, flags)) {
        ImGui::SetWindowFontScale(scale * .75f);
        auto* draw = ImGui::GetWindowDrawList();
        constexpr int grain = 195;
        draw->AddRectFilled({0, 0}, display, Night);
        if (state.loginReveal > 0) {
            const Canvas access{draw, origin, scale, fonts, Ease(state.loginReveal)};
            if (grain) Speckle(access, {6, 5, virtualWidth - 12, virtualHeight - 11}, 7693,
                               Alpha(Violet, 44), grain * 2);
            AccessHeader(access, compact);
            DrawAccess(access, virtualWidth, virtualHeight, compact, grain);
            AccessFooter(access, {30, virtualHeight - 75, virtualWidth - 60, 56}, compact);
        }
        DrawDashboard(draw, display.x, height, compact, grain);
    }
    ImGui::End();
    ImGui::PopStyleVar(3);
}
}

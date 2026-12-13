#include "PixelUI.h"
#include "PixelTheme.h"
#include "ImGui/TouchScroll.h"
#include "ImGui/stb_image.h"
#include "UI/StudioFonts.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

extern "C" {
extern const unsigned char pixel_preview_mascot[];
extern const unsigned char pixel_preview_mascot_end[];
}

namespace PixelUI {
namespace {
constexpr size_t MaxProfiles = 12;
constexpr const char* TargetKinds[]{"Enemy", "Neutral", "Friendly"};
constexpr const char* TargetPoints[]{"Head", "Chest", "Center"};
constexpr ImU32 TargetColors[]{Rose, Paper, Lime};

enum PageIndex { Aim, Visuals, Player, Movement, Misc, Settings, PageCount };

struct ToggleSpec {
    const char* name;
    const char* detail;
    Icon icon;
};
struct SliderSpec {
    const char* name;
    int minimum, maximum;
    Icon icon;
};
struct PageSpec {
    const char* title;
    const char* subtitle;
    Icon icon;
    ToggleSpec toggles[3];
    SliderSpec sliders[2];
};
constexpr PageSpec Pages[]{
    {"AIMBOT", "TARGETING ASSISTANCE MODULE", Icon::Aim,
     {{"Enable Aimbot", "Display the sample reticle", Icon::Aim},
      {"Auto Shoot", "Light the sample shot indicator", Icon::Shot},
      {"Target Lock", "Draw the sample focus brackets", Icon::Lock}},
     {{"FOV", 20, 200, Icon::Box}, {"Smooth", 1, 16, Icon::Wave}}},
    {"VISUALS", "SAMPLE OVERLAY STYLING", Icon::Eye,
     {{"Bounding Box", "Draw a frame around the sample", Icon::Box},
      {"Name Label", "Label the sample in the preview", Icon::Person},
      {"Health Bar", "Draw the sample health indicator", Icon::Bars}},
     {{"Opacity", 25, 100, Icon::Eye}, {"Line Weight", 1, 5, Icon::Sliders}}},
    {"PLAYER", "SAMPLE FIGURE CONTROLS", Icon::Layers,
     {{"Silhouette", "Display the sample figure", Icon::Person},
      {"Head Guide", "Display the head guide", Icon::Aim},
      {"Stance Guide", "Mark the ground under the figure", Icon::Layers}},
     {{"Scale", 70, 130, Icon::Expand}, {"Offset", -25, 25, Icon::Sliders}}},
    {"MOVEMENT", "SAMPLE MOTION GUIDES", Icon::Rocket,
     {{"Path", "Draw a sample movement path", Icon::Wave},
      {"Start Marker", "Mark the beginning of the path", Icon::Box},
      {"End Marker", "Mark the end of the path", Icon::Aim}},
     {{"Stride", 4, 12, Icon::Rocket}, {"Steps", 2, 9, Icon::Bars}}},
    {"MISC", "ARTWORK AND TEXTURE", Icon::Sliders,
     {{"Mascot", "Display the sidebar illustration", Icon::Person},
      {"Sign-in Skyline", "Show the moon and skyline on sign-in", Icon::Layers},
      {"Paper Texture", "Draw grain on the notebook pages", Icon::Eye}},
     {{"Grain", 15, 100, Icon::Sliders}, {"Grain Size", 1, 4, Icon::Box}}},
    {"SETTINGS", "PREVIEW DISPLAY SETTINGS", Icon::Gear,
     {{"Preview Grid", "Draw guides across the canvas", Icon::Box},
      {"Coordinates", "Display sample coordinates", Icon::Aim},
      {"Sign-in Clock", "Show your local time on sign-in", Icon::Clock}},
     {{"Grid Spacing", 16, 48, Icon::Box}, {"Grid Contrast", 15, 65, Icon::Eye}}},
};
static_assert(std::size(Pages) == PageCount);

struct Options {
    bool toggles[3];
    int sliders[2];
};

struct Configuration {
    std::array<Options, PageCount> pages{{
        {{true, false, true}, {120, 6}},
        {{false, false, false}, {80, 2}},
        {{true, false, false}, {100, 0}},
        {{true, true, true}, {8, 6}},
        {{true, true, true}, {65, 1}},
        {{true, true, true}, {34, 36}},
    }};
    int target = 0;
    int point = 0;
};

struct Profile {
    std::string name;
    Configuration config;
};

enum class Dialog { None, NewProfile, Rename, Delete, Import, Export, Zoom };
enum class Access { Ready, Checking, Retry, SignedIn };
constexpr char DemoKey[] = "PIXEL";
constexpr float CheckDuration = .62f;

struct State {
    std::vector<Profile> profiles{{"Main", {}}, {"Legit", {}}, {"Rage", {}}, {"Custom", {}}};
    int profile = 0;
    PageIndex page = Aim;
    bool panelOpen = true;
    Access access = Access::Ready;
    char demoKey[32]{};
    float checkProgress = 0.f;
    float loginReveal = 0.f;
    float panelReveal = 0.f;
    float pageReveal = 1.f;
    float dialogReveal = 1.f;
    bool reduceMotion = false;
    std::array<std::array<float, 3>, PageCount> switchPositions{};
    Dialog dialog = Dialog::None;
    bool openDialog = false;
    bool revealProfile = false;
    int dialogProfile = 0;
    char name[40]{};
    char configText[512]{};
    const char* dialogError = nullptr;

    State() {
        profiles[1].config.pages[Aim].sliders[0] = 75;
        profiles[1].config.pages[Aim].sliders[1] = 10;
        profiles[2].config.pages[Aim].sliders[0] = 165;
        profiles[2].config.pages[Aim].sliders[1] = 3;
        for (size_t pageIndex = 0; pageIndex < PageCount; ++pageIndex) {
            for (int row = 0; row < 3; ++row) {
                switchPositions[pageIndex][row] = Current().pages[pageIndex].toggles[row] ? 1.f : 0.f;
            }
        }
    }
    Configuration& Current() { return profiles[profile].config; }
};

State state;
Fonts fonts;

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
                state.page = Aim;
                state.pageReveal = 1.f;
            }
        }
    }
    const bool signedIn = state.access == Access::SignedIn;
    state.loginReveal = Reveal(state.loginReveal, !signedIn, .23f);
    state.panelReveal = Reveal(state.panelReveal, signedIn && state.panelOpen, .27f);
    state.pageReveal = Reveal(state.pageReveal, true, .16f);
    state.dialogReveal = Reveal(state.dialogReveal, true, .15f);
}

std::string Serialize(const Configuration& config) {
    std::ostringstream out;
    out << "SHAI-PIXEL 1\n" << config.target << ' ' << config.point << '\n';
    for (const Options& options : config.pages) {
        for (bool toggle : options.toggles) out << static_cast<int>(toggle) << ' ';
        out << options.sliders[0] << ' ' << options.sliders[1] << '\n';
    }
    return out.str();
}

bool Deserialize(const char* text, Configuration& result) {
    std::istringstream in(text);
    Configuration candidate;
    std::string magic;
    int version = 0;
    if (!(in >> magic >> version >> candidate.target >> candidate.point) ||
        magic != "SHAI-PIXEL" || version != 1 ||
        candidate.target < 0 || candidate.target >= static_cast<int>(std::size(TargetKinds)) ||
        candidate.point < 0 || candidate.point >= static_cast<int>(std::size(TargetPoints))) return false;
    for (size_t i = 0; i < candidate.pages.size(); ++i) {
        for (bool& toggle : candidate.pages[i].toggles) {
            int value = 0;
            if (!(in >> value) || (value != 0 && value != 1)) return false;
            toggle = value != 0;
        }
        for (int j = 0; j < 2; ++j) {
            int& value = candidate.pages[i].sliders[j];
            const SliderSpec& range = Pages[i].sliders[j];
            if (!(in >> value) || value < range.minimum || value > range.maximum) return false;
        }
    }
    in >> std::ws;
    if (!in.eof()) return false;
    result = candidate;
    return true;
}

void RequestDialog(Dialog dialog, int profile = 0) {
    state.dialog = dialog;
    state.dialogReveal = state.reduceMotion ? 1.f : 0.f;
    state.openDialog = true;
    state.dialogProfile = profile;
    state.dialogError = nullptr;
    state.name[0] = state.configText[0] = '\0';
    if (dialog == Dialog::Rename) {
        std::snprintf(state.name, sizeof(state.name), "%s", state.profiles[profile].name.c_str());
    }
    if (dialog == Dialog::Export) {
        std::snprintf(state.configText, sizeof(state.configText), "%s", Serialize(state.Current()).c_str());
    }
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

void Toggle(const Canvas& c, Rect r, const ToggleSpec& spec, bool& value, float* position = nullptr) {
    const HitState hit = Hit(c, r, spec.name);
    if (hit.pressed) value = !value;
    if (hit.hovered) c.Fill(r.Inset(2), Alpha(Cream, 170));
    DrawIcon(c, spec.icon, r.x + 12, r.y + 13, 29, Ink);
    c.Clip({r.x + 55, r.y, r.w - 150, r.h});
    c.Text(r.x + 55, r.y + 8, 19, spec.name, Ink, fonts.bold);
    c.Text(r.x + 55, r.y + 32, 14, spec.detail, Plum, fonts.body);
    c.draw->PopClipRect();

    if (position) *position = Reveal(*position, value, .13f);
    const float slide = position ? Ease(*position) : (value ? 1.f : 0.f);
    const Rect track{r.x + r.w - 76, r.y + 13, 62, 31};
    CutButton(c, track.Shift(0, 2), Ink, Ink);
    CutButton(c, track, Violet, Ink);
    if (slide > 0) {
        CutButton(c, track, Alpha(Coral, static_cast<unsigned>(slide * 255)), Alpha(Ink, 0));
    }
    c.Line(track.x + 7, track.y + 3, track.x + track.w - 7, track.y + 3,
           value ? Rose : Mauve, 1.5f);
    const Rect thumb{track.x + 5 + slide * 31, track.y + 4, 22, 22};
    CutButton(c, thumb, Cream, value ? Wine : Plum);
    if (slide > .35f) DrawIcon(c, Icon::Check, thumb.x + 4, thumb.y + 4, 14,
                              Alpha(Wine, static_cast<unsigned>(slide * 255)));
    Focus(c, r, hit);
}

void Slider(const Canvas& c, Rect r, const SliderSpec& spec, int& value) {
    ImGui::SetCursorScreenPos(c.Point(r.x + 43, r.y + 23));
    const float width = r.w - 52;
    ImGui::SetNextItemWidth(width * c.scale);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, 18 * c.scale);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, c.Size(0, 5));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4());
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4());
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4());
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4());
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4());
    int next = value;
    ImGui::PushID(spec.name);
    const bool changed = ImGui::SliderInt("##slider", &next, spec.minimum, spec.maximum, "", ImGuiSliderFlags_NoInput);
    ImGui::PopID();
    const bool focused = ImGui::IsItemFocused();
    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar(2);

    const Rect track{r.x + 43, r.y + 31, width, 12};
    if (custom::touch::Tap() && ImGui::IsItemDeactivated() && ImGui::IsItemHovered()) {
        const float x = (ImGui::GetIO().MousePos.x - c.Point(track.x + 10, 0).x) / c.scale;
        const float fraction = std::clamp(x / (track.w - 20), 0.f, 1.f);
        value = spec.minimum + static_cast<int>(std::lround(fraction * (spec.maximum - spec.minimum)));
    } else if (changed && !custom::touch::Suppressed()) {
        value = next;
    }

    char number[16];
    std::snprintf(number, sizeof(number), "%d", value);
    DrawIcon(c, spec.icon, r.x + 5, r.y + 10, 27, Ink);
    c.Text(r.x + 44, r.y + 2, 18, spec.name, Ink, fonts.bold);
    c.Text(r.x + r.w - 14 - c.TextWidth(18, number, fonts.mono), r.y + 2, 18, number, Ink, fonts.mono);

    const float fraction = static_cast<float>(value - spec.minimum) / (spec.maximum - spec.minimum);
    const float knobX = track.x + 10 + (track.w - 20) * fraction;
    CutButton(c, track, Mauve, Ink);
    c.Fill({track.x + 3, track.y + 2, knobX - track.x - 2, track.h - 4}, Coral);
    c.Line(track.x + 5, track.y + 3.5f, knobX, track.y + 3.5f, Rose, 1.6f);
    CutButton(c, {knobX - 9, track.y - 6, 18, 24}, Cream, Ink);
    c.Line(knobX + 3, track.y - 2, knobX + 3, track.y + 13, Mauve, 1.6f);
    if (focused) c.Border(track.Inset(-6), Coral, 1.2f, 3);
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
    if (!compact && state.Current().pages[Misc].toggles[1]) Skyline(c, {425, 3, 420, 98});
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

void Navigation(const Canvas& c, Rect r, bool compact, int grain) {
    Page(c, r, 50, grain / 2);
    if (!compact) {
        LabelTape(c, {r.x + 17, r.y - 9, 63, 21}, Mauve, Ink, 152);
        for (int i = 0; i < 6; ++i) {
            const float y = r.y + 53 + i * 53;
            const float x = r.x + 9;
            c.Dot(x + 9, y, 8, Ink);
            c.Path({{x + 8,y - 2},{x + 2,y - 9},{x - 12,y - 9},{x - 18,y - 3},{x - 17,y + 5}}, Ink, 6);
            c.Path({{x + 8,y - 2},{x + 2,y - 9},{x - 12,y - 9},{x - 18,y - 3},{x - 17,y + 5}}, Mauve, 3);
        }
    }
    for (int i = 0; i < PageCount; ++i) {
        const float width = compact ? (r.w - 22) / 3 : r.w - 44;
        const Rect item = compact ? Rect{r.x + 11 + (i % 3) * width, r.y + 11 + i / 3 * 46, width - 3, 43}
                                  : Rect{r.x + 33, r.y + 24 + i * 47, width, 44};
        const PageSpec& page = Pages[i];
        const HitState hit = Hit(c, item, page.title);
        if (hit.pressed && state.page != i) {
            state.page = static_cast<PageIndex>(i);
            state.pageReveal = state.reduceMotion ? 1.f : 0.f;
        }
        const bool selected = state.page == i;
        if (selected) {
            CutButton(c, item.Shift(2, 3), Ink, Ink);
            CutButton(c, item, Wine, Cream);
            Speckle(c, item.Inset(4), 90, Alpha(Rose, 70), 27);
        } else {
            if (hit.hovered) c.Fill(item, Cream, 2);
            c.Line(item.x + 3, item.y + item.h, item.x + item.w - 4, item.y + item.h, Alpha(Wine, 105));
        }
        const ImU32 fg = selected ? Cream : Ink;
        DrawIcon(c, page.icon, item.x + 9, item.y + 9, 26, fg);
        c.Text(item.x + 43, item.y + 12, compact ? 16 : 19, page.title, fg, fonts.bold);
        if (selected && !compact) DrawIcon(c, Icon::Chevron, item.x + item.w - 25, item.y + 11, 21, Cream);
        Focus(c, item, hit);
    }
}

void Controls(const Canvas& layer, Rect r, int grain) {
    const float reveal = Ease(state.pageReveal);
    const Canvas c{layer.draw, layer.Point(12 * (1 - reveal), 0), layer.scale, fonts,
                   layer.opacity * (.5f + .5f * reveal)};
    const PageSpec& spec = Pages[state.page];
    Options& options = state.Current().pages[state.page];
    const float labelWidth = std::min(r.w - 9, 153 + c.TextWidth(38, spec.title, fonts.bold));
    LabelTape(c, {r.x - 3, r.y, labelWidth, 64}, Night, Cream, 183);
    c.Line(r.x + 10, r.y + 56, r.x + labelWidth - 20, r.y + 56, Mauve);
    DrawIcon(c, spec.icon, r.x + 11, r.y + 10, 44, Coral);
    c.Text(r.x + 65, r.y + 14, 38, spec.title, Cream, fonts.bold);
    const float subtitleWidth = std::max(219.f, 19 + c.TextWidth(16, spec.subtitle, fonts.mono));
    const Rect subtitle{r.x + 55, r.y + 58, subtitleWidth, 28};
    LabelTape(c, subtitle, Paper, Ink, 162);
    c.Center(subtitle, 16, spec.subtitle, Ink, fonts.mono);
    if (r.w - labelWidth > 76) {
        c.Path({{r.x + r.w - 87,r.y + 39},{r.x + r.w - 24,r.y + 15}}, Rose, 2);
        c.Path({{r.x + r.w - 89,r.y + 30},{r.x + r.w - 65,r.y + 11}}, Coral, 2);
    }

    const Rect sheet{r.x, r.y + 91, r.w, r.h - 91};
    Page(c, sheet, 0x2531u, grain);
    for (int i = 0; i < 13; ++i) {
        const float x = sheet.x + 21 + i * (sheet.w - 40) / 12;
        c.Fill({x - 4, sheet.y + 2, 8, 16}, Ink, 2);
        c.Dot(x, sheet.y + 16, 4, Ink);
    }
    const Rect rows{sheet.x + 14, sheet.y + 38, sheet.w - 28, 180};
    c.Border(rows, Ink, 1.3f, 3);
    for (int i = 0; i < 3; ++i) {
        if (i) c.Line(rows.x, rows.y + i * 60, rows.x + rows.w, rows.y + i * 60, Alpha(Wine, 125));
        Toggle(c, {rows.x, rows.y + i * 60, rows.w, 60}, spec.toggles[i], options.toggles[i], &state.switchPositions[state.page][i]);
    }
    for (int i = 0; i < 2; ++i) {
        const Rect row{sheet.x + 12, rows.y + rows.h + 13 + i * 59, sheet.w - 24, 57};
        Slider(c, row, spec.sliders[i], options.sliders[i]);
    }
    if (state.page == Settings) {
        const float buttonWidth = (sheet.w - 59) / 2;
        const Rect sessionButton{sheet.x + 21, sheet.y + sheet.h - 37, buttonWidth, 26};
        if (PaperButton(c, sessionButton, Icon::Lock, "Sign out", 15)) {
            state.access = Access::Ready;
        }
        if (PaperButton(c, sessionButton.Shift(buttonWidth + 17, 0), Icon::Wave,
                        state.reduceMotion ? "Motion off" : "Motion on", 15)) {
            state.reduceMotion = !state.reduceMotion;
        }
    }
}

void SampleFigure(const Canvas& c, Rect r) {
    const Configuration& config = state.Current();
    const auto& aim = config.pages[Aim];
    const auto& visuals = config.pages[Visuals];
    const auto& player = config.pages[Player];
    const auto& movement = config.pages[Movement];
    const auto& settings = config.pages[Settings];
    c.Fill(r, Night);
    c.Clip(r);
    const float centerX = r.x + r.w * .5f;
    if (settings.toggles[0]) {
        const float spacing = static_cast<float>(settings.sliders[0]);
        const ImU32 grid = Alpha(Mauve, settings.sliders[1] + 6);
        for (float x = centerX; x < r.x + r.w; x += spacing) c.Line(x, r.y, x, r.y + r.h, grid);
        for (float x = centerX - spacing; x > r.x; x -= spacing) c.Line(x, r.y, x, r.y + r.h, grid);
        for (float y = r.y + 15; y < r.y + r.h; y += spacing) {
            c.Line(r.x, y, r.x + r.w, y, grid);
            for (float x = centerX - std::floor(r.w * .5f / spacing) * spacing; x < r.x + r.w; x += spacing) {
                c.Fill({x - 1, y - 1, 2, 2}, Alpha(Mauve, settings.sliders[1] + 72));
            }
        }
    }
    Speckle(c, r.Inset(6), 1371, Alpha(Paper, 16), 200);

    const float figureScale = std::min((r.h - 42.f) / 190.f, r.w / 240.f) * player.sliders[0] / 100;
    const Canvas figure{c.draw, c.Point(centerX + player.sliders[1] - 41 * figureScale,
                        r.y + r.h * .52f - 74 * figureScale), c.scale * figureScale, fonts, c.opacity};
    const ImU32 accent = TargetColors[config.target];
    if (player.toggles[0]) {
        constexpr Rect silhouette[]{
            {34,0,15,5}, {27,5,29,6}, {23,11,37,20}, {27,31,29,8}, {35,39,13,8},
            {21,47,41,7}, {16,54,51,41}, {12,58,10,33}, {62,58,10,33},
            {8,88,12,18}, {63,88,12,18}, {23,94,38,19},
            {25,110,13,37}, {46,110,13,37}, {22,143,15,10}, {47,143,15,10},
        };
        for (const Rect segment : silhouette) figure.Fill(segment, IM_COL32(105, 83, 117, 255));
        figure.Fill({27,13,8,17}, Alpha(Mauve, 80));
        figure.Fill({24,56,32,4}, Alpha(Rose, 95));
        figure.Fill({25,77,31,22}, Alpha(Plum, 90));
        figure.Fill({48,113,7,27}, Alpha(Mauve, 73));
        figure.Line(41, 41, 41, 112, Alpha(Paper, 80));
    }
    if (player.toggles[1]) figure.Border({20, -3, 43, 45}, accent, 1.5f);
    if (player.toggles[2]) figure.Line(7, 157, 75, 157, accent, 1.5f);

    if (state.page == Movement && movement.toggles[0]) {
        const float stride = static_cast<float>(movement.sliders[0]);
        const float steps = static_cast<float>(movement.sliders[1]);
        const float start = 41 - (steps - 1) * stride * .5f;
        for (int i = 0; i < movement.sliders[1]; ++i) figure.Fill({start + i * stride, 165.f - i % 2 * 5, 4, 4}, accent);
        if (movement.toggles[1]) figure.Border({start - 4, 161, 12, 12}, Cream);
        if (movement.toggles[2]) figure.Dot(start + (steps - 1) * stride + 2, 165, 6, Lime);
    }
    const ImU32 overlay = Alpha(accent, visuals.sliders[0] * 255 / 100);
    if (visuals.toggles[0]) figure.Border({2, -5, 79, 164}, overlay, static_cast<float>(visuals.sliders[1]));
    if (visuals.toggles[1]) figure.Center({-8, -24, 98, 20}, 15, "SAMPLE 01", overlay, fonts.mono);
    if (visuals.toggles[2]) {
        figure.Fill({-7, -2, 5, 154}, Ink);
        figure.Fill({-6, 26, 3, 125}, Alpha(Lime, visuals.sliders[0] * 255 / 100));
    }
    if (aim.toggles[2]) {
        const float spread = 21 + aim.sliders[0] * .11f;
        const float a = 41 - spread;
        const float b = 41 + spread;
        figure.Path({{a,22},{a,2},{a+16,2}}, Cream, 2.2f);
        figure.Path({{b-16,2},{b,2},{b,22}}, Cream, 2.2f);
        figure.Path({{b,96},{b,116},{b-16,116}}, Cream, 2.2f);
        figure.Path({{a+16,116},{a,116},{a,96}}, Cream, 2.2f);
    }
    if (aim.toggles[0]) {
        constexpr float position[]{22, 64, 103};
        const float y = position[config.point];
        const float gap = 1.5f + aim.sliders[1] * .42f;
        figure.Line(24, y, 41 - gap, y, Ink, 4.5f);
        figure.Line(41 + gap, y, 58, y, Ink, 4.5f);
        figure.Line(41, y - 17, 41, y - gap, Ink, 4.5f);
        figure.Line(41, y + gap, 41, y + 17, Ink, 4.5f);
        figure.Line(24, y, 41 - gap, y, accent, 2.4f);
        figure.Line(41 + gap, y, 58, y, accent, 2.4f);
        figure.Line(41, y - 17, 41, y - gap, accent, 2.4f);
        figure.Line(41, y + gap, 41, y + 17, accent, 2.4f);
        figure.Dot(41, y, 2, accent);
    }
    if (aim.toggles[1]) {
        c.Fill({r.x + 14, r.y + 15, 7, 7}, Coral);
        c.Text(r.x + 26, r.y + 11, 12, "SHOT INDICATOR", Rose, fonts.mono);
    }
    const Rect caption{r.x, r.y + r.h - 24, r.w, 24};
    c.Fill(caption, Alpha(Ink, 235));
    if (settings.toggles[1]) c.Text(r.x + 10, caption.y + 5, 13, "X 0.00   Y 0.00   Z 0.00", Paper, fonts.mono);
    c.Text(r.x + r.w - 84, caption.y + 5, 13, "SAMPLE 01", Mauve, fonts.mono);
    c.draw->PopClipRect();
}

template <size_t N>
void Picker(const Canvas& c, Rect r, const char* id, Icon icon, const char* label, int& index,
            const char* const (&names)[N], ImU32 dot) {
    DrawIcon(c, icon, r.x + 2, r.y + 10, 25, Ink);
    c.Text(r.x + 39, r.y + 14, 18, label, Ink, fonts.bold);
    const Rect choice{r.x + 109, r.y + 4, r.w - 113, 34};
    ImGui::SetCursorScreenPos(c.Point(choice.x, choice.y));
    ImGui::SetNextItemWidth(choice.w * c.scale);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, c.Size(8, 7));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, Ink);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Plum);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Plum);
    ImGui::PushStyleColor(ImGuiCol_Button, Ink);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Plum);
    const bool open = ImGui::BeginCombo(id, names[index]);
    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar();
    if (open) {
        ImGui::SetWindowFontScale(c.scale * .75f);
        for (int i = 0; i < static_cast<int>(N); ++i) {
            const bool selected = index == i;
            if (ImGui::Selectable(names[i], selected)) index = i;
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (dot) c.Fill({r.x + 32, r.y + 31, 5, 5}, dot);
    c.Line(r.x + 1, r.y + 46, r.x + r.w - 4, r.y + 46, Alpha(Wine, 100));
}

void TargetPreview(const Canvas& c, Rect r, int grain) {
    Page(c, r, 193, grain / 2);
    const Rect grid{r.x + 10, r.y + 38, r.w - 20, r.h - 169};
    c.Border(grid.Inset(-4), Ink, 3);
    c.Border(grid.Inset(-1), Mauve, 1.7f);
    SampleFigure(c, grid);
    const Rect heading{r.x + 3, r.y - 6, std::min(238.f, r.w - 52), 42};
    LabelTape(c, heading, Rose, Ink, 325);
    DrawIcon(c, Icon::Eye, heading.x + 11, heading.y + 10, 23, Ink);
    c.Text(heading.x + 42, heading.y + 13, 19, "TARGET PREVIEW", Ink, fonts.bold);
    const Rect zoom{r.x + r.w - 44, r.y + 44, 29, 29};
    const HitState hit = Hit(c, zoom, "Expand preview");
    CutButton(c, zoom, hit.hovered ? Plum : Night, Mauve);
    DrawIcon(c, Icon::Expand, zoom.x + 4, zoom.y + 4, 21, Paper);
    Focus(c, zoom, hit);
    if (hit.pressed) RequestDialog(Dialog::Zoom);

    auto& config = state.Current();
    Picker(c, {r.x + 12, r.y + r.h - 120, r.w - 24, 47}, "##target", Icon::Person,
           "Target", config.target, TargetKinds, TargetColors[config.target]);
    Picker(c, {r.x + 12, r.y + r.h - 67, r.w - 24, 47}, "##point", Icon::Aim,
           "Bone", config.point, TargetPoints, 0);
}

void SideTitle(const Canvas& c, Rect r, Icon icon, const char* label, uint32_t seed) {
    const Rect ribbon{r.x - 5, r.y - 11, std::min(r.w - 9, 177.f), 44};
    LabelTape(c, ribbon, Night, Cream, seed);
    DrawIcon(c, icon, ribbon.x + 12, ribbon.y + 10, 25, Cream);
    c.Text(ribbon.x + 45, ribbon.y + 13, 19, label, Cream, fonts.bold);
}

void ProfileList(const Canvas& c, Rect r, int grain) {
    Page(c, r, 251, grain / 3);
    SideTitle(c, r, Icon::Folder, "PROFILES", 89);
    const Rect list{r.x + 9, r.y + 46, r.w - 18, 148};
    ImGui::SetCursorScreenPos(c.Point(list.x, list.y));
    const bool shown = ImGui::BeginChild("##profile-list", c.Size(list.w, list.h), false, ImGuiWindowFlags_NoBackground);
    if (shown) {
        const Canvas body{ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), c.scale, fonts, c.opacity};
        const float rowWidth = list.w - (state.profiles.size() > 4 ? ImGui::GetStyle().ScrollbarSize / c.scale : 0);
        ImGui::SetWindowFontScale(c.scale * .75f);
        if (state.revealProfile) {
            ImGui::SetScrollY(std::max(0.f, (state.profile * 37.f + 34.f - list.h) * c.scale));
            state.revealProfile = false;
        }
        for (int i = 0; i < static_cast<int>(state.profiles.size()); ++i) {
            ImGui::PushID(i);
            const Rect row{0, i * 37.f, rowWidth, 33};
            const Rect select{0, row.y, row.w - 32, row.h};
            const Rect more{row.w - 32, row.y, 32, row.h};
            const HitState pick = Hit(body, select, "Select profile");
            if (pick.pressed) state.profile = i;
            const HitState action = Hit(body, more, "Profile options");
            if (action.pressed) ImGui::OpenPopup("##profile-options");
            const bool chosen = state.profile == i;
            if (chosen || pick.hovered || action.hovered) body.Fill(row, chosen ? Ink : Cream, 2);
            body.Line(0, row.y + row.h + 2, row.w, row.y + row.h + 2, Alpha(Wine, 94));
            body.Circle(15, row.y + 16, 7, chosen ? Rose : Ink, 2);
            if (chosen) body.Dot(15, row.y + 16, 3, Rose);
            body.Clip({31, row.y, row.w - 65, row.h});
            body.Text(31, row.y + 7, 17, state.profiles[i].name.c_str(), chosen ? Cream : Ink, fonts.body);
            body.draw->PopClipRect();
            for (int dot = 0; dot < 3; ++dot) body.Fill({more.x + 7 + 6 * dot, row.y + 15, 3, 3}, chosen ? Paper : Ink);
            Focus(body, select, pick); Focus(body, more, action);
            if (ImGui::BeginPopup("##profile-options")) {
                if (ImGui::MenuItem("Rename")) RequestDialog(Dialog::Rename, i);
                if (ImGui::MenuItem("Delete", nullptr, false, state.profiles.size() > 1)) RequestDialog(Dialog::Delete, i);
                ImGui::EndPopup();
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();

    ImGui::BeginDisabled(state.profiles.size() >= MaxProfiles);
    if (PaperButton(c, {r.x + 10, r.y + 203, r.w - 20, 36}, Icon::Plus, "New Profile", 16)) {
        RequestDialog(Dialog::NewProfile, state.profile);
    }
    ImGui::EndDisabled();
}

void ConfigPanel(const Canvas& c, Rect r, int grain) {
    Page(c, r, 148, grain / 3);
    SideTitle(c, r, Icon::Disk, "CONFIG", 821);
    if (PaperButton(c, {r.x + 11, r.y + 48, r.w - 22, 36}, Icon::Download, "Import")) RequestDialog(Dialog::Import);
    if (PaperButton(c, {r.x + 11, r.y + 96, r.w - 22, 36}, Icon::Upload, "Export")) RequestDialog(Dialog::Export);
}

void AccessArtwork(const Canvas& c, Rect r, bool compact, int grain) {
    Page(c, r, 727, grain / 2);
    const Rect print = r.Inset(12);
    c.Fill(print, Night);
    c.Border(print, Plum, 3);
    c.Clip(print);
    if (state.Current().pages[Misc].toggles[1]) {
        Skyline(c, {print.x + 4, print.y + 4, compact ? print.w * .68f : print.w - 8, compact ? 87.f : 130.f});
    }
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
    constexpr ToggleSpec motion{"Reduce motion", "Skip interface transitions", Icon::Wave};
    Toggle(c, {x - 5, r.y + 311, width + 9, 51}, motion, state.reduceMotion);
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
    if (state.Current().pages[Settings].toggles[2]) {
        const float xClock = r.x + r.w - (compact ? 99 : 153);
        const std::time_t now = std::time(nullptr);
        std::tm local{};
        char time[12] = "--:--";
        if (localtime_r(&now, &local)) std::strftime(time, sizeof(time), "%H:%M", &local);
        DrawIcon(c, Icon::Clock, xClock, y + 1, 21, Cream);
        c.Text(xClock + 29, y + 2, 19, time, Cream, fonts.mono);
    }
}

const char* DialogTitle(Dialog dialog) {
    switch (dialog) {
        case Dialog::NewProfile: return "New profile";
        case Dialog::Rename: return "Rename profile";
        case Dialog::Delete: return "Delete profile";
        case Dialog::Import: return "Import configuration";
        case Dialog::Export: return "Export configuration";
        case Dialog::Zoom: return "Target preview";
        case Dialog::None: return "";
    }
    return "";
}

bool SaveName() {
    std::string name = state.name;
    const size_t begin = name.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        state.dialogError = "Enter a profile name.";
        return false;
    }
    name = name.substr(begin, name.find_last_not_of(" \t\r\n") - begin + 1);
    for (size_t i = 0; i < state.profiles.size(); ++i) {
        if (state.dialog == Dialog::Rename && static_cast<int>(i) == state.dialogProfile) continue;
        if (state.profiles[i].name == name) {
            state.dialogError = "That name is already in use.";
            return false;
        }
    }
    if (state.dialog == Dialog::Rename) {
        state.profiles[state.dialogProfile].name = name;
    } else {
        const Configuration copy = state.Current();
        state.profiles.push_back({name, copy});
        state.profile = static_cast<int>(state.profiles.size() - 1);
        state.revealProfile = true;
    }
    return true;
}

void CloseDialog() {
    ImGui::CloseCurrentPopup();
    state.dialog = Dialog::None;
}

void DrawDialog(float scale, float usableHeight) {
    constexpr const char* window = "##pixel-dialog";
    if (state.openDialog) {
        ImGui::OpenPopup(window);
        state.openDialog = false;
    }
    if (state.dialog == Dialog::None || !ImGui::IsPopupOpen(window)) return;

    const auto display = ImGui::GetIO().DisplaySize;
    const float width = std::min(490 * scale, display.x - 16);
    const float offset = 12 * (1 - Ease(state.dialogReveal)) * scale;
    ImGui::SetNextWindowPos({display.x * .5f, usableHeight * .5f + offset}, ImGuiCond_Always, {.5f, .5f});
    ImGui::SetNextWindowSizeConstraints({width, 0}, {width, usableHeight - 12});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16 * scale, 15 * scale});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f * scale);
    if (ImGui::BeginPopupModal(window, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                               ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SetWindowFontScale(scale);
        const float titleWidth = ImGui::GetContentRegionAvail().x;
        const Canvas title{ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), scale, fonts};
        const Rect tape{0, 0, titleWidth / scale, 32};
        LabelTape(title, tape, Rose, Plum, 811);
        title.Text(10, 6, 20, DialogTitle(state.dialog), Ink, fonts.bold);
        ImGui::Dummy({titleWidth, 36 * scale});
        switch (state.dialog) {
            case Dialog::NewProfile:
            case Dialog::Rename: {
                if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
                ImGui::SetNextItemWidth(-1);
                const bool submitted = ImGui::InputTextWithHint("##name", "Profile name", state.name,
                    sizeof(state.name), ImGuiInputTextFlags_EnterReturnsTrue);
                if (ImGui::Button("Save") || submitted) {
                    if (SaveName()) CloseDialog();
                }
                break;
            }
            case Dialog::Delete:
                ImGui::TextWrapped("Delete %s?", state.profiles[state.dialogProfile].name.c_str());
                if (ImGui::Button("Delete")) {
                    const int oldSelection = state.profile;
                    const int removed = state.dialogProfile;
                    state.profiles.erase(state.profiles.begin() + removed);
                    state.profile = std::min(oldSelection - (oldSelection > removed),
                                             static_cast<int>(state.profiles.size() - 1));
                    CloseDialog();
                }
                break;
            case Dialog::Import:
            case Dialog::Export: {
                const bool exporting = state.dialog == Dialog::Export;
                ImGui::PushFont(fonts.mono);
                ImGui::InputTextMultiline("##config-text", state.configText, sizeof(state.configText),
                    {-1, std::min(142 * scale, usableHeight * .37f)},
                    exporting ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None);
                ImGui::PopFont();
                if (exporting) {
                    if (ImGui::Button("Copy")) ImGui::SetClipboardText(state.configText);
                } else {
                    if (ImGui::Button("Apply")) {
                        if (Deserialize(state.configText, state.Current())) CloseDialog();
                        else state.dialogError = "Invalid SHAI Pixel configuration.";
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Paste")) {
                        const char* text = ImGui::GetClipboardText();
                        if (text && std::strlen(text) < sizeof(state.configText)) {
                            std::snprintf(state.configText, sizeof(state.configText), "%s", text);
                            state.dialogError = nullptr;
                        } else {
                            state.dialogError = "Clipboard text is unavailable or too long.";
                        }
                    }
                }
                break;
            }
            case Dialog::Zoom: {
                const auto position = ImGui::GetCursorScreenPos();
                const float viewWidth = ImGui::GetContentRegionAvail().x;
                const float viewHeight = std::min(308 * scale, usableHeight * .64f);
                const Canvas c{ImGui::GetWindowDrawList(), position, scale, fonts};
                SampleFigure(c, {0, 0, viewWidth / scale, viewHeight / scale});
                ImGui::Dummy({viewWidth, viewHeight});
                break;
            }
            case Dialog::None:
                break;
        }
        if (state.dialog != Dialog::None) {
            if (state.dialog != Dialog::Zoom) ImGui::SameLine();
            const bool viewOnly = state.dialog == Dialog::Export || state.dialog == Dialog::Zoom;
            if (ImGui::Button(viewOnly ? "Close" : "Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) CloseDialog();
        }
        if (state.dialogError) ImGui::TextColored(ImColor(Rose), "%s", state.dialogError);
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
}

void Landscape(const Canvas& c, int grain) {
    const Rect rail{22, 124, 245, 344};
    Navigation(c, rail, false, grain);
    Controls(c, {299, 123, 426, 474}, grain);
    TargetPreview(c, {745, 151, 302, 436}, grain);
    ProfileList(c, {1072, 135, 184, 261}, grain);
    ConfigPanel(c, {1072, 429, 184, 159}, grain);
    if (state.Current().pages[Misc].toggles[0]) {
        Mascot(c, {28, 432, 164, 164});
        c.Path({{198,499},{220,490}}, Coral, 3);
        c.Path({{201,516},{226,516}}, Coral, 3);
        c.Path({{198,532},{220,539}}, Coral, 3);
    }
}

void Portrait(const Canvas& c, float height, int grain) {
    ImGui::SetCursorScreenPos(c.Point(2, 58));
    const bool shown = ImGui::BeginChild("##pixel-scroll", c.Size(508, height - 64), false, ImGuiWindowFlags_NoBackground);
    if (shown) {
        ImGui::SetWindowFontScale(c.scale);
        const Canvas body{ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), c.scale, fonts, c.opacity};
        Navigation(body, {19, 10, 474, 108}, true, grain);
        Controls(body, {19, 141, 474, 474}, grain);
        TargetPreview(body, {19, 649, 474, 426}, grain);
        ProfileList(body, {19, 1106, 232, 261}, grain);
        ConfigPanel(body, {270, 1106, 221, 159}, grain);
        if (state.Current().pages[Misc].toggles[0]) Mascot(body, {375, 1271, 119, 119});
        ImGui::SetCursorScreenPos(body.Point(16, 1410));
        ImGui::Dummy(c.Size(1, 1));
    }
    ImGui::EndChild();
}

void MenuHeader(const Canvas& c, float width) {
    const Canvas mark{c.draw, c.Point(3, 0), c.scale * .82f, fonts, c.opacity};
    Brand(mark, true, false);

    const Rect preview{width - 173, 10, 107, 34};
    CutButton(c, preview, Night, Mauve);
    c.Fill({preview.x + 10, preview.y + 12, 8, 8}, Lime);
    c.Center({preview.x + 17, preview.y, preview.w - 17, preview.h}, 15, "PREVIEW", Lime, fonts.mono);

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
        Portrait(c, panelHeight, grain);
    } else {
        const Canvas contents{draw, c.Point(0, -59), scale, fonts, reveal};
        Landscape(contents, grain);
    }
    ImGui::PopClipRect();
    ImGui::EndDisabled();
    ImGui::PopStyleVar(4);
    if (signedIn && state.panelOpen) DrawDialog(scale, height);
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
    state.dialog = Dialog::None;
    state.openDialog = false;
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
        const auto& misc = state.Current().pages[Misc];
        const int grain = misc.toggles[2] ? misc.sliders[0] * 3 : 0;
        draw->AddRectFilled({0, 0}, display, Night);
        if (state.loginReveal > 0) {
            const Canvas access{draw, origin, scale, fonts, Ease(state.loginReveal)};
            if (grain) Speckle(access, {6, 5, virtualWidth - 12, virtualHeight - 11}, 7693,
                               Alpha(Violet, 44), grain * 2, static_cast<float>(misc.sliders[1]));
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

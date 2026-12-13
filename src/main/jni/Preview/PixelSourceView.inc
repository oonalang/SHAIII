Icon PageIcon(SourcePage page) {
    switch (page) {
        case SourcePage::Home: return Icon::Folder;
        case SourcePage::Visuals: return Icon::Eye;
        case SourcePage::Movement: return Icon::Rocket;
        case SourcePage::Aim: return Icon::Aim;
        case SourcePage::Memory: return Icon::Disk;
        case SourcePage::Skins: return Icon::Layers;
        case SourcePage::Settings: return Icon::Gear;
        case SourcePage::About:
        case SourcePage::Build: return Icon::Box;
    }
    return Icon::Box;
}

void Navigation(const Canvas& c, Rect r, bool compact, int grain) {
    Page(c, r, 50, grain / 2);
    if (!compact) LabelTape(c, {r.x + 17, r.y - 9, 63, 21}, Mauve, Ink, 152);
    for (int i = 0; i < static_cast<int>(std::size(SourceNavigation)); ++i) {
        const auto destination = SourceNavigation[i];
        const float width = compact ? (r.w - 22) / 3 : r.w - 42;
        const Rect item = compact ? Rect{r.x + 11 + (i % 3) * width, r.y + 10 + i / 3 * 43, width - 3, 39}
                                  : Rect{r.x + 29, r.y + 20 + i * 44, width, 41};
        const auto hit = Hit(c, item, PageName(destination));
        if (hit.pressed) Navigate(destination);
        const bool selected = state.page == destination;
        if (selected) {
            CutButton(c, item.Shift(2, 3), Ink, Ink);
            CutButton(c, item, Wine, Cream);
            Speckle(c, item.Inset(4), 90, Alpha(Rose, 70), 20);
        } else if (hit.hovered) {
            c.Fill(item, Cream, 2);
        }
        const ImU32 color = selected ? Cream : Ink;
        DrawIcon(c, PageIcon(destination), item.x + 9, item.y + 8, 24, color);
        c.Text(item.x + 43, item.y + 11, compact ? 16 : 19, PageName(destination), color, fonts.bold);
        if (selected && !compact) DrawIcon(c, Icon::Chevron, item.x + item.w - 25, item.y + 10, 20, color);
        if (!selected) c.Line(item.x + 2, item.y + item.h + 1, item.x + item.w - 4, item.y + item.h + 1, Alpha(Wine, 90));
        Focus(c, item, hit);
        if (!compact) {
            const float x = item.x - 14;
            const float y = item.y + 22;
            c.Dot(x, y, 6.5f, Ink);
            c.Path({{x,y},{x-7,y-7},{x-22,y-7},{x-27,y-2},{x-25,y+5}}, Ink, 5);
            c.Path({{x,y},{x-7,y-7},{x-22,y-7},{x-27,y-2},{x-25,y+5}}, Mauve, 2);
        }
    }
}

class SourceView {
public:
    SourceView(const Canvas& canvas, float width, bool stack, int grain)
        : c(canvas), totalWidth(width), stacked(stack), grain(grain) {}

    float Bottom() const { return std::max(columns[0], columns[1]); }
    float Fps() const { return ImGui::GetIO().Framerate; }

    template <typename Draw>
    void Card(int index, const char* title, Draw draw, bool wide = false) {
        const int column = stacked ? 0 : index;
        const float cardWidth = stacked || wide ? totalWidth : (totalWidth - 19) * .5f;
        const float cardX = 9 + (stacked ? 0 : column * (cardWidth + 19));
        const float top = columns[column];
        left = cardX + 13;
        right = cardX + cardWidth - 13;
        y = top + 45;

        ImDrawListSplitter layers;
        layers.Split(c.draw, 2);
        layers.SetCurrentChannel(c.draw, 1);
        ImGui::PushID(title);
        draw();
        ImGui::PopID();

        const Rect sheet{cardX, top + 12, cardWidth, y - top + 3};
        layers.SetCurrentChannel(c.draw, 0);
        Page(c, sheet, 113 + ImHashStr(title) % 997, grain / 2);
        const Rect ribbon{cardX - 2, top, std::min(cardWidth - 11, 66 + c.TextWidth(19, title, fonts.bold)), 35};
        LabelTape(c, ribbon, Night, Cream, 97);
        c.Text(ribbon.x + 12, ribbon.y + 7, 19, title, Cream, fonts.bold);
        layers.Merge(c.draw);
        columns[column] = sheet.y + sheet.h + 19;
    }

    bool Toggle(const char* label, bool available = true) {
        auto& value = state.fixture.switches[label];
        const Rect r = Row();
        ImGui::BeginDisabled(!available);
        const HitState hit = Hit(c, r, label);
        ImGui::EndDisabled();
        if (hit.pressed) value.enabled = !value.enabled;
        value.position = Reveal(value.position, value.enabled, .13f);
        if (hit.hovered) c.Fill(r, Alpha(Cream, 180), 3);
        c.Text(r.x + 5, r.y + 10, 18, label, available ? Ink : Plum, fonts.bold);
        SwitchArt(c, r, value.enabled, Ease(value.position));
        Divider(r);
        Focus(c, r, hit);
        return value.enabled;
    }

    void Slider(const char* label, float low, float high, float initial, const char* format = "%.0f") {
        float& value = state.fixture.numbers.try_emplace(label, initial).first->second;
        value = std::clamp(value, low, high);
        float input = value;
        const Rect r = Row(59);
        const Rect track{r.x + 5, r.y + 31, r.w - 10, 12};
        ImGui::SetCursorScreenPos(c.Point(track.x, r.y + 22));
        ImGui::SetNextItemWidth(track.w * c.scale);
        ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, 18 * c.scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, c.Size(0, 6));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4());
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4());
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4());
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4());
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4());
        ImGui::PushID(label);
        const bool changed = ImGui::SliderFloat("##range", &input, low, high, "", ImGuiSliderFlags_NoInput);
        ImGui::PopID();
        const bool focused = ImGui::IsItemFocused();
        ImGui::PopStyleColor(5);
        ImGui::PopStyleVar(2);
        if (custom::touch::Tap() && ImGui::IsItemDeactivated() && ImGui::IsItemHovered()) {
            const float at = (ImGui::GetIO().MousePos.x - c.Point(track.x + 10, 0).x) / c.scale;
            value = low + std::clamp(at / (track.w - 20), 0.f, 1.f) * (high - low);
        } else if (changed && !custom::touch::Suppressed()) {
            value = input;
        }

        char number[20];
        std::snprintf(number, sizeof(number), format, value);
        c.Text(r.x + 5, r.y + 4, 17, label, Ink, fonts.bold);
        c.Text(right - 5 - c.TextWidth(17, number, fonts.mono), r.y + 4, 17, number, Ink, fonts.mono);
        const float knob = track.x + 10 + (track.w - 20) * (value - low) / (high - low);
        CutButton(c, track, Mauve, Ink);
        c.Fill({track.x + 3, track.y + 2, knob - track.x - 2, 8}, Accent());
        CutButton(c, {knob - 9, track.y - 6, 18, 24}, Cream, Ink);
        if (focused) c.Border(track.Inset(-5), Accent(), 1.2f, 2);
        Divider(r);
    }

    int Choice(const char* label, std::initializer_list<const char*> options) {
        int& selected = state.fixture.choices[label];
        if (BeginChoice(label, options.begin()[selected])) {
            int i = 0;
            for (const char* option : options) {
                if (ImGui::Selectable(option, i == selected)) selected = i;
                ++i;
            }
            ImGui::EndCombo();
            ImGui::PopID();
        }
        return selected;
    }

    void Blueprints(const char* label, std::initializer_list<const char*> values) {
        unsigned& choices = state.fixture.blueprintTiers;
        const char* summary = *values.begin();
        unsigned selected = 0;
        unsigned bit = 1;
        for (const char* const* tier = values.begin() + 1; tier != values.end(); ++tier, bit <<= 1) {
            if (choices & bit) {
                summary = *tier;
                ++selected;
            }
        }
        if (selected > 1) summary = "Multiple tiers";
        if (BeginChoice(label, summary)) {
            constexpr auto keepOpen = ImGuiSelectableFlags_DontClosePopups;
            if (ImGui::Selectable(*values.begin(), choices == 0, keepOpen)) choices = 0;
            bit = 1;
            for (const char* const* tier = values.begin() + 1; tier != values.end(); ++tier, bit <<= 1) {
                if (ImGui::Selectable(*tier, (choices & bit) != 0, keepOpen)) choices ^= bit;
            }
            ImGui::EndCombo();
            ImGui::PopID();
        }
    }

    bool Disclosure(const char* label) {
        auto& open = state.fixture.sections[label];
        const Rect r = Row();
        if (PaperButton(c, r.Inset(3), open ? Icon::Sliders : Icon::Chevron, label, 16)) open = !open;
        return open;
    }

    void Color(const char* label, std::array<float, 3> initial) {
        auto& rgb = state.fixture.colors.try_emplace(label, initial).first->second;
        const Rect r = Row();
        c.Text(r.x + 5, r.y + 10, 17, label, Ink, fonts.bold);
        ImGui::SetCursorScreenPos(c.Point(right - 46, r.y + 4));
        ImGui::PushID(label);
        ImGui::ColorEdit3("##color", rgb.data(), ImGuiColorEditFlags_NoInputs);
        ImGui::PopID();
        Divider(r);
    }

    void ResetNumber(const char* label, float value) {
        state.fixture.numbers[label] = value;
    }

    void ResetCrosshair() {
        for (const char* key : {"Crosshair size", "Crosshair gap", "Crosshair thickness", "Crosshair outline",
                                "Crosshair opacity", "Horizontal offset", "Vertical offset"}) {
            state.fixture.numbers.erase(key);
        }
        state.fixture.choices.erase("Crosshair style");
        state.fixture.colors.erase("Crosshair color");
        state.fixture.switches.erase("Center dot");
    }

    bool Button(const char* name, bool enabled = true) {
        const Rect r = Row().Inset(2);
        ImGui::BeginDisabled(!enabled);
        const bool pressed = PaperButton(c, r, Icon::Chevron, name, 16);
        ImGui::EndDisabled();
        return pressed;
    }

    void Route(const char* name, SourcePage destination) {
        if (Button(name)) Navigate(destination);
    }

    void Text(const char* text) {
        ImGui::SetCursorScreenPos(c.Point(left + 5, y + 5));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (right - left - 10) * c.scale);
        ImGui::PushStyleColor(ImGuiCol_Text, c.Tint(Ink));
        ImGui::TextUnformatted(text);
        ImGui::PopStyleColor();
        ImGui::PopTextWrapPos();
        y += std::max(24.f, ImGui::GetItemRectSize().y / c.scale + 12);
    }

    void CodPoints() {
        const Rect r = Row(48).Inset(3);
        ImGui::SetCursorScreenPos(c.Point(r.x, r.y));
        ImGui::SetNextItemWidth(r.w * c.scale);
        ImGui::InputTextWithHint("##cod_points", "Cod Points", state.fixture.codPoints, sizeof(state.fixture.codPoints),
            ImGuiInputTextFlags_CallbackCharFilter, [](ImGuiInputTextCallbackData* data) -> int {
                return data->EventChar < '0' || data->EventChar > '9';
            });
    }

    void Skins() {
        const Rect r = Row(45).Inset(3);
        ImGui::SetCursorScreenPos(c.Point(r.x, r.y));
        if (state.fixture.focusSkinSearch) {
            ImGui::SetKeyboardFocusHere();
            state.fixture.focusSkinSearch = false;
        }
        ImGui::SetNextItemWidth((r.w - 148) * c.scale);
        ImGui::InputTextWithHint("##SKINHAX_SEARCH", "Search skins", state.fixture.skinSearch, sizeof(state.fixture.skinSearch));
        if (PaperButton(c, {r.x + r.w - 135, r.y, 135, r.h}, Icon::Chevron, "KEYBOARD", 15)) state.fixture.focusSkinSearch = true;
        Choice("Rarity", {"ALL (0)", "MYTHIC (0)", "LEGENDARY (0)", "EPIC (0)", "COMMON (0)"});
        Text("Weapon skin data comes from the game catalog. The standalone preview has an empty list.");
        Button("APPLY SELECTED SKIN", false);
    }

    void Device() {
        Property("MODEL", "ro.product.model");
        Property("BRAND", "ro.product.brand");
        Property("MANUFACTURER", "ro.product.manufacturer");
        Property("ANDROID", "ro.build.version.release");
        Property("API LEVEL", "ro.build.version.sdk");
        Property("CPU ABI", "ro.product.cpu.abi");
        Property("HARDWARE", "ro.hardware");
        Property("CHIPSET", "ro.board.platform");
        char value[160];
        struct sysinfo memory{};
        if (sysinfo(&memory) == 0) {
            const double gib = static_cast<double>(memory.totalram) * memory.mem_unit / (1024.0 * 1024.0 * 1024.0);
            std::snprintf(value, sizeof(value), "RAM  %.1f GB", gib);
            Text(value);
        }
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        std::snprintf(value, sizeof(value), "SCREEN  %d × %d", static_cast<int>(size.x), static_cast<int>(size.y));
        Text(value);
        const auto* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        std::snprintf(value, sizeof(value), "GPU  %s", renderer ? renderer : "N/A");
        Text(value);
        std::snprintf(value, sizeof(value), "FPS  %.0f", Fps());
        Text(value);
    }

    void Build() {
        Text("Built " __DATE__ " at " __TIME__);
#if defined(__aarch64__)
        Text("Architecture: ARM64-V8A");
#elif defined(__x86_64__)
        Text("Architecture: X86_64");
#endif
#ifdef NDEBUG
        Text("Configuration: RELEASE");
#else
        Text("Configuration: DEBUG");
#endif
    }

    void Toolchain() {
#if defined(__clang__)
        Text("Compiler: Clang " __clang_version__);
#elif defined(__GNUC__)
        Text("Compiler: GCC " __VERSION__);
#endif
        Text("Language: C++17");
        Text("Dear ImGui " IMGUI_VERSION " / OpenGL ES 3");
    }

private:
    const Canvas& c;
    float totalWidth;
    bool stacked;
    int grain;
    float columns[2]{5, 5};
    float left = 0, right = 0, y = 0;

    Rect Row(float height = 40) {
        const Rect r{left, y, right - left, height};
        y += height + 1;
        return r;
    }

    void Divider(Rect r) {
        c.Line(r.x + 2, r.y + r.h, r.x + r.w - 2, r.y + r.h, Alpha(Wine, 73));
    }

    bool BeginChoice(const char* label, const char* preview) {
        const Rect r = Row();
        const float combo = r.w * .47f;
        c.Clip({r.x, r.y, r.w - combo - 4, r.h});
        c.Text(r.x + 5, r.y + 10, 17, label, Ink, fonts.bold);
        c.draw->PopClipRect();
        Divider(r);
        ImGui::SetCursorScreenPos(c.Point(right - combo, r.y + 3));
        ImGui::SetNextItemWidth(combo * c.scale);
        ImGui::PushID(label);
        const bool open = ImGui::BeginCombo("##choice", preview);
        if (open) {
            // The combo owns its own window and inherits the interaction ID from this row.
            ImGui::SetWindowFontScale(c.scale * .75f);
        }
        if (!open) ImGui::PopID();
        return open;
    }

    void Property(const char* label, const char* key) {
        char value[128]{};
#if defined(__ANDROID__)
        __system_property_get(key, value);
#else
        (void)key;
#endif
        char line[160];
        std::snprintf(line, sizeof(line), "%s  %s", label, value[0] ? value : "N/A");
        Text(line);
    }
};

void PageContents(const Canvas& c, Rect viewport, bool stacked, int grain) {
    const float progress = Ease(state.pageReveal);
    const Rect title{viewport.x + 4, viewport.y - 52, std::min(298.f, viewport.w - 18), 46};
    LabelTape(c, title, Night, Cream, 183);
    DrawIcon(c, PageIcon(state.page), title.x + 13, title.y + 7, 31, Accent());
    c.Text(title.x + 58, title.y + 7, 29, PageName(state.page), Cream, fonts.bold);

    ImGui::SetCursorScreenPos(c.Point(viewport.x, viewport.y));
    ImGui::PushID(static_cast<int>(state.page));
    if (ImGui::BeginChild("##pixel-scroll", c.Size(viewport.w, viewport.h), false, ImGuiWindowFlags_NoBackground)) {
        ImGui::SetWindowFontScale(c.scale * .75f);
        const auto position = ImGui::GetCursorScreenPos();
        const Canvas content{ImGui::GetWindowDrawList(),
            {position.x + 8 * (1 - progress) * c.scale, position.y}, c.scale, c.fonts,
            c.opacity * (.55f + .45f * progress)};
        SourceView page(content, viewport.w - 35, stacked, grain);
        DrawSourcePage(page, state.page);
        ImGui::SetCursorScreenPos(content.Point(9, page.Bottom() + 4));
        ImGui::Dummy(c.Size(1, 1));
    }
    ImGui::EndChild();
    ImGui::PopID();
}

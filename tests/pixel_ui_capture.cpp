#include "Preview/PixelUI.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <jni.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

extern "C" jboolean Java_com_android_support_ImGuiView_nativeFrame(JNIEnv*, jclass, jint, jint);
extern "C" void Java_com_android_support_ImGuiView_nativeDestroy(JNIEnv*, jclass);

namespace {
std::unordered_map<std::string, ImRect> items;
std::unordered_map<ImGuiID, ImRect> itemBounds;
int width = 1280, height = 720;
}

void ImGuiTestEngineHook_ItemAdd(ImGuiContext*, ImGuiID id, const ImRect& bounds, const ImGuiLastItemData*) {
    if (id) itemBounds.insert_or_assign(id, bounds);
}
void ImGuiTestEngineHook_ItemInfo(ImGuiContext* ctx, ImGuiID id, const char* label, ImGuiItemStatusFlags status) {
    if (ctx->LastItemData.ID == id && (status & ImGuiItemStatusFlags_Visible)) {
        items.insert_or_assign(label, ctx->LastItemData.Rect);
    }
}
void ImGuiTestEngineHook_Log(ImGuiContext*, const char*, ...) {}
const char* ImGuiTestEngine_FindItemDebugLabel(ImGuiContext*, ImGuiID) { return nullptr; }

namespace {
void Frame() {
    items.clear();
    itemBounds.clear();
    auto& io = ImGui::GetIO();
    io.DisplaySize = {static_cast<float>(width), static_cast<float>(height)};
    io.DeltaTime = 1.f / 60;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT);
    PixelUI::Draw();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    assert(glGetError() == GL_NO_ERROR);
    assert(GImGui->StyleVarStack.empty() && GImGui->ColorStack.empty());
    for (int i = 0; i < ImGui::GetDrawData()->CmdListsCount; ++i) {
        assert(ImGui::GetDrawData()->CmdLists[i]->VtxBuffer.Size < 65536);
    }
}

void Frames(int count) {
    for (int i = 0; i < count; ++i) Frame();
}

void Save(const std::filesystem::path& path) {
    std::vector<unsigned char> pixels(width * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    std::ofstream output(path, std::ios::binary);
    output << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            output.write(reinterpret_cast<const char*>(&pixels[(y * width + x) * 4]), 3);
        }
    }
    assert(output.good());
}

ImRect Item(const char* name) {
    const auto it = items.find(name);
    if (it == items.end()) std::fprintf(stderr, "Item unavailable: %s (%dx%d)\n", name, width, height);
    assert(it != items.end());
    return it->second;
}

void CheckClearMargins() {
    unsigned char backdrop[4]{}, top[4]{}, bottom[4]{}, right[4]{};
    glReadPixels(1, height / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, backdrop);
    glReadPixels(width / 2, height - 34, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, top);
    glReadPixels(width / 2, 34, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, bottom);
    glReadPixels(width - 2, height / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, right);
    assert(std::memcmp(backdrop, top, 4) == 0);
    assert(std::memcmp(backdrop, bottom, 4) == 0);
    assert(std::memcmp(backdrop, right, 4) == 0);
}

void Pointer(ImVec2 point, ImGuiMouseSource source) {
    auto& io = ImGui::GetIO();
    io.AddMouseSourceEvent(source);
    io.AddMousePosEvent(point.x, point.y);
    Frame();
}

void Button(bool pressed) {
    ImGui::GetIO().AddMouseButtonEvent(0, pressed);
    Frame();
}

void Click(ImVec2 point, ImGuiMouseSource source = ImGuiMouseSource_Mouse) {
    Pointer(point, source);
    Button(true);
    Button(false);
    Frame();
}

void Click(const char* name) { Click(Item(name).GetCenter()); }

void CheckAccess(const std::filesystem::path& folder) {
    Frames(20);
    Save(folder / "pixel-sign-in.ppm");
    width = 480;
    height = 840;
    Frames(2);
    Save(folder / "pixel-sign-in-portrait.ppm");
    width = 1280;
    height = 720;
    Frames(2);
    Click("##demo-key");
    ImGui::GetIO().AddInputCharactersUTF8("wrong");
    Frame();
    Click("Sign in");
    Frames(16);
    assert(items.count("Visuals") == 0);
    Save(folder / "pixel-sign-in-checking.ppm");
    Frames(25);
    assert(items.count("Visuals") == 0);
    Save(folder / "pixel-sign-in-retry.ppm");
    Click("Use demo key");
    Click("Sign in");
    Frames(37);
    const float enteringY = Item("Visuals").Min.y;
    Frames(18);
    assert(enteringY - Item("Visuals").Min.y > 20);
    assert(items.count("Sign in") == 0);
}

void OpenPage(const char* label) {
    Click(label);
    Frames(12);
}

const ImGuiWindow* ContentWindow() {
    for (const auto* window : GImGui->Windows) {
        if (window->Active && std::strstr(window->Name, "/##pixel-scroll_")) return window;
    }
    return nullptr;
}

ImRect Control(const char* card, const char* label, const char* name) {
    const auto* window = ContentWindow();
    assert(window);
    const auto group = ImHashStr(card, 0, window->ID);
    const auto field = ImHashStr(label, 0, group);
    return itemBounds.at(ImHashStr(name, 0, field));
}

void CheckLandscape(const std::filesystem::path& folder) {
    Frames(2);
    CheckClearMargins();
    const auto chrome = Item("Minimize dashboard");
    assert(chrome.Min.y > height * .10f && chrome.Max.x < width * .92f);
    OpenPage("Visuals");
    Item("Enable ESP");
    Save(folder / "pixel-visuals.ppm");
    OpenPage("Movement");
    Item("No Crouch");
    Save(folder / "pixel-movement.ppm");
    assert(items.count("##range") != 0);
    const auto expand = Item("Long slide").GetCenter();
    Click(expand);
    Control("Movement", "Slide range", "##range");
    OpenPage("Aim");
    Item("Triggerbot");
    Item("Aimlock");
    assert(items.count("Enable Aimbot") == 0 && items.count("New Profile") == 0);
    Save(folder / "pixel-landscape.ppm");
    Click("Crosshair");
    assert(items.count("Reset crosshair") != 0);
    const auto chooser = Control("Triggerbot", "Crosshair style", "##choice");
    Click(chooser.GetCenter());
    Click("Cross");
    Item("Crosshair adjustments");
    Click("Reset crosshair");
    Item("Crosshair");
    Click("Crosshair");

    const auto target = Control("Assistance", "Target", "##choice");
    Click(target.GetCenter());
    Click("Chest");
    const auto fov = Control("Assistance", "Field of view", "##range");
    Click(ImVec2(fov.Min.x + fov.GetWidth() * .67f, fov.GetCenter().y));

    OpenPage("Memory");
    Item("No recoil");
    Click("Adjustable Hitbox");
    Control("Hitbox", "Hitbox Size", "##range");
    OpenPage("Skins");
    Item("KEYBOARD");
    assert(!items.count("Auto Shoot"));
    OpenPage("Settings");
    Item("Equippable Blueprints");
    Item("Maximum frame rate");
    OpenPage("Home");
    Click("About");
    Click("Build details");
    assert(items.count("Triggerbot") == 0);
    OpenPage("Aim");
    Click("Minimize dashboard");
    Frames(18);
    assert(items.count("Triggerbot") == 0 && items.count("Minimize dashboard") == 0);
    const auto launcher = Item("Open dashboard");
    assert(launcher.Min.x > width * .85f && launcher.GetHeight() < height * .08f);
    CheckClearMargins();
    Save(folder / "pixel-minimized.ppm");
    Click("Open dashboard");
    Frames(18);
    Item("Triggerbot");
}

void CheckPortrait(const std::filesystem::path& folder) {
    width = 480;
    height = 840;
    Frames(2);
    CheckClearMargins();
    Save(folder / "pixel-portrait.ppm");
    const auto* window = ContentWindow();
    assert(window && window->ScrollMax.y > 85);
    const auto toggle = Item("Triggerbot").GetCenter();
    Pointer(toggle, ImGuiMouseSource_TouchScreen);
    Button(true);
    Pointer({toggle.x, toggle.y - 165}, ImGuiMouseSource_TouchScreen);
    Button(false);
    Frame();
    assert(window->Scroll.y >= 150);

    Pointer(window->InnerClipRect.GetCenter(), ImGuiMouseSource_Mouse);
    ImGui::GetIO().AddMouseWheelEvent(0, -50);
    Frames(4);
    Save(folder / "pixel-portrait-scrolled.ppm");
    const auto slider = Control("Assistance", "Field of view", "##range");
    assert(window->InnerClipRect.Overlaps(slider));
}

void CheckReducedMotion() {
    width = 1280;
    height = 720;
    Frames(2);
    Click("Preview options");
    Click("Reduce motion");
    Click("Preview options");
    Click("Sign out");
    Click("Use demo key");
    Click("Sign in");
    Frames(37);
    const auto position = Item("Visuals").Min.y;
    Frames(4);
    assert(Item("Visuals").Min.y == position);
    Click("Minimize dashboard");
    assert(items.count("Visuals") == 0);
    Click("Open dashboard");
    assert(items.count("Visuals") != 0);
}
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::filesystem::path folder = argv[1];
    std::filesystem::create_directories(folder);

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    assert(eglInitialize(display, nullptr, nullptr) && eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint configAttributes[]{EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                                    EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE};
    EGLConfig config = nullptr;
    EGLint configs = 0;
    assert(eglChooseConfig(display, configAttributes, &config, 1, &configs) && configs == 1);
    const EGLint surfaceAttributes[]{EGL_WIDTH, 1280, EGL_HEIGHT, 900, EGL_NONE};
    EGLSurface surface = eglCreatePbufferSurface(display, config, surfaceAttributes);
    const EGLint contextAttributes[]{EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    assert(eglMakeCurrent(display, surface, surface, context));

    Java_com_android_support_ImGuiView_nativeFrame(nullptr, nullptr, width, height);
    assert(glGetError() == GL_NO_ERROR);
    GImGui->TestEngineHookItems = true;
    CheckAccess(folder);
    CheckLandscape(folder);
    width = 854; height = 480;
    Frame();
    Save(folder / "pixel-small-landscape.ppm");
    CheckPortrait(folder);
    CheckReducedMotion();
    Java_com_android_support_ImGuiView_nativeDestroy(nullptr, nullptr);
    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);
    std::puts("Pixel ImGui sign-in, source pages, animation, navigation and touch checks passed.");
}

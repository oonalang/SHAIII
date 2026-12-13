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
#include <sstream>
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

ImRect DashboardItem(const char* name, const char* scope = nullptr) {
    const auto* window = ImGui::FindWindowByName("SHAI Pixel##pixel-root");
    assert(window);
    const ImGuiID seed = scope ? ImHashStr(scope, 0, window->ID) : window->ID;
    return itemBounds.at(ImHashStr(name, 0, seed));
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

std::string Export() {
    Click("Export");
    Click("Copy");
    const char* text = ImGui::GetClipboardText();
    assert(text);
    std::string payload = text;
    Click("Close");
    return payload;
}

struct AimLine {
    int target, enabled, fov;
};

AimLine ReadAim(const std::string& text) {
    AimLine out{};
    std::istringstream in(text);
    std::string format;
    int version, point, shoot, lock, smooth;
    assert(in >> format >> version >> out.target >> point >> out.enabled >> shoot >> lock >> out.fov >> smooth);
    assert(format == "SHAI-PIXEL" && version == 1);
    return out;
}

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
    assert(items.count("AIMBOT") == 0);
    Save(folder / "pixel-sign-in-checking.ppm");
    Frames(25);
    assert(items.count("AIMBOT") == 0);
    Save(folder / "pixel-sign-in-retry.ppm");
    Click("Use demo key");
    Click("Sign in");
    Frames(37);
    const float enteringY = Item("AIMBOT").Min.y;
    Frames(18);
    assert(enteringY - Item("AIMBOT").Min.y > 20);
    assert(items.count("Sign in") == 0);
}

void CheckLandscape(const std::filesystem::path& folder) {
    Frame();
    Frame();
    CheckClearMargins();
    const auto chrome = Item("Minimize dashboard");
    assert(chrome.Min.y > height * .10f && chrome.Max.x < width * .92f);
    Save(folder / "pixel-landscape.ppm");
    const auto baseline = Export();
    assert(ReadAim(baseline).fov == 120);
    const char* pages[]{"VISUALS", "PLAYER", "MOVEMENT", "MISC", "SETTINGS", "AIMBOT"};
    const char* widgets[]{"Bounding Box", "Silhouette", "Path", "Mascot", "Preview Grid", "Enable Aimbot"};
    for (int i = 0; i < 6; ++i) {
        Click(pages[i]);
        Item(widgets[i]);
    }
    Click("Enable Aimbot");
    const auto fov = DashboardItem("##slider", "FOV");
    Click(ImVec2(fov.Min.x + fov.GetWidth() * .84f, fov.GetCenter().y));
    Click(DashboardItem("##target").GetCenter());
    Click("Friendly");
    const auto changed = ReadAim(Export());
    assert(changed.enabled == 0 && changed.fov > 140 && changed.target == 2);

    Click("Import");
    ImGui::SetClipboardText("invalid");
    Click("Paste");
    Click("Apply");
    assert(items.count("Apply") != 0);
    ImGui::SetClipboardText(baseline.c_str());
    Click("Paste");
    Click("Apply");
    assert(Export() == baseline);

    Click("New Profile");
    ImGui::GetIO().AddInputCharactersUTF8("Pixel test");
    Frame();
    Click("Save");
    assert(items.count("Save") == 0);
    assert(Export() == baseline);
    Click("Profile options");
    Click("Rename");
    ImGui::GetIO().AddInputCharactersUTF8("Capture profile");
    Frame();
    Click("Save");
    assert(items.count("Save") == 0);
    Click("Profile options");
    Click("Delete");
    Click("Delete");
    assert(Export() == baseline);

    Click("Expand preview");
    Save(folder / "pixel-expanded.ppm");
    Click("Close");
    Click("Minimize dashboard");
    Frames(18);
    assert(items.count("Enable Aimbot") == 0);
    assert(items.count("Minimize dashboard") == 0);
    const auto launcher = Item("Open dashboard");
    assert(launcher.Min.x > width * .85f && launcher.GetHeight() < height * .08f);
    CheckClearMargins();
    Save(folder / "pixel-minimized.ppm");
    Click("Open dashboard");
    Frames(18);
    Item("Enable Aimbot");
}

void CheckPortrait(const std::filesystem::path& folder, const std::string& baseline) {
    width = 480; height = 840;
    Frame();
    Frame();
    CheckClearMargins();
    Save(folder / "pixel-portrait.ppm");
    const ImGuiWindow* window = nullptr;
    for (const auto* candidate : GImGui->Windows) {
        if (candidate->Active && std::strstr(candidate->Name, "/##pixel-scroll_")) {
            window = candidate;
            break;
        }
    }
    assert(window && window->ScrollMax.y > 200);
    const auto toggle = Item("Enable Aimbot").GetCenter();
    Pointer(toggle, ImGuiMouseSource_TouchScreen);
    Button(true);
    Pointer({toggle.x, toggle.y - 180}, ImGuiMouseSource_TouchScreen);
    Button(false);
    Frame();
    assert(window->Scroll.y >= 175);

    const auto slider = Item("##slider").GetCenter();
    Pointer({slider.x + 55, slider.y}, ImGuiMouseSource_TouchScreen);
    Button(true);
    Pointer({slider.x + 55, slider.y - 80}, ImGuiMouseSource_TouchScreen);
    Button(false);
    Frame();
    assert(window->Scroll.y >= 250);

    ImGui::GetIO().AddMouseWheelEvent(0, -50);
    Frame();
    Frame();
    Save(folder / "pixel-portrait-scrolled.ppm");
    assert(Export() == baseline);
}

void CheckReducedMotion() {
    width = 1280;
    height = 720;
    Frames(2);
    Click("SETTINGS");
    Frames(12);
    Click("Motion on");
    Click("Sign out");
    Click("Use demo key");
    Click("Sign in");
    Frames(37);
    const auto position = Item("AIMBOT").Min.y;
    Frames(4);
    assert(Item("AIMBOT").Min.y == position);
    Click("Minimize dashboard");
    assert(items.count("Enable Aimbot") == 0);
    Click("Open dashboard");
    assert(items.count("Enable Aimbot") != 0);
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
    CheckPortrait(folder, Export());
    CheckReducedMotion();
    Java_com_android_support_ImGuiView_nativeDestroy(nullptr, nullptr);
    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);
    std::puts("Pixel ImGui sign-in, animation, navigation, profile, config and touch checks passed.");
}

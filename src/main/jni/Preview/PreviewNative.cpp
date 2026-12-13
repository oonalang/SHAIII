#include <jni.h>
#include <GLES3/gl3.h>
#include <chrono>
#include <algorithm>
#include <cstring>
#include <string>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"
#include "PixelUI.h"

namespace {
using Clock = std::chrono::steady_clock;
Clock::time_point lastFrame;
int previousWidth = 0, previousHeight = 0;
float bottomInset = 0;
JavaVM* javaVm = nullptr;
jweak clipboardOwner = nullptr;
jmethodID readClipboard = nullptr, writeClipboard = nullptr;
std::string clipboardText;

JNIEnv* ClipboardEnv() {
    JNIEnv* env = nullptr;
    if (!clipboardOwner || !javaVm ||
        javaVm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) return nullptr;
    return env;
}

const char* GetClipboard(void*) {
    auto* env = ClipboardEnv();
    if (!env) return nullptr;
    jobject view = env->NewLocalRef(clipboardOwner);
    if (!view) return nullptr;
    auto bytes = static_cast<jbyteArray>(env->CallObjectMethod(view, readClipboard));
    env->DeleteLocalRef(view);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (!bytes) return nullptr;
    clipboardText.resize(env->GetArrayLength(bytes));
    env->GetByteArrayRegion(bytes, 0, static_cast<jsize>(clipboardText.size()),
                            reinterpret_cast<jbyte*>(clipboardText.data()));
    env->DeleteLocalRef(bytes);
    return clipboardText.c_str();
}

void SetClipboard(void*, const char* text) {
    auto* env = ClipboardEnv();
    if (!env) return;
    jobject view = env->NewLocalRef(clipboardOwner);
    if (!view) return;
    const auto length = static_cast<jsize>(std::strlen(text));
    jbyteArray bytes = env->NewByteArray(length);
    if (bytes) {
        env->SetByteArrayRegion(bytes, 0, length, reinterpret_cast<const jbyte*>(text));
        env->CallVoidMethod(view, writeClipboard, bytes);
        env->DeleteLocalRef(bytes);
    }
    env->DeleteLocalRef(view);
    if (env->ExceptionCheck()) env->ExceptionClear();
}

void ReleaseClipboard(JNIEnv* env) {
    if (clipboardOwner) env->DeleteWeakGlobalRef(clipboardOwner);
    clipboardOwner = nullptr;
}

void Destroy() {
    if (!ImGui::GetCurrentContext()) return;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui::DestroyContext();
    PixelUI::ResetTouch();
}
void Create() {
    Destroy();
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.BackendPlatformName = "studio_android_surface";
    io.ConfigInputTrickleEventQueue = true;
    PixelUI::Initialize(io);
    if (clipboardOwner && readClipboard && writeClipboard) {
        io.GetClipboardTextFn = GetClipboard;
        io.SetClipboardTextFn = SetClipboard;
    }
    ImGui_ImplOpenGL3_Init("#version 300 es");
    lastFrame = Clock::now();
    previousWidth = previousHeight = 0;
}
ImGuiKey Key(int key) {
    switch (key) {
        case 19: return ImGuiKey_UpArrow;
        case 20: return ImGuiKey_DownArrow;
        case 21: return ImGuiKey_LeftArrow;
        case 22: return ImGuiKey_RightArrow;
        case 61: return ImGuiKey_Tab;
        case 62: return ImGuiKey_Space;
        case 66: return ImGuiKey_Enter;
        case 67: return ImGuiKey_Backspace;
        case 111: return ImGuiKey_Escape;
        case 112: return ImGuiKey_Delete;
        case 122: return ImGuiKey_Home;
        case 123: return ImGuiKey_End;
        default: return ImGuiKey_None;
    }
}
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_ImGuiView_nativeCreate(JNIEnv* env, jobject view) {
    ReleaseClipboard(env);
    env->GetJavaVM(&javaVm);
    jclass type = env->GetObjectClass(view);
    readClipboard = env->GetMethodID(type, "readPixelClipboard", "()[B");
    writeClipboard = readClipboard ? env->GetMethodID(type, "writePixelClipboard", "([B)V") : nullptr;
    env->DeleteLocalRef(type);
    if (readClipboard && writeClipboard) clipboardOwner = env->NewWeakGlobalRef(view);
    if (env->ExceptionCheck()) env->ExceptionClear();
    Create();
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_ImGuiView_nativeDestroy(JNIEnv* env, jclass) {
    Destroy();
    ReleaseClipboard(env);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_android_support_ImGuiView_nativeFrame(JNIEnv*, jclass, jint width, jint height) {
    if (width <= 0 || height <= 0) return JNI_FALSE;
    if (!ImGui::GetCurrentContext()) Create();
    auto& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)width, (float)height);
    io.DisplayFramebufferScale = ImVec2(1, 1);
    const auto now = Clock::now();
    io.DeltaTime = std::max(.001f, std::min(.1f, std::chrono::duration<float>(now-lastFrame).count()));
    lastFrame = now;
    if (width != previousWidth || height != previousHeight) {
        if (GImGui->ActiveId != GImGui->InputTextState.ID) ImGui::ClearActiveID();
        PixelUI::ResetTouch();
        previousWidth = width;
        previousHeight = height;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
    glViewport(0, 0, width, height);
    glClearColor(.065f, .08f, .09f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    PixelUI::Draw(bottomInset);
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return io.WantTextInput ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_ImGuiView_nativeTouch(JNIEnv*, jclass, jint action, jfloat x, jfloat y) {
    if (!ImGui::GetCurrentContext()) return;
    auto& io = ImGui::GetIO();
    if (action == 3) {
        GImGui->InputEventsQueue.clear();
        io.ClearInputKeys();
        if (GImGui->ActiveId != GImGui->InputTextState.ID) ImGui::ClearActiveID();
        PixelUI::ResetTouch();
        return;
    }
    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    io.AddMousePosEvent(x, y);
    if (action == 0) {
        io.AddMouseButtonEvent(0, true);
    } else if (action == 1) {
        io.AddMouseButtonEvent(0, false);
    }
}
extern "C" JNIEXPORT void JNICALL
Java_com_android_support_ImGuiView_nativeScroll(JNIEnv*, jclass, jfloat x, jfloat y) {
    if (ImGui::GetCurrentContext()) ImGui::GetIO().AddMouseWheelEvent(x, y);
}
extern "C" JNIEXPORT void JNICALL
Java_com_android_support_ImGuiView_nativeBottomInset(JNIEnv*, jclass, jint pixels) {
    bottomInset = static_cast<float>(std::max(0, static_cast<int>(pixels)));
}
extern "C" JNIEXPORT void JNICALL
Java_com_android_support_ImGuiView_nativeKey(JNIEnv*, jclass, jint key, jboolean down) {
    if (!ImGui::GetCurrentContext()) return;
    const auto mapped = Key(key);
    if (mapped != ImGuiKey_None) ImGui::GetIO().AddKeyEvent(mapped, down == JNI_TRUE);
}
extern "C" JNIEXPORT void JNICALL
Java_com_android_support_ImGuiView_nativeText(JNIEnv* env, jclass, jstring text) {
    if (!text || !ImGui::GetCurrentContext()) return;

    const jchar* chars = env->GetStringChars(text, nullptr);
    if (!chars) return;
    const jsize length = env->GetStringLength(text);
    for (jsize i = 0; i < length; ++i) ImGui::GetIO().AddInputCharacterUTF16(chars[i]);
    env->ReleaseStringChars(text, chars);
}

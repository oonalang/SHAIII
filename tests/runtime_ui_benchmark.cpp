#define main capture_suite_main
#include "compact_ui_capture.cpp"
#undef main
#include "../src/main/jni/Runtime/OverlaySchedule.h"
#include <chrono>

int main() {
    const auto platform=reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    if(!platform) return 1;
    const auto display=platform(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
    EGLint major=0,minor=0;
    if(!eglInitialize(display,&major,&minor) || !eglBindAPI(EGL_OPENGL_ES_API)) return 1;
    const EGLint attributes[]{EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
        EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig config;EGLint count=0;
    if(!eglChooseConfig(display,attributes,&config,1,&count) || !count) return 1;
    const EGLint contextAttributes[]{EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto context=eglCreateContext(display,config,EGL_NO_CONTEXT,contextAttributes);
    const EGLint surfaceAttributes[]{EGL_WIDTH,1280,EGL_HEIGHT,720,EGL_NONE};
    const auto surface=eglCreatePbufferSurface(display,config,surfaceAttributes);
    if(!eglMakeCurrent(display,surface,surface,context)) return 1;
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;
    StudioUI::Initialize(io);InitializePreviewState();
    StudioUI::Page=1;StudioUI::ContentVisible=true;
    pickup::available=slide_fatigue::available=true;
    if(!ImGui_ImplOpenGL3_Init("#version 300 es")) return 1;
    using Clock=std::chrono::steady_clock;
    std::uint64_t tick=0;
    for(int run=-1;run<4;++run) {
        const bool scheduled=run>=0 && (run%2)==1;
        const int swaps=run<0?120:600;
        overlay_runtime::Schedule schedule;
        int builds=0;double layoutMs=0,lastBuild=double(tick)*.001-.001;
        glFinish();const auto start=Clock::now();
        for(int frame=0;frame<swaps;++frame,++tick) {
            const double now=double(tick)*.001;
            Background(1280,720);
            if(!scheduled || schedule.Due(now,1280,720,1,2)) {
                ++builds;
                io.DisplaySize=ImVec2(1280,720);io.DeltaTime=static_cast<float>(now-lastBuild);lastBuild=now;
                ImGui_ImplOpenGL3_NewFrame();
                auto measured=Clock::now();ImGui::NewFrame();
                layoutMs+=std::chrono::duration<double,std::milli>(Clock::now()-measured).count();
                clay::Capture(1280,720,true,false,ImGui::GetTime());
                measured=Clock::now();StudioUI::Draw();ImGui::Render();
                layoutMs+=std::chrono::duration<double,std::milli>(Clock::now()-measured).count();
            }
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            if(glGetError()!=GL_NO_ERROR) return 2;
        }
        glFinish();
        const double totalMs=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        if(run>=0) {
            std::printf("{\"mode\":\"%s\",\"swaps\":%d,\"builds\":%d,\"layout_ms\":%.6f,\"total_ms\":%.6f}\n",
                scheduled?"scheduled":"every_swap",swaps,builds,layoutMs,totalMs);std::fflush(stdout);
        }
    }
    ImGui_ImplOpenGL3_Shutdown();ImGui::DestroyContext();
    eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    eglDestroySurface(display,surface);eglDestroyContext(display,context);eglTerminate(display);
}

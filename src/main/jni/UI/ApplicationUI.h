#pragma once
#include "StudioComponents.h"
#include "../Trigger/TriggerRuntime.h"
#include "../Migration/FeatureRuntime.h"
#include "../BlueprintTierFilter.h"
#include <string>
#include <fstream>
#include <cstdio>
#include <jni.h>
#include "AccessPanel.h"
#include <sys/system_properties.h>
#include <sys/sysinfo.h>
#include <string>
#include <vector>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <cerrno>
#include <cstdio>
#include <thread>
#include <atomic>
#include <chrono>

extern JavaVM *VM;

namespace StudioUI {
static int Page=6;
static std::string AuthError;
static bool NavigationOpen=false;
static float NavigationProgress=0;
static ImVec2 MainPanelPos(0,0);
static ImVec2 MainPanelSize(0,0);
static bool  RadialExpanded=false;
static bool  ContentVisible=true;
static float RadialAnim=0.f;
static float ContentAnim=0.f;
static inline float Ease(float t){ return t*t*(3.f-2.f*t); }
static inline ImU32 ScaleAlpha(ImU32 c,float a){
    const ImU32 al=(ImU32)(((c>>24)&0xFF)*a);
    return (c&0x00FFFFFFu)|(al<<24);
}
static const char* Pages[]={"Visuals","Movement","Aim","Memory","Settings","Skins","Home","About","Build"};
static const char* PageDetails[]={"Player overlays and visibility", "Movement and travel controls",
    "Assistance and targeting", "Weapon handling and items", "Performance and appearance",
    "Weapon skins and Mythic attachments","Control center and device info",
    "Developer, menu info and changelog","Build date, toolchain and pipeline"};
static const char* Sections[][4]={
    {"OVERLAY","ADDITIONAL VISIBILITY","OVERLAY COLORS",nullptr},
    {"SNOWBOARD","SLIDE","SPEED","JUMP"},
    {"ASSISTANCE","ADDITIONAL CONTROLS",nullptr,nullptr},
    {"WEAPON HANDLING","MOVEMENT AND ITEMS",nullptr,nullptr},
    {"PERFORMANCE","WORKSPACE","RENDERING",nullptr},
    {"WEAPON SKINS",nullptr,nullptr,nullptr},
    {"HOME","LICENSE","DEVICE",nullptr},
    {"ABOUT","CHANGELOG",nullptr,nullptr},
    {"BUILD","SYSTEM",nullptr,nullptr}
};
static void HomeTab();
static void AboutTab();
static void BuildTab();


static void Visuals() {
    Section("OVERLAY");
    Toggle("Enable ESP", &Config.ESPMenu.Esp);
    Toggle("Player lines", &Config.ESPMenu.isPlayerLine);
    Toggle("Player boxes", &Config.ESPMenu.Box);
    Toggle("Health", &Config.ESPMenu.Health);
    Toggle("Names", &Config.ESPMenu.Name);
    Toggle("Distance", &Config.ESPMenu.Distance);
    Toggle("Off-screen alerts", &Config.ESPMenu.Alert);
    Toggle("Vehicles", &Config.ESPMenu.Vehicles);
    static const char* types[]={"Old type","Classic","Modern"};
    Choice("ESP presentation",Config.WIDGETS_EXPERT.EUI,types,3);
    Section("ADDITIONAL VISIBILITY");
    Toggle("Spectate without delay",&Config.ExtraMenu.Spectate);
    Toggle("Wallhack glow",&checkboxStates["wallhack"]);
    Toggle("Multiplayer radar",&Config.ExtraMenu.Radar1);
    Toggle("Royale tags",&checkboxStates["BRTAGS"]);
    Section("OVERLAY COLORS");
    if(ImGui::CollapsingHeader("Player colors")) {
        Color("Player box",Config.sColorsESPPLAYER.BoxPLAYER);
        Color("Player line",Config.sColorsESPPLAYER.LinePLAYER);
        Color("Player name",Config.sColorsESPPLAYER.NamePLAYER);
        Color("Player health",Config.sColorsESPPLAYER.HealthPLAYER);
        Color("Player distance",Config.sColorsESPPLAYER.DistancePLAYER);
        EndGrid();
    }
    if(ImGui::CollapsingHeader("Bot colors")) {
        Color("Bot box",Config.sColorsESPBOT.BoxBOT);
        Color("Bot line",Config.sColorsESPBOT.LineBOT);
        Color("Bot name",Config.sColorsESPBOT.NameBOT);
        Color("Bot health",Config.sColorsESPBOT.HealthBOT);
        Color("Bot distance",Config.sColorsESPBOT.DistanceBOT);
        EndGrid();
    }
}
static void Movement() {
    Section("MOVEMENT");
    Toggle("No Crouch",&Config.ExtraMenu.NoCrouch);
    Toggle("No Sprint Fire Delay",&Config.ExtraMenu.NoSprintFire);
    ImGui::BeginDisabled(!slide_fatigue::available.load());
    Toggle("No Slide Fatigue",&Config.ExtraMenu.NoSlideFatigue);
    ImGui::EndDisabled();
    Section("PICKUP");
    ImGui::BeginDisabled(!pickup::available.load());
    Toggle("Fast Pickup",&Config.ExtraMenu.FastPickup);
    Slider("Pickup Range",&Config.ExtraMenu.PickupRange,1.f,3.f,"%.2fx");
    ImGui::EndDisabled();
    Section("SNOWBOARD");
    if(Toggle("Snowboard boost",&SnowB)) SnowBshow=SnowB;
    if(SnowBshow) Slider("Boost",&SnowBsize,0,100);
    Section("SLIDE");
    if(Toggle("Long slide",&SlideTackle)) SlideShow=SlideTackle;
    if(SlideShow) Slider("Slide range",&SlideRange,0,30);
    Section("SPEED");
if (Toggle("Speed hack", &isSpeedHackEnabled))
    showSpeedHackSlider = isSpeedHackEnabled;
if (showSpeedHackSlider)
    Slider("Speed multiplier", &Config.ExtraMenu.SpeedhackValue, speed_min, speed_max, "%.1fx");
    Section("JUMP");
    if(Toggle("High jump",&isJumpAdjustmentEnabled) && !isJumpAdjustmentEnabled) jumpHeightMultiplier=1;
    if(isJumpAdjustmentEnabled) Slider("Jump multiplier",&jumpHeightMultiplier,.5f,5,"%.1fx");
}
static void AimControls() {
    Section("TRIGGERBOT");
    auto settings=PhantomTrigger::GetSettings();
    Toggle("Triggerbot",&settings.enabled);
    static const char* modes[]{"Both","ADS Only"};
    int mode=settings.mode==PhantomTrigger::Mode::ADSOnly?1:0;
    Choice("Triggerbot Mode",mode,modes,2);
    settings.mode=mode?PhantomTrigger::Mode::ADSOnly:PhantomTrigger::Mode::Both;
    Toggle("Dot Crosshair",&settings.showDot);
    PhantomTrigger::SetSettings(settings);
    Section("ASSISTANCE");
    if(Toggle("Aimlock",&Config.Aim.AimAssist)) Config.Aim.showAimAssistSlider=Config.Aim.AimAssist;
    Slider("Smoothness",&Config.Aim.AimAssistSize,0,100,"%.0f");
    Slider("Field of view",&Config.Aim.size,0,500,"%.0f");
    static const char* targets[]={"Head","Chest"};
    
    static const char* triggers[]={"Always","Fire","Scope"};
    Choice("Target",Config.Aim.Target,targets,2);
    Choice("Activation",Config.Aim.Trigger,triggers,3);
    Section("ADDITIONAL CONTROLS");
    
    Toggle("Aimbot 360",&Config.Aim.Aimbot360);
    Toggle("Bullet track",&Config.Aim.AimSilent);
    Toggle("Fast revival",&Config.ExtraMenu.Revive);
    Toggle("Fast medicine",&Config.ExtraMenu.Medicine);
}
static void MemoryControls() {
    Section("WEAPON HANDLING");
    Toggle("Weapon kinetic",&Config.ExtraMenu.Kinetic);
    Toggle("No recoil",&Config.ExtraMenu.Recoil);
    Toggle("No spread",&Config.ExtraMenu.Spread);
    Toggle("No reload",&Config.ExtraMenu.Reload);
    Toggle("No scope",&Config.ExtraMenu.Scope);
    Toggle("No switch",&Config.ExtraMenu.Switch);
    Toggle("No shake",&Config.ExtraMenu.Shake);
    Toggle("Unlimited bullets",&checkboxStates["AMMO"]);
    Toggle("No overheat",&Config.ExtraMenu.Rpd);
    Toggle("Long range",&Config.ExtraMenu.Range);
    Toggle("Instant shot",&Config.ExtraMenu.AutoSnipe);
    Toggle("Adjustable Hitbox",&Config.ExtraMenu.Hit);
    if(Config.ExtraMenu.Hit) Slider("Hitbox Size",&Config.ExtraMenu.HitboxScale,1.f,5.f,"%.2fx");
    Toggle("HIDE RECORD",&HIDEESP);
    Toggle("Quick firing",&Config.ExtraMenu.Auto);
    Section("MOVEMENT AND ITEMS");
    Toggle("Jet boost + slide",&Config.ExtraMenu.JetS);
    Toggle("Long execute",&isExecute);
    Toggle("No parachute",&Config.ExtraMenu.Parachute);
    Toggle("Sky diving speed",&Config.ExtraMenu.Diving);
    Toggle("Two Gulag tickets",&Config.ExtraMenu.TestGulag);

    Toggle("Jet boost + jump",&Config.ExtraMenu.JetJ);
}
static void SystemControls() {
    Section("BLUEPRINTS");
    Toggle("Equippable Blueprints",&Config.ExtraMenu.Blueprints);
    Section("BLUEPRINT TIERS");
    bool all=BlueprintTierFilter::GetMask()==0;
    if(Toggle("All blueprints",&all)) BlueprintTierFilter::SetMask(all?0:BlueprintTierFilter::All);
    const char* tierNames[]{"Mythic","Legendary","Epic","Common"};
    const std::uint32_t tierBits[]{BlueprintTierFilter::Mythic,BlueprintTierFilter::Legendary,BlueprintTierFilter::Epic,BlueprintTierFilter::Common};
    for(int i=0;i<4;++i) {
        bool selected=BlueprintTierFilter::HasSelection(tierBits[i]);
        if(Toggle(tierNames[i],&selected)) BlueprintTierFilter::Toggle(tierBits[i]);
    }
    Section("PERFORMANCE");
    Toggle("Anti FPS drop",&checkboxStates["anti"]);
    Toggle("Maximum frame rate",&checkboxStates["FRAMERATE"]);
    EndGrid();
    ImGui::TextWrapped("Frame rate depends on the game, display and device performance.");

    Section("WORKSPACE");
    Toggle("Show floating control",&showFloatingIcon);
    Color("Interface accent",menu);

    EndGrid();
    if(Button("About")) Page=7;
    ImGui::SameLine();if(Button("Build")) Page=8;
    Section("RENDERING");

    Toggle("Stretch Screen",&Config.ExtraMenu.StretchScreen);

if (Config.ExtraMenu.StretchScreen)
    ImGui::SliderFloat(
        "Stretch Aspect",
        &Config.ExtraMenu.StretchAspect,
        0.5f,
        3.0f,
        "%.2f"
    );

    const float fps=ImGui::GetIO().Framerate;
    ImGui::Text("%.0f FPS   /   %.2f ms per frame",
                fps,
                fps>0?1000.0f/fps:0);

    ImGui::TextWrapped(
        "Use the sidebar to switch pages. Drag the video tile to move the panel."
    );
}


static void SkinHaxControls() {
    
    EndGrid();
#ifdef STUDIO_STANDALONE_PREVIEW
    Section("WEAPON SKINS");
    ImGui::TextWrapped("SkinHax runtime data is available in the production game build.");
#else
    OblivionSkinHax::DrawPanel(Scale);
#endif
}

static int EnabledCount(int page) {
    switch(page) {
        case 0: return Config.ESPMenu.Esp+Config.ESPMenu.isPlayerLine+Config.ESPMenu.Box+
            Config.ESPMenu.Health+Config.ESPMenu.Name+Config.ESPMenu.Distance+Config.ESPMenu.Alert+
            Config.ESPMenu.Vehicles+Config.ExtraMenu.Spectate+checkboxStates["wallhack"]+
            Config.ExtraMenu.Radar1+checkboxStates["BRTAGS"];
        case 1: return SnowB+SlideTackle+isSpeedHackEnabled+isJumpAdjustmentEnabled;
        case 2: return Config.Aim.AimAssist+Config.Aim.Aimbot360+Config.Aim.AimSilent+Config.ExtraMenu.Revive+Config.ExtraMenu.Medicine;
        case 3: return Config.ExtraMenu.Kinetic+Config.ExtraMenu.Recoil+Config.ExtraMenu.Spread+
            Config.ExtraMenu.Reload+Config.ExtraMenu.Scope+Config.ExtraMenu.Switch+Config.ExtraMenu.Shake+
            checkboxStates["AMMO"]+Config.ExtraMenu.Rpd+Config.ExtraMenu.Range+Config.ExtraMenu.AutoSnipe+
            Config.ExtraMenu.Hit+Config.ExtraMenu.Auto+Config.ExtraMenu.JetS+isExecute+
            Config.ExtraMenu.Parachute+Config.ExtraMenu.Diving+Config.ExtraMenu.TestGulag+
            Config.ExtraMenu.MagnetLoot+Config.ExtraMenu.FastLoot+Config.ExtraMenu.JetJ;
case 4: return checkboxStates["highend"]
    + checkboxStates["anti"]
    + checkboxStates["FRAMERATE"]
    + showFloatingIcon
    + Config.ExtraMenu.StretchScreen;
        case 5:
#ifdef STUDIO_STANDALONE_PREVIEW
            return 0;
#else
            return OblivionSkinHax::gHasSelectedSkin ? 1 : 0;
#endif
        default: return 0;
    }
}
static void PreviewBackdrop() {
#ifdef STUDIO_STANDALONE_PREVIEW
    auto* d=ImGui::GetBackgroundDrawList();
    const ImVec2 size=ImGui::GetIO().DisplaySize;
    d->AddRectFilledMultiColor(ImVec2(0,0),size,IM_COL32(22,28,39,255),IM_COL32(33,40,45,255),
                              IM_COL32(13,19,25,255),IM_COL32(22,21,33,255));
    struct Light { float x,y,r; int red,green,blue; };
    const Light lights[]={{.15f,.35f,.46f,112,60,172},{.78f,.35f,.43f,10,113,123},
                          {.81f,.79f,.41f,174,52,88},{.30f,.86f,.3f,16,125,105}};
    const float side=std::min(size.x,size.y);
    for(const auto& light:lights) {
        for(int ring=26;ring>0;--ring) {
            const float t=ring/26.f;
            d->AddCircleFilled(ImVec2(size.x*light.x,size.y*light.y),side*light.r*t,
                IM_COL32(light.red,light.green,light.blue,5),64);
        }
    }
#endif
}
#ifndef STUDIO_STANDALONE_PREVIEW

static std::string RememberKeyPath() {
    static std::string cachedPath;
    if (!cachedPath.empty()) return cachedPath;
    if (!VM) return std::string();

    JNIEnv *env = nullptr;
    bool attachedHere = false;
    jint status = VM->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
    if (status == JNI_EDETACHED) {
        if (VM->AttachCurrentThread(&env, nullptr) != JNI_OK) return std::string();
        attachedHere = true;
    } else if (status != JNI_OK || !env) {
        return std::string();
    }

    jclass activityThread = env->FindClass("android/app/ActivityThread");
    jmethodID currentApplication = activityThread ? env->GetStaticMethodID(
        activityThread, "currentApplication", "()Landroid/app/Application;") : nullptr;
    jobject app = currentApplication ? env->CallStaticObjectMethod(activityThread, currentApplication) : nullptr;
    jclass contextClass = app ? env->GetObjectClass(app) : nullptr;
    jmethodID getFilesDir = contextClass ? env->GetMethodID(contextClass, "getFilesDir", "()Ljava/io/File;") : nullptr;
    jobject filesDir = getFilesDir ? env->CallObjectMethod(app, getFilesDir) : nullptr;
    jclass fileClass = filesDir ? env->GetObjectClass(filesDir) : nullptr;
    jmethodID getAbsolutePath = fileClass ? env->GetMethodID(fileClass, "getAbsolutePath", "()Ljava/lang/String;") : nullptr;
    jstring path = getAbsolutePath ? (jstring)env->CallObjectMethod(filesDir, getAbsolutePath) : nullptr;
    if (!env->ExceptionCheck() && path) {
        const char *utf = env->GetStringUTFChars(path, nullptr);
        if (utf) {
            cachedPath.assign(utf);
            env->ReleaseStringUTFChars(path, utf);
            cachedPath += "/remember_key.txt";
        }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (path) env->DeleteLocalRef(path);
    if (fileClass) env->DeleteLocalRef(fileClass);
    if (filesDir) env->DeleteLocalRef(filesDir);
    if (contextClass) env->DeleteLocalRef(contextClass);
    if (app) env->DeleteLocalRef(app);
    if (activityThread) env->DeleteLocalRef(activityThread);
    if (attachedHere) VM->DetachCurrentThread();
    return cachedPath;
}
static bool RememberKeyLoadOnce() {
    static bool loaded = false;
    static bool remember = false;
    if (!loaded) {
        loaded = true;
        const std::string path = RememberKeyPath();
        if (!path.empty()) {
            std::ifstream in(path.c_str(), std::ios::in);
            if (in.good()) {
                in.getline(s, sizeof(s));
                remember = (s[0] != '\0');
            }
        }
    }
    return remember;
}
static void RememberKeySave(bool enabled) {
    const std::string path = RememberKeyPath();
    if (path.empty()) return;
    if (enabled && s[0] != '\0') {
        std::ofstream out(path.c_str(), std::ios::out | std::ios::trunc);
        if (out.good()) out << s << '\n';
    } else if (!enabled) {
        std::remove(path.c_str());
    }
}
static std::atomic<bool> LoginFinished{false};
static bool LoginPending=false;
static std::string LoginResult;
static void LoginPanel() {
    static bool remember=RememberKeyLoadOnce();
    const auto actions=DrawAccessPanel(s,sizeof(s),remember,LoginPending,AuthError);
    if(actions.paste) {
        const auto clipboard=getClipboard();std::snprintf(s,sizeof(s),"%s",clipboard.c_str());
        if(remember) RememberKeySave(true);
    }
    if(actions.rememberChanged) RememberKeySave(remember);
    if(actions.submit && !LoginPending) {
        if(remember) RememberKeySave(true);
        LoginPending=true;AuthError.clear();const std::string key(s);
        std::thread([key] {
            try {LoginResult=Login(key.c_str());} catch(...) {LoginResult="SHAI sign-in failed. Try again.";}
            LoginFinished.store(true,std::memory_order_release);
        }).detach();
    }
}

#endif
static void DrawPage() {
    CurrentIcon=(Page>=6)?0:Page; ExclusiveDrag=false;
    switch(Page) {
        case 0: Visuals(); break;
        case 1: Movement(); break;
        case 2: AimControls(); break;
        case 3: MemoryControls(); break;
        case 4: SystemControls(); break;
        case 5: SkinHaxControls(); break;
        case 6: HomeTab(); break;
        case 7: AboutTab(); break;
        case 8: BuildTab(); break;
    }
    EndGrid();
}

static void DrawHomeIcon(ImDrawList* d,ImVec2 c,float sz,ImU32 col,ImU32 bg) {
    const float h=sz*.5f;
    d->AddTriangleFilled(ImVec2(c.x,c.y-h),ImVec2(c.x-h,c.y-h*.05f),ImVec2(c.x+h,c.y-h*.05f),col);
    d->AddRectFilled(ImVec2(c.x-h*.68f,c.y-h*.05f),ImVec2(c.x+h*.68f,c.y+h*.85f),col,sz*.06f);
    d->AddRectFilled(ImVec2(c.x-h*.2f,c.y+h*.3f),ImVec2(c.x+h*.2f,c.y+h*.85f),bg);
}


struct InfoItem { const char* label; std::string value; ImU32 col; };

static std::string SysProp(const char* key) {
    char v[PROP_VALUE_MAX]={0};
    __system_property_get(key,v);
    return v[0]?std::string(v):std::string("N/A");
}


static std::vector<InfoItem> DeviceItems() {
    static bool init=false;
    static std::string model,brand,maker,android,sdk,abi,hw,chip,ram;
    if(!init) {
        init=true;
        model=SysProp("ro.product.model");
        brand=SysProp("ro.product.brand");
        maker=SysProp("ro.product.manufacturer");
        android=SysProp("ro.build.version.release");
        sdk=SysProp("ro.build.version.sdk");
        abi=SysProp("ro.product.cpu.abi");
        hw=SysProp("ro.hardware");
        chip=SysProp("ro.board.platform");
        struct sysinfo si;
        if(sysinfo(&si)==0) {
            char b[32];
            snprintf(b,sizeof(b),"%.1f GB",(double)si.totalram*si.mem_unit/(1024.0*1024.0*1024.0));
            ram=b;
        } else ram="N/A";
    }
    const ImGuiIO& io=ImGui::GetIO();
    char scr[48],fps[24];
    snprintf(scr,sizeof(scr),"%dx%d",(int)io.DisplaySize.x,(int)io.DisplaySize.y);
    snprintf(fps,sizeof(fps),"%.0f FPS",io.Framerate);
    const char* gl=(const char*)glGetString(GL_RENDERER);
    const ImU32 ink=IM_COL32(235,238,255,255);
    return {
        {"MODEL",model,ink},{"BRAND",brand,ink},{"MANUFACTURER",maker,ink},
        {"ANDROID",android,ink},{"API LEVEL",sdk,ink},{"CPU ABI",abi,ink},
        {"HARDWARE",hw,ink},{"CHIPSET",chip,ink},{"RAM",ram,ink},
        {"SCREEN",scr,ink},{"GPU",gl?gl:"N/A",ink},{"FPS",fps,IM_COL32(120,230,170,255)},
    };
}


static void HomeTab() {
    Heading("SHAI","Your control center");
    Section("QUICK ACCESS");
    const char* labels[]={"Visuals","Movement","Aim","Memory","Skins","Settings"};
    const int routes[]={0,1,2,3,5,4};
    if(ImGui::BeginTable("##shai_shortcuts",3,ImGuiTableFlags_SizingStretchSame)) {
        for(int i=0;i<6;++i) {
            ImGui::TableNextColumn();
            if(Button(labels[i],ImVec2(-1,S(34)))) {Page=routes[i];ResetGestures();}
        }
        ImGui::EndTable();
    }
    Section("YOUR SESSION");
#ifdef STUDIO_STANDALONE_PREVIEW
    ImGui::TextUnformatted("UI preview");
#else
    ImGui::Text("%s access",license::Allows(license::Capability::Premium)?"Premium":"Free");
    const auto expiry=static_cast<time_t>(license::LicenseUntil());
    tm date{};char formatted[40]{};
    if(expiry && localtime_r(&expiry,&date)) {
        std::strftime(formatted,sizeof(formatted),"%Y-%m-%d %H:%M",&date);
        ImGui::Text("Expires %s",formatted);
    }
#endif
    ImGui::TextWrapped("Use the sidebar to switch pages. Drag the video tile to move SHAI, or close the panel to reveal its restore button.");
    Section("DEVICE");
    for(const auto& item:DeviceItems()) ImGui::Text("%s: %s",item.label,item.value.c_str());
}

static void AboutTab() {
    Heading("SHAI","Your controls, in one place.");
    Section("INTERFACE");
    ImGui::TextWrapped("A frosted panel with visual, movement, aim, weapon and skin controls. Use the sidebar to switch pages, drag the video tile to move the panel, or close it and tap SHAI to restore it.");
    Section("YOUR PANEL");
    ImGui::TextWrapped("Your SHAI panel manages license keys, expiry and access. The library video and branding links can be updated there without rebuilding the app.");
    Section("VERSION");
    ImGui::TextUnformatted("SHAI 1.1");
    if(Button("Build details")) Page=8;
}

static std::string BuildDateStr() {
    std::string s=__DATE__;
    size_t pos;
    while((pos=s.find("  "))!=std::string::npos) s.erase(pos,1);
    for(char& ch:s) ch=(char)toupper((unsigned char)ch);
    return s;
}
static const char* BuildCompiler() {
    static char b[48]={0};
    if(!b[0]) {
#if defined(__clang__)
        snprintf(b,sizeof(b),"CLANG %d.%d",__clang_major__,__clang_minor__);
#elif defined(__GNUC__)
        snprintf(b,sizeof(b),"GCC %d.%d",__GNUC__,__GNUC_MINOR__);
#else
        snprintf(b,sizeof(b),"UNKNOWN");
#endif
    }
    return b;
}
static const char* BuildCppStd() {
#if __cplusplus>=202002L
    return "C++20";
#elif __cplusplus>=201703L
    return "C++17";
#elif __cplusplus>=201402L
    return "C++14";
#else
    return "C++11";
#endif
}
static const char* BuildAbi() {
#if defined(__aarch64__)
    return "ARM64-V8A";
#elif defined(__arm__)
    return "ARMEABI-V7A";
#elif defined(__x86_64__)
    return "X86_64";
#elif defined(__i386__)
    return "X86";
#else
    return "UNKNOWN";
#endif
}
static const char* BuildConfig() {
#ifdef NDEBUG
    return "RELEASE";
#else
    return "DEBUG";
#endif
}

static void BuildTab() {
    Heading("Build details","SHAI 1.1");
    Section("VERSION");
    ImGui::Text("Built %s at %s",BuildDateStr().c_str(),__TIME__);
    ImGui::Text("Architecture: %s",BuildAbi());
    ImGui::Text("Configuration: %s",BuildConfig());
    Section("TOOLCHAIN");
    ImGui::TextWrapped("Compiler: %s",BuildCompiler());
    ImGui::Text("Language: %s",BuildCppStd());
    Section("INTERFACE");
    ImGui::TextUnformatted("SHAI frosted glass / OpenGL ES 3");
    ImGui::Text("Dear ImGui %s",IMGUI_VERSION);
}

} // namespace StudioUI
#include "CompactPanel.h"
namespace StudioUI {
static void Draw() {
    if(UsableDisplaySize().x<100 || UsableDisplaySize().y<140) return;
    custom::touch::Update();
    Theme theme(menu);
#ifndef STUDIO_STANDALONE_PREVIEW
    if(LoginFinished.exchange(false,std::memory_order_acquire)) {
        LoginPending=false;AuthError=LoginResult=="OK"?std::string():LoginResult;
    }
    const bool authorized=license::Allows(license::Capability::Menu);
    if(isLogin && !authorized) {AuthError=license::LastError();if(AuthError.empty()) AuthError="Session expired. Sign in again.";}
    isLogin=authorized;
    if(!isLogin) { LoginPanel(); return; }
#endif
    CompactPanel();
}
} // namespace StudioUI

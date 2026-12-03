#pragma once
#include "StudioComponents.h"
#include "../Trigger/TriggerRuntime.h"
#include "../Migration/FeatureRuntime.h"
#include "../BlueprintTierFilter.h"
#include <string>
#include <fstream>
#include <cstdio>
#include <jni.h>
#include "𝙅𝘼𝙔𝙃𝘼𝙓.h" 
#include "𝙅𝘼𝙔𝙃𝘼𝙓𝙓𝙏𝙀𝙓𝙏𝙐𝙍𝙀.h" 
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
static void DrawHeaderStats(ImDrawList* d,float rightX,float centerY,float minLeftX,float alpha);

static float WrapText(ImDrawList* d,ImVec2 pos,float size,ImU32 col,const char* text,float maxW,float lineH,float maxY,bool bold);
static float PillAt(ImDrawList* d,ImVec2 pos,const char* t,ImU32 bg,ImU32 fg,ImU32 dot);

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
static void LoginPanel() {
    static bool rememberKey = false;
    static bool rememberKeyInitialized = false;
    if (!rememberKeyInitialized) {
        rememberKey = RememberKeyLoadOnce();
        rememberKeyInitialized = true;
    }
    
    static bool logoTried=false;
    if(!LogoTex && !logoTried) {
        logoTried=true;
        LogoTex=LoadTextureFromMemory(jayhax_data,(int)sizeof(jayhax_data));
    }

    const ImVec2 display=UsableDisplaySize();
    const bool sideBySide=display.x>S(1050);
    const ImVec2 size(std::min(S(sideBySide?850:1040),display.x-S(24)),std::max(S(200),display.y-S(68)));
    const ImVec2 pos((display.x-size.x)*.5f,S(12));
    ImGui::SetNextWindowPos(pos,ImGuiCond_Always);
    ImGui::SetNextWindowSize(size,ImGuiCond_Always);
    const ImGuiWindowFlags wf=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollWithMouse;

    if(ImGui::Begin("##glass_access",nullptr,wf)) {
        ImGui::SetWindowFontScale(Scale*18.f/22.f);
        auto* d=ImGui::GetWindowDrawList();
        const ImU32 accent=IM_COL32(104,88,255,255);
        const ImU32 ink=IM_COL32(235,238,255,255);
        const ImU32 divider=IM_COL32(44,48,100,170);

        
        const bool narrow=size.x<S(650);
        const float headerHeight=S(narrow?90:82);
        const float headerGap=S(10);
        const ImVec2 hdrA=pos, hdrB(pos.x+size.x,pos.y+headerHeight);
        const ImVec2 panA(pos.x,pos.y+headerHeight+headerGap), panB=Add(pos,size);

        
        d->AddRectFilled(panA,panB,IM_COL32(5,9,25,250),S(18));
        d->AddRect(panA,panB,IM_COL32(73,65,165,235),S(18),0,S(1.3f));

        
        d->AddRectFilled(ImVec2(hdrA.x+S(6),hdrA.y+S(7)),ImVec2(hdrB.x-S(6),hdrB.y+S(7)),IM_COL32(0,0,0,110),S(18));
        d->AddRectFilled(hdrA,hdrB,IM_COL32(5,9,25,250),S(18));
        d->AddRect(hdrA,hdrB,IM_COL32(100,88,215,235),S(18),0,S(1.4f));
        Text(d,Add(pos,V(22,14)),12,IM_COL32(155,145,255,255),"PREMIUM SOURCE");
        Text(d,Add(pos,V(22,34)),narrow?24:29,Ink(),"KRYVEX SSSVIP",size.x-S(180),true);
        Text(d,Add(pos,V(24,narrow?64:62)),11,Muted(),"LICENSE ACCESS  /  SECURE LOGIN");

        Glass(d,ImVec2(pos.x+size.x-S(84),pos.y+S(18)),V(70,30),15,true,false);
        Text(d,ImVec2(pos.x+size.x-S(73),pos.y+S(27)),10,Ink(),"LOCKED");
        const float titleW=TitleFont->CalcTextSizeA(S(narrow?24:29),FLT_MAX,0,"KRYVEX REBRAND").x;
        DrawHeaderStats(d,pos.x+size.x-S(84)-S(10),pos.y+S(33),pos.x+S(22)+titleW+S(16),1.f);

        
        const float pad=S(14), gapC=S(12);
        const ImVec2 bA(pos.x+pad,pos.y+headerHeight+headerGap+pad);
        const ImVec2 bB(pos.x+size.x-pad,pos.y+size.y-S(42));
        const float bw=bB.x-bA.x, bh=bB.y-bA.y;
        const bool wide=bw>S(560);

        ImVec2 welA,welB,formA,formB;
        if(wide) {
            const float welW=(bw-gapC)*0.56f;
            welA=bA; welB=ImVec2(bA.x+welW,bB.y);
            formA=ImVec2(welB.x+gapC,bA.y); formB=bB;
        } else {
            const float welH=std::max(S(130),bh*0.42f);
            welA=bA; welB=ImVec2(bB.x,bA.y+welH);
            formA=ImVec2(bA.x,welB.y+gapC); formB=bB;
        }

        auto card=[&](ImVec2 a,ImVec2 b,const char* title){
            d->AddRectFilled(a,b,IM_COL32(14,17,38,235),S(14));
            d->AddRect(a,b,IM_COL32(52,56,112,200),S(14),0,S(1.2f));
            d->AddRectFilled(ImVec2(a.x+S(12),a.y+S(11)),ImVec2(a.x+S(15),a.y+S(25)),accent,S(2));
            Text(d,ImVec2(a.x+S(22),a.y+S(11)),10,Muted(),title,0,true);
        };

        
        {
            card(welA,welB,"WELCOME");
            d->PushClipRect(welA,welB,true);
            const float ww=welB.x-welA.x, wh=welB.y-welA.y;
            const float lr=std::max(S(26),std::min(S(wide?60.f:40.f),wh*0.22f));
            const ImVec2 lc(welA.x+S(18)+lr,welA.y+S(40)+lr);

            d->AddCircleFilled(lc,lr+S(9),IM_COL32(104,88,255,40),56);
            d->AddCircleFilled(lc,lr+S(3),IM_COL32(0,0,0,255),56);
            if(LogoTex) d->AddImageRounded(LogoTex,ImVec2(lc.x-lr,lc.y-lr),ImVec2(lc.x+lr,lc.y+lr),
                                           ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE,lr);
            d->AddCircle(lc,lr+S(1.5f),IM_COL32(150,130,255,255),56,S(2.f));

            
            const float tx=lc.x+lr+S(18);
            const float bigSz=wide?26.f:20.f;
            const float lineY=lc.y-S(bigSz)*.5f+S(6);
            Text(d,ImVec2(tx,lineY-S(16)),8.5f,Muted(),"COMPATIBLE BUILD",0,true);
            Text(d,ImVec2(tx,lineY),bigSz,ink,"GARENA",0,true);
            const float gw=TitleFont->CalcTextSizeA(S(bigSz),FLT_MAX,0,"GARENA").x;
            PillAt(d,ImVec2(tx+gw+S(10),lineY+S(bigSz)*.5f-S(10)),"1.6.59",
                   IM_COL32(40,160,110,60),IM_COL32(120,230,170,255),IM_COL32(90,220,150,255));

            
            const float dy=lc.y+lr+S(14);
            d->AddLine(ImVec2(welA.x+S(16),dy),ImVec2(welB.x-S(16),dy),divider,S(1.f));
            const float hx=welA.x+S(18), hy=dy+S(10);
            Text(d,ImVec2(hx,hy),wide?19.f:16.f,ink,"Welcome to KRYVEXHAX",0,true);
            Text(d,ImVec2(hx,hy+S(wide?26:22)),10,IM_COL32(170,155,255,255),"Your premium control center is ready.",0,true);

            const int fn=wh>S(300)?3:(wh>S(250)?2:0);
            const float rowH=S(22);
            const float featTop=welB.y-S(12)-fn*rowH;
            WrapText(d,ImVec2(hx,hy+S(wide?44:38)),10,IM_COL32(190,196,225,255),
                "Sign in with your license key to unlock the radial navigation, live FPS, battery and ping stats, and every tool inside. Your session is verified securely before the menu opens.",
                ww-S(36),S(13.5f),featTop-S(6),false);

            const char* feats[3]={"Radial navigation, drag it anywhere","Live FPS, battery and ping stats","Secure license verification"};
            for(int i=0;i<fn;++i) {
                const float cy=featTop+i*rowH+rowH*.5f;
                const ImVec2 c(hx+S(8),cy);
                d->AddCircleFilled(c,S(8),IM_COL32(24,60,52,255),20);
                d->AddCircle(c,S(8),IM_COL32(70,190,140,255),20,S(1.4f));
                d->AddLine(ImVec2(c.x-S(3.5f),c.y),ImVec2(c.x-S(0.8f),c.y+S(3)),IM_COL32(120,230,170,255),S(1.6f));
                d->AddLine(ImVec2(c.x-S(0.8f),c.y+S(3)),ImVec2(c.x+S(3.8f),c.y-S(3)),IM_COL32(120,230,170,255),S(1.6f));
                Text(d,ImVec2(hx+S(24),cy-S(6)),10,ink,feats[i],0,false);
            }
            d->PopClipRect();
        }

        
        {
            card(formA,formB,"LICENSE ACCESS");
            const float fx=formA.x+S(16);
            const float fw=formB.x-formA.x-S(32);
            float y=formA.y+S(40);

            Text(d,ImVec2(fx,y),9,Muted(),"LICENSE KEY",0,true);
            y+=S(16);

            ImGui::SetCursorScreenPos(ImVec2(fx,y));
            ImGui::SetNextItemWidth(fw);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,S(12));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(S(12),S(10)));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,S(1.2f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg,IM_COL32(8,11,28,255));
            ImGui::PushStyleColor(ImGuiCol_Border,IM_COL32(60,64,124,220));
            if (ImGui::InputTextWithHint("##license","Paste or enter your key",s,sizeof(s)) && rememberKey)
                RememberKeySave(true);
            ImGui::PopStyleColor(2); ImGui::PopStyleVar(3);
            y+=ImGui::GetItemRectSize().y+S(10);

            ImGui::SetCursorScreenPos(ImVec2(fx,y));
            if (ImGui::Checkbox("Remember key", &rememberKey)) {
                RememberKeySave(rememberKey);
            }
            if (rememberKey) RememberKeySave(true);
            y+=ImGui::GetItemRectSize().y+S(14);

            const float half=(fw-S(12))*.5f;
            ImGui::SetCursorScreenPos(ImVec2(fx,y));
            if(Button("Paste key",ImVec2(half,S(44)))) {
                const std::string key=getClipboard();
                std::snprintf(s,sizeof(s),"%s",key.c_str());
                if (rememberKey) RememberKeySave(true);
            }
            ImGui::SameLine(0,S(12));
            if(Button("Continue",ImVec2(half,S(44)),true)) {
                AuthError=Login(s);
                if(AuthError=="OK") isLogin=bValid && g_Auth==g_Token;
                if(AuthError=="OK" && !isLogin) AuthError="Session verification failed.";
            }
            y+=S(44)+S(14);

            y=WrapText(d,ImVec2(fx,y),10,Muted(),"Paste your KRYVEX Key and Continue to Access.",
                       fw,S(12.5f),formB.y-S(6),false)+S(6);

            if(!AuthError.empty() && AuthError!="OK") {
                const float eh=S(40);
                const ImVec2 ea(fx,y), eb(fx+fw,y+eh);
                d->AddRectFilled(ea,eb,IM_COL32(60,20,28,210),S(10));
                d->AddRect(ea,eb,IM_COL32(200,70,80,210),S(10),0,S(1.2f));
                d->PushClipRect(ea,eb,true);
                WrapText(d,ImVec2(fx+S(12),y+S(7)),10,IM_COL32(255,158,153,255),AuthError.c_str(),
                         fw-S(24),S(12),eb.y-S(4),false);
                d->PopClipRect();
            }
        }

        
        const bool failed=!AuthError.empty() && AuthError!="OK";
        const float fy=size.y-S(31);
        d->AddRectFilled(ImVec2(pos.x+S(14),pos.y+fy),ImVec2(pos.x+size.x-S(14),pos.y+fy+S(20)),IM_COL32(8,13,31,245),S(7));
        d->AddRect(ImVec2(pos.x+S(14),pos.y+fy),ImVec2(pos.x+size.x-S(14),pos.y+fy+S(20)),IM_COL32(50,57,112,190),S(7),0,S(1));
        Text(d,ImVec2(pos.x+S(26),pos.y+fy+S(5)),9,IM_COL32(154,143,255,255),"SYSTEM STATUS");
        Text(d,ImVec2(pos.x+S(120),pos.y+fy+S(5)),9,failed?IM_COL32(255,158,153,255):Muted(),failed?"AUTH FAILED":"AWAITING KEY");
        Text(d,ImVec2(pos.x+size.x-S(156),pos.y+fy+S(5)),9,IM_COL32(154,143,255,255),"KRYVEX UI");
        Text(d,ImVec2(pos.x+size.x-S(72),pos.y+fy+S(5)),9,Muted(),"LOCKED");
    }
    ImGui::End();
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
    if(Page<6) EndGrid();
}

static void ControlCenter() {
    const ImVec2 display=UsableDisplaySize();
    const float radialColumn=S(430)+S(22);
    const bool sideBySide=display.x>S(1050);
    const float available=display.x-S(24)-(sideBySide?radialColumn:0.f);
    const ImVec2 size(std::min(S(sideBySide?850:1040),available),display.y-S(68));
    const ImVec2 basePos(sideBySide ? (display.x-(size.x+radialColumn))*.5f+radialColumn : (display.x-size.x)*.5f,S(12));
    MainPanelPos=basePos; MainPanelSize=size;   
    ContentAnim+=((ContentVisible?1.f:0.f)-ContentAnim)*std::min(1.f,ImGui::GetIO().DeltaTime*14.f);
    if(!ContentVisible && ContentAnim<0.02f) { ContentAnim=0.f; return; }
    const ImVec2 pos(basePos.x-(1.f-Ease(ContentAnim))*S(90),basePos.y);

    ImGui::SetNextWindowPos(pos,ImGuiCond_Always);
    ImGui::SetNextWindowSize(size,ImGuiCond_Always);
    ImGuiWindowFlags flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
                           ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBackground;
    if(ImGui::Begin("##white_crowns",nullptr,flags)) {
        ImGui::SetWindowFontScale(Scale*18.f/22.f);
        auto* d=ImGui::GetWindowDrawList();

        
        const bool narrow=size.x<S(650);
        const float headerHeight=S(narrow?90:82);
        const float headerGap=S(10);                     
        const ImVec2 hdrA=pos, hdrB(pos.x+size.x,pos.y+headerHeight);
        const ImVec2 panA(pos.x,pos.y+headerHeight+headerGap), panB=Add(pos,size);

        
        d->AddRectFilled(panA,panB,IM_COL32(5,9,25,250),S(18));
        d->AddRect(panA,panB,IM_COL32(73,65,165,235),S(18),0,S(1.3f));

        
        d->AddRectFilled(ImVec2(hdrA.x+S(6),hdrA.y+S(7)),ImVec2(hdrB.x-S(6),hdrB.y+S(7)),
                         IM_COL32(0,0,0,110),S(18));                        
        d->AddRectFilled(hdrA,hdrB,IM_COL32(5,9,25,250),S(18));
        d->AddRect(hdrA,hdrB,IM_COL32(100,88,215,235),S(18),0,S(1.4f));

        Text(d,Add(pos,V(22,14)),12,IM_COL32(155,145,255,255),"PREMIUM SOURCE");
        Text(d,Add(pos,V(22,34)),narrow?24:29,Ink(),"KRYVEX SSSVIP",size.x-S(180),true);
        Text(d,Add(pos,V(24,narrow?64:62)),11,Muted(),"CONTROL CENTER  /  SECURE SESSION");

        
        ImGui::SetCursorPos(ImVec2(size.x-S(84),S(18)));
        Tap("##vip",V(70,30));
        Glass(d,ImVec2(pos.x+size.x-S(84),pos.y+S(18)),V(70,30),15,true,ImGui::IsItemHovered());
        Text(d,ImVec2(pos.x+size.x-S(73),pos.y+S(27)),10,Ink(),"SSSVIP");
                
        const float titleW=TitleFont->CalcTextSizeA(S(narrow?24:29),FLT_MAX,0,"KRYVEX SSSVIP").x;
        DrawHeaderStats(d,pos.x+size.x-S(84)-S(10),pos.y+S(33),pos.x+S(22)+titleW+S(16),1.f);

        
        const float bodyY=headerHeight+headerGap;
        const float bodyH=std::max(S(80),size.y-bodyY-S(42));
        const float contentX=S(12);
        const float contentWidth=size.x-contentX-S(12);
        ImGui::SetCursorPos(ImVec2(contentX,bodyY/Scale));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,V(10,8));
        ImGui::PushID(Page);
        if(ImGui::BeginChild("##settings",ImVec2(contentWidth,std::max(S(30),bodyH)),false,
                             ImGuiWindowFlags_AlwaysUseWindowPadding|ImGuiWindowFlags_NoBackground)) {
            DrawPage();
            if(!NavigationOpen && NavigationProgress<.01f) ContentScroll();
        }
        ImGui::EndChild(); ImGui::PopID(); ImGui::PopStyleVar();

        
        const float fy=size.y-S(31);
        d->AddRectFilled(ImVec2(pos.x+S(14),pos.y+fy),ImVec2(pos.x+size.x-S(14),pos.y+fy+S(20)),IM_COL32(8,13,31,245),S(7));
        d->AddRect(ImVec2(pos.x+S(14),pos.y+fy),ImVec2(pos.x+size.x-S(14),pos.y+fy+S(20)),IM_COL32(50,57,112,190),S(7),0,S(1));
        Text(d,ImVec2(pos.x+S(26),pos.y+fy+S(5)),9,IM_COL32(154,143,255,255),"SYSTEM STATUS");
        Text(d,ImVec2(pos.x+S(120),pos.y+fy+S(5)),9,Muted(),"READY");
        Text(d,ImVec2(pos.x+size.x-S(156),pos.y+fy+S(5)),9,IM_COL32(154,143,255,255),"KRYVEX UI");
        Text(d,ImVec2(pos.x+size.x-S(72),pos.y+fy+S(5)),9,Muted(),"ACTIVE");
    }
    ImGui::End();
}


static inline int NavIconIdx(int pageId){ return pageId==4?4:(pageId==5?3:pageId); }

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
    const char* kTitle  ="KRYVEX DASHBOARD";
    const char* kStatus ="READY";
    const char* kLicense="SSSVIP";

    ImDrawList* d=ImGui::GetWindowDrawList();
    const ImVec2 o=ImGui::GetCursorScreenPos();
    const float w=ImGui::GetContentRegionAvail().x;
    const float availH=ImGui::GetContentRegionAvail().y;
    float y=0.f;

    const ImU32 cardBg=IM_COL32(14,17,38,235), cardBorder=IM_COL32(52,56,112,200);
    const ImU32 accent=IM_COL32(104,88,255,255);
    const ImU32 divider=IM_COL32(44,48,100,170);
    const float pad=S(14), gap=S(10), rad=S(14);

    auto pill=[&](ImVec2 pos,const char* t,ImU32 bg,ImU32 fg,ImU32 dot){
        const ImVec2 ts=TitleFont->CalcTextSizeA(S(9),FLT_MAX,0,t);
        const float ph=S(20), pw=ts.x+S(30);
        d->AddRectFilled(pos,ImVec2(pos.x+pw,pos.y+ph),bg,ph*.5f);
        d->AddCircleFilled(ImVec2(pos.x+S(11),pos.y+ph*.5f),S(3),dot,16);
        Text(d,ImVec2(pos.x+S(20),pos.y+ph*.5f-ts.y*.5f),9,fg,t,0,true);
        return pw;
    };

    
    {
        const float heroH=S(120);
        const ImVec2 h0(o.x,o.y+y), h1(o.x+w,o.y+y+heroH);
        d->AddRectFilled(h0,h1,IM_COL32(22,20,60,245),rad);
        d->PushClipRect(h0,h1,true);
        d->AddCircleFilled(ImVec2(h1.x-S(10),h0.y+S(10)),S(90),IM_COL32(104,88,255,36),64);
        d->AddCircle(ImVec2(h1.x-S(10),h0.y+S(10)),S(58),IM_COL32(140,120,255,60),64,S(1.2f));
        d->PopClipRect();
        d->AddRect(h0,h1,IM_COL32(104,88,255,150),rad,0,S(1.2f));

        const float lr=S(34);
        const ImVec2 lc(h0.x+pad+lr,h0.y+heroH*.5f);
        d->AddCircleFilled(lc,lr+S(3),IM_COL32(0,0,0,255),48);
        if(LogoTex) d->AddImageRounded(LogoTex,ImVec2(lc.x-lr,lc.y-lr),ImVec2(lc.x+lr,lc.y+lr),
                                       ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE,lr);
        d->AddCircle(lc,lr+S(1.5f),IM_COL32(150,130,255,255),48,S(1.8f));

        const float tx=lc.x+lr+S(16);
        Text(d,ImVec2(tx,h0.y+S(24)),10,Muted(),"WELCOME BACK",0,true);
        Text(d,ImVec2(tx,h0.y+S(40)),20,Ink(),kTitle,0,true);
        const float pw=pill(ImVec2(tx,h0.y+S(76)),kStatus,IM_COL32(40,160,110,60),IM_COL32(120,230,170,255),IM_COL32(90,220,150,255));
        pill(ImVec2(tx+pw+S(8),h0.y+S(76)),kLicense,IM_COL32(104,88,255,70),IM_COL32(200,192,255,255),IM_COL32(170,155,255,255));
        y+=heroH+gap;
    }

    
    Text(d,ImVec2(o.x+S(4),o.y+y),10,Muted(),"QUICK ACCESS",0,true);
    y+=S(18);
    {
        struct Tile{ const char* name; int page; };
        const Tile tiles[]={{"VISUALS",0},{"AIM",2},{"MEMORY",3},{"SKINS",5},{"MOVE",1},{"SETTINGS",4}};
        const int cols=(w>S(560))?6:3;
        const int qaRows=6/cols;
        const float bh=S(qaRows==1?46.f:40.f);
        const float bw=(w-gap*(cols-1))/cols;
        for(int k=0;k<6;++k) {
            const int cI=k%cols, rI=k/cols;
            const ImVec2 a(o.x+cI*(bw+gap),o.y+y+rI*(bh+gap)), b(a.x+bw,a.y+bh);
            const bool hov=ImGui::IsMouseHoveringRect(a,b);
            const bool on=(Page==tiles[k].page);
            d->AddRectFilled(a,b,on?IM_COL32(40,34,110,245):(hov?IM_COL32(26,30,70,245):cardBg),bh*.5f);
            d->AddRect(a,b,on?accent:cardBorder,bh*.5f,0,S(on?1.5f:1.f));

            const ImVec2 ic(a.x+bh*.5f,a.y+bh*.5f);
            d->AddCircleFilled(ic,bh*.34f,IM_COL32(104,88,255,on?110:55),32);
            Icon(d,ImVec2(ic.x-S(9),ic.y-S(9)),S(18),NavIconIdx(tiles[k].page),IM_COL32(210,202,255,255));
            Text(d,ImVec2(ic.x+bh*.34f+S(8),ic.y-S(6)),11,Ink(),tiles[k].name,0,true);

            ImGui::PushID(k+700);
            ImGui::SetCursorScreenPos(a);
            if(Tap("##home_tile",ImVec2(bw,bh))) { Page=tiles[k].page; PendingSection=nullptr; ResetGestures(); }
            ImGui::PopID();
        }
        y+=qaRows*bh+(qaRows-1)*gap+gap;
    }

    
    {
        const char* steps[]={
            "Tap a slice to open a tab",
            "Hold the logo to move the wheel",
            "Toggle features inside each tab",
            "Tap minus to hide the menu"};
        const int sc=(w>S(560))?4:2;
        const float rowH=S(22);
        const float cardH=S(32)+((4+sc-1)/sc)*rowH+S(6);
        const ImVec2 a(o.x,o.y+y), b(a.x+w,a.y+cardH);
        d->AddRectFilled(a,b,cardBg,rad);
        d->AddRect(a,b,cardBorder,rad,0,S(1.2f));
        d->PushClipRect(a,b,true);
        d->AddRectFilled(ImVec2(a.x+S(12),a.y+S(11)),ImVec2(a.x+S(15),a.y+S(25)),accent,S(2));
        Text(d,ImVec2(a.x+S(22),a.y+S(11)),10,Muted(),"HOW TO USE",0,true);

        const float colW=(w-S(24))/sc;
        for(int i=0;i<4;++i) {
            const int cI=i%sc, rI=i/sc;
            const float sx=a.x+S(14)+cI*colW;
            const float cy=a.y+S(32)+rI*rowH+rowH*.5f;
            d->AddCircleFilled(ImVec2(sx+S(8),cy),S(8),IM_COL32(104,88,255,70),24);
            d->AddCircle(ImVec2(sx+S(8),cy),S(8),IM_COL32(140,120,255,150),24,S(1.f));
            char nb[4]; snprintf(nb,sizeof(nb),"%d",i+1);
            const ImVec2 ns=TitleFont->CalcTextSizeA(S(9),FLT_MAX,0,nb);
            Text(d,ImVec2(sx+S(8)-ns.x*.5f,cy-ns.y*.5f),9,IM_COL32(210,202,255,255),nb,0,true);
            Text(d,ImVec2(sx+S(22),cy-S(5)),9,Ink(),steps[i],0,true);
        }
        d->PopClipRect();
        y+=cardH+gap;
    }

    
    {
        const std::vector<InfoItem> items=DeviceItems();
        const int cols=(w>S(700))?4:3;
        const int rows=((int)items.size()+cols-1)/cols;

        const float panelH=std::max(S(120),availH-y-S(4));
        const ImVec2 a(o.x,o.y+y), b(a.x+w,a.y+panelH);
        d->AddRectFilled(a,b,cardBg,rad);
        d->AddRect(a,b,cardBorder,rad,0,S(1.2f));
        d->PushClipRect(a,b,true);

        
        d->AddRectFilled(ImVec2(a.x+S(12),a.y+S(11)),ImVec2(a.x+S(15),a.y+S(25)),accent,S(2));
        Text(d,ImVec2(a.x+S(22),a.y+S(11)),10,Muted(),"DEVICE INFORMATION",0,true);

        
        const float gx=a.x+S(12), gy=a.y+S(34);
        const float gw=w-S(24), gh=panelH-S(34)-S(8);
        const float cw=gw/cols, rh=gh/rows;

        for(int r=1;r<rows;++r)
            d->AddLine(ImVec2(gx,gy+r*rh),ImVec2(gx+gw,gy+r*rh),divider,S(1.f));
        for(int c=1;c<cols;++c)
            d->AddLine(ImVec2(gx+c*cw,gy+S(4)),ImVec2(gx+c*cw,gy+gh-S(4)),divider,S(1.f));

        for(size_t k=0;k<items.size();++k) {
            const int cI=(int)k%cols, rI=(int)k/cols;
            const float tx=gx+cI*cw+S(10), ty=gy+rI*rh;
            d->PushClipRect(ImVec2(gx+cI*cw,ty),ImVec2(gx+(cI+1)*cw-S(4),ty+rh),true);
            Text(d,ImVec2(tx,ty+rh*.5f-S(11)),8,Muted(),items[k].label,0,true);
            Text(d,ImVec2(tx,ty+rh*.5f+S(1)),11,items[k].col,items[k].value.c_str(),0,true);
            d->PopClipRect();
        }
        d->PopClipRect();
        y+=panelH;
    }

    ImGui::SetCursorScreenPos(o);
    ImGui::Dummy(ImVec2(w,std::min(y,availH-S(2))));
}


static std::atomic<int> g_PingMs(-1);

static void PingThread() {
    for(;;) {
        int ms=-1;
        int fd=socket(AF_INET,SOCK_STREAM,0);
        if(fd>=0) {
            fcntl(fd,F_SETFL,fcntl(fd,F_GETFL,0)|O_NONBLOCK);
            sockaddr_in a{}; a.sin_family=AF_INET; a.sin_port=htons(53);
            inet_pton(AF_INET,"1.1.1.1",&a.sin_addr);
            auto t0=std::chrono::steady_clock::now();
            int r=connect(fd,(sockaddr*)&a,sizeof(a));
            bool ok=(r==0);
            if(!ok && errno==EINPROGRESS) {
                pollfd pf; pf.fd=fd; pf.events=POLLOUT; pf.revents=0;
                if(poll(&pf,1,1500)>0) {
                    int err=0; socklen_t l=sizeof(err);
                    getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&l);
                    ok=(err==0);
                }
            }
            if(ok) ms=(int)std::chrono::duration_cast<std::chrono::milliseconds>(
                          std::chrono::steady_clock::now()-t0).count();
            close(fd);
        }
        g_PingMs=ms;
        std::this_thread::sleep_for(std::chrono::seconds(3));
    }
}

static bool ReadIntFile(const char* path,int& out) {
    FILE* f=fopen(path,"r"); if(!f) return false;
    int v=0; const int n=fscanf(f,"%d",&v); fclose(f);
    if(n!=1) return false;
    out=v; return true;
}

struct StatData {
    char fps[24], bat[32], ping[24];
    ImU32 cFps, cBat, cPing;
    int batPct;
};

static StatData GetStats() {
    static bool started=false;
    if(!started) { started=true; std::thread(PingThread).detach(); }

    
    static double lastBat=-10; static int batPct=-1, batTemp=-1;
    if(ImGui::GetTime()-lastBat>2.0) {
        lastBat=ImGui::GetTime();
        int v=0;
        batPct =ReadIntFile("/sys/class/power_supply/battery/capacity",v)?v:-1;
        batTemp=ReadIntFile("/sys/class/power_supply/battery/temp",v)?v/10:-1;
    }
    const float fps=ImGui::GetIO().Framerate;
    const int ping=g_PingMs.load();

    StatData s{};
    snprintf(s.fps,sizeof(s.fps),"FPS %.0f",fps);
    if(batPct>=0) snprintf(s.bat,sizeof(s.bat),batTemp>=0?"%d%% %dC":"%d%%",batPct,batTemp);
    else          snprintf(s.bat,sizeof(s.bat),"N/A");
    if(ping>=0) snprintf(s.ping,sizeof(s.ping),"%dms",ping); else snprintf(s.ping,sizeof(s.ping),"--");

    const ImU32 green=IM_COL32(90,220,130,255), yellow=IM_COL32(255,200,70,255), red=IM_COL32(235,70,70,255);
    s.cFps =fps>=50?green:(fps>=30?yellow:red);
    s.cBat =(batPct>=0&&batPct<20)?red:yellow;
    s.cPing=ping<0?red:(ping<80?green:(ping<150?yellow:red));
    s.batPct=batPct;
    return s;
}


static void DrawStatPill(ImDrawList* d,ImVec2 a,float pw,float ph,int kind,const char* txt,
                         ImU32 col,int batPct,float alpha) {
    const ImVec2 b(a.x+pw,a.y+ph);
    d->AddRectFilled(a,b,ScaleAlpha(IM_COL32(8,10,24,220),alpha),ph*.5f);
    d->AddRect(a,b,ScaleAlpha(IM_COL32(60,64,124,200),alpha),ph*.5f,0,S(1.f));
    const ImVec2 c(a.x+S(17),a.y+ph*.5f);

    if(kind==0) {                       
        for(int k=0;k<4;++k) {
            const float bh=S(3.f+k*2.6f), bx=c.x-S(8)+k*S(4.5f);
            d->AddRectFilled(ImVec2(bx,c.y+S(6)-bh),ImVec2(bx+S(3),c.y+S(6)),ScaleAlpha(col,alpha),S(1));
        }
    } else if(kind==1) {                
        const ImVec2 b0(c.x-S(9),c.y-S(5)), b1(c.x+S(7),c.y+S(5));
        const ImU32 bc=ScaleAlpha(col,alpha);
        d->AddRect(b0,b1,bc,S(2.5f),0,S(1.4f));
        d->AddRectFilled(ImVec2(b1.x+S(1),c.y-S(2)),ImVec2(b1.x+S(3),c.y+S(2)),bc,S(1));
        const float pct=batPct>=0?batPct/100.f:0.5f;
        d->AddRectFilled(ImVec2(b0.x+S(2),b0.y+S(2)),
                         ImVec2(b0.x+S(2)+(b1.x-b0.x-S(4))*pct,b1.y-S(2)),bc,S(1));
    } else {                            
        const ImU32 wc=ScaleAlpha(col,alpha);
        const ImVec2 wc0(c.x,c.y+S(5));
        for(int k=1;k<=3;++k) {
            d->PathArcTo(wc0,S(3.f*k),-2.36f,-0.79f,14);
            d->PathStroke(wc,0,S(1.6f));
        }
        d->AddCircleFilled(wc0,S(1.5f),wc,10);
    }
    Text(d,ImVec2(a.x+S(34),a.y+ph*.5f-S(5.5f)),11,ScaleAlpha(IM_COL32(235,238,255,255),alpha),txt,0,true);
}


static void DrawLogoStats(ImDrawList* d,ImVec2 hub,float rLogo,float alpha) {
    if(alpha<=0.01f) return;
    const StatData s=GetStats();
    const float ph=S(26), gap=S(8), pw=S(104);
    const float total=ph*3+gap*2;
    const float x0=hub.x+rLogo+S(14), y0=hub.y-total*.5f;
    const char* txt[3]={s.fps,s.bat,s.ping};
    const ImU32 col[3]={s.cFps,s.cBat,s.cPing};
    for(int i=0;i<3;++i)
        DrawStatPill(d,ImVec2(x0,y0+i*(ph+gap)),pw,ph,i,txt[i],col[i],s.batPct,alpha);
}


static void DrawHeaderStats(ImDrawList* d,float rightX,float centerY,float minLeftX,float alpha) {
    if(alpha<=0.01f) return;
    const StatData s=GetStats();
    const float ph=S(26), gap=S(6);
    float pw=S(100);
    float total=pw*3+gap*2;
    if(rightX-total<minLeftX) {                 
        pw=(rightX-minLeftX-gap*2)/3.f;
        if(pw<S(62)) return;                    
        total=pw*3+gap*2;
    }
    const float x0=rightX-total, y0=centerY-ph*.5f;
    const char* txt[3]={s.fps,s.bat,s.ping};
    const ImU32 col[3]={s.cFps,s.cBat,s.cPing};
    for(int i=0;i<3;++i)
        DrawStatPill(d,ImVec2(x0+i*(pw+gap),y0),pw,ph,i,txt[i],col[i],s.batPct,alpha);
}

static float WrapText(ImDrawList* d,ImVec2 pos,float size,ImU32 col,const char* text,
                      float maxW,float lineH,float maxY,bool bold) {
    ImFont* f=bold?TitleFont:BodyFont;
    std::string line,word;
    float y=pos.y;
    auto flush=[&](){
        if(line.empty()) return;
        if(y+lineH<=maxY) Text(d,ImVec2(pos.x,y),size,col,line.c_str(),0,bold);
        y+=lineH; line.clear();
    };
    for(const char* s=text;;++s) {
        const char c=*s;
        if(c==' '||c=='\n'||c=='\0') {
            if(!word.empty()) {
                const std::string trial=line.empty()?word:(line+" "+word);
                if(line.empty()||f->CalcTextSizeA(S(size),FLT_MAX,0,trial.c_str()).x<=maxW) line=trial;
                else { flush(); line=word; }
                word.clear();
            }
            if(c=='\n') flush();
            if(c=='\0') break;
        } else word+=c;
    }
    flush();
    return y;
}

static void TextRight(ImDrawList* d,float rightX,float y,float size,ImU32 col,const char* t,bool bold) {
    ImFont* f=bold?TitleFont:BodyFont;
    const float tw=f->CalcTextSizeA(S(size),FLT_MAX,0,t).x;
    Text(d,ImVec2(rightX-tw,y),size,col,t,0,bold);
}

static void TextCenter(ImDrawList* d,float cx,float y,float size,ImU32 col,const char* t,bool bold) {
    ImFont* f=bold?TitleFont:BodyFont;
    const float tw=f->CalcTextSizeA(S(size),FLT_MAX,0,t).x;
    Text(d,ImVec2(cx-tw*.5f,y),size,col,t,0,bold);
}

static float PillAt(ImDrawList* d,ImVec2 pos,const char* t,ImU32 bg,ImU32 fg,ImU32 dot) {
    const ImVec2 ts=TitleFont->CalcTextSizeA(S(9),FLT_MAX,0,t);
    const float ph=S(20), pw=ts.x+S(30);
    d->AddRectFilled(pos,ImVec2(pos.x+pw,pos.y+ph),bg,ph*.5f);
    d->AddCircleFilled(ImVec2(pos.x+S(11),pos.y+ph*.5f),S(3),dot,16);
    Text(d,ImVec2(pos.x+S(20),pos.y+ph*.5f-ts.y*.5f),9,fg,t,0,true);
    return pw;
}

static void CardFrame(ImDrawList* d,ImVec2 a,ImVec2 b,const char* title) {
    d->AddRectFilled(a,b,IM_COL32(14,17,38,235),S(14));
    d->AddRect(a,b,IM_COL32(52,56,112,200),S(14),0,S(1.2f));
    if(title) {
        d->AddRectFilled(ImVec2(a.x+S(12),a.y+S(11)),ImVec2(a.x+S(15),a.y+S(25)),IM_COL32(104,88,255,255),S(2));
        Text(d,ImVec2(a.x+S(22),a.y+S(11)),10,Muted(),title,0,true);
    }
}

static void DrawInfoIcon(ImDrawList* d,ImVec2 c,float sz,ImU32 col) {
    const float h=sz*.5f;
    d->AddCircle(c,h,col,28,S(1.7f));
    d->AddCircleFilled(ImVec2(c.x,c.y-h*.42f),sz*.075f,col,12);
    d->AddRectFilled(ImVec2(c.x-sz*.055f,c.y-h*.12f),ImVec2(c.x+sz*.055f,c.y+h*.52f),col,sz*.03f);
}

static void DrawBuildIcon(ImDrawList* d,ImVec2 c,float sz,ImU32 col) {
    const float h=sz*.5f, t=S(1.8f);
    d->AddLine(ImVec2(c.x-h*.30f,c.y-h*.55f),ImVec2(c.x-h*.90f,c.y),col,t);
    d->AddLine(ImVec2(c.x-h*.90f,c.y),ImVec2(c.x-h*.30f,c.y+h*.55f),col,t);
    d->AddLine(ImVec2(c.x+h*.30f,c.y-h*.55f),ImVec2(c.x+h*.90f,c.y),col,t);
    d->AddLine(ImVec2(c.x+h*.90f,c.y),ImVec2(c.x+h*.30f,c.y+h*.55f),col,t);
    d->AddLine(ImVec2(c.x+h*.18f,c.y-h*.70f),ImVec2(c.x-h*.18f,c.y+h*.70f),col,t);
}


static void AboutTab() {
    
    const char* kDevName="MW KRYVEX";
    const char* kDevRole="OWNER  /  LEAD DEVELOPER";
    const char* kContact="t.me/Kryvex_official09";
    const char* kBrand  ="KRYVEX";
    const char* kProject="KRYVEX SSSVIP";
    const char* kAbout1 ="KRYVEX MENU is an in-game overlay control center built around one floating logo. Tap the logo to reveal the radial navigation and the main panel, then pick a tab to open its controls.";
    const char* kAbout2 ="Every screen is designed to fit without scrolling, with rounded cards, a purple accent theme and smooth slide animations.";
    struct Log{ const char* v; const char* t; const char* desc; };
    static const Log logs[]={
        {"v0.1","Radial navigation","Donut-slice wheel with rounded corners, tight gaps and a pop-out selected slice."},
        {"v0.2","Logo hub","Round logo loaded from a byte array, sized and spaced to sit inside the ring."},
        {"v0.3","Home tab","Hero header, quick access buttons, how-to-use card and device information."},
        {"v0.4","Logo-first flow","Only the logo shows at start. Tap it to open tabs and panel, tap again to hide."},
        {"v0.5","Live stats","FPS, battery and ping pills appear beside the logo while everything is hidden."},
        {"v0.6","Free drag","The logo drags anywhere on screen instantly. No long press needed."},
        {"v0.7","Cleanup and new tabs","Removed the home bar and close button. Added the About and Build tabs."}
    };
    const int nLogs=(int)(sizeof(logs)/sizeof(logs[0]));
    
    ImDrawList* d=ImGui::GetWindowDrawList();
    const ImVec2 o=ImGui::GetCursorScreenPos();
    const float w=ImGui::GetContentRegionAvail().x;
    const float availH=ImGui::GetContentRegionAvail().y;
    const float gap=S(10);
    const ImU32 accent=IM_COL32(104,88,255,255);
    const ImU32 ink=IM_COL32(235,238,255,255);
    const ImU32 green=IM_COL32(120,230,170,255);
    const ImU32 divider=IM_COL32(44,48,100,170);

    const float topH=std::max(S(150),std::min(availH*0.46f,S(210)));
    const float botH=std::max(S(100),availH-topH-gap-S(4));
    const float devW=(w-gap)*0.42f;
    const float aboutW=w-gap-devW;

    
    {
        const ImVec2 a(o.x,o.y), b(o.x+devW,o.y+topH);
        CardFrame(d,a,b,"DEVELOPER");
        d->PushClipRect(a,b,true);
        const float lr=std::max(S(14),std::min(S(24),(topH-S(34)-S(8)-S(17)*4)*.5f));
        const ImVec2 c(a.x+S(16)+lr,a.y+S(34)+lr);
        d->AddCircleFilled(c,lr+S(2),IM_COL32(0,0,0,255),40);
        if(LogoTex) d->AddImageRounded(LogoTex,ImVec2(c.x-lr,c.y-lr),ImVec2(c.x+lr,c.y+lr),
                                       ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE,lr);
        d->AddCircle(c,lr+S(1.5f),IM_COL32(150,130,255,255),40,S(1.6f));
        Text(d,ImVec2(c.x+lr+S(12),c.y-S(13)),13,ink,kDevName,0,true);
        Text(d,ImVec2(c.x+lr+S(12),c.y+S(4)),8.5f,Muted(),kDevRole,0,true);

        const char* rl[4]={"CONTACT","BRAND","PROJECT","STATUS"};
        const char* rv[4]={kContact,kBrand,kProject,"ACTIVE DEVELOPMENT"};
        const float rowsTop=c.y+lr+S(10), rowsBot=b.y-S(8);
        const int nr=std::min(4,(int)((rowsBot-rowsTop)/S(17)));
        if(nr>0) {
            const float rh=(rowsBot-rowsTop)/nr;
            for(int i=0;i<nr;++i) {
                const float ry=rowsTop+i*rh;
                d->AddLine(ImVec2(a.x+S(12),ry),ImVec2(b.x-S(12),ry),divider,S(1.f));
                Text(d,ImVec2(a.x+S(16),ry+rh*.5f-S(5)),8.5f,Muted(),rl[i],0,true);
                TextRight(d,b.x-S(16),ry+rh*.5f-S(6),10,i==3?green:ink,rv[i],false);
            }
        }
        d->PopClipRect();
    }

    
    {
        const ImVec2 a(o.x+devW+gap,o.y), b(o.x+w,o.y+topH);
        CardFrame(d,a,b,"ABOUT THE MENU");
        d->PushClipRect(a,b,true);

        const char* chips[]={"RADIAL NAV","LOGO HUB","LIVE STATS","DRAG ANYWHERE","9 TABS"};
        float chipX=a.x+S(16);
        const float chipY=b.y-S(26);
        for(int k=0;k<5;++k) {
            const ImVec2 ts=TitleFont->CalcTextSizeA(S(8.5f),FLT_MAX,0,chips[k]);
            const float cw=ts.x+S(18);
            if(chipX+cw>b.x-S(12)) break;
            d->AddRectFilled(ImVec2(chipX,chipY),ImVec2(chipX+cw,chipY+S(18)),IM_COL32(104,88,255,60),S(9));
            d->AddRect(ImVec2(chipX,chipY),ImVec2(chipX+cw,chipY+S(18)),IM_COL32(140,120,255,140),S(9),0,S(1.f));
            Text(d,ImVec2(chipX+S(9),chipY+S(9)-ts.y*.5f),8.5f,IM_COL32(210,202,255,255),chips[k],0,true);
            chipX+=cw+S(6);
        }
        const float maxY=chipY-S(4), tw=aboutW-S(32);
        float ty=WrapText(d,ImVec2(a.x+S(16),a.y+S(34)),10,IM_COL32(205,210,235,255),kAbout1,tw,S(13.5f),maxY,false);
        WrapText(d,ImVec2(a.x+S(16),ty+S(5)),10,Muted(),kAbout2,tw,S(13.5f),maxY,false);
        d->PopClipRect();
    }

    
    {
        const ImVec2 a(o.x,o.y+topH+gap), b(o.x+w,o.y+topH+gap+botH);
        CardFrame(d,a,b,"CHANGELOG  /  DESIGN UPDATES");
        d->PushClipRect(a,b,true);
        const int cols=(w>S(560))?2:1;
        const int rowsPer=(nLogs+cols-1)/cols;
        const float top=a.y+S(36), bot=b.y-S(8);
        const float rowH=(bot-top)/rowsPer;
        const float colW=(w-S(24))/cols;

        for(int i=0;i<nLogs;++i) {
            const int col=i/rowsPer, row=i%rowsPer;
            const float x0=a.x+S(12)+col*colW, y0=top+row*rowH;
            const ImVec2 dot(x0+S(6),y0+S(8));
            const bool latest=(i==nLogs-1);

            if(row<rowsPer-1 && i+1<nLogs)
                d->AddLine(dot,ImVec2(dot.x,dot.y+rowH),IM_COL32(70,64,150,200),S(1.2f));
            d->AddCircleFilled(dot,S(4.5f),IM_COL32(15,18,40,255),20);
            d->AddCircle(dot,S(4.5f),accent,20,S(1.6f));
            d->AddCircleFilled(dot,S(2),latest?green:accent,12);

            const float vw=TitleFont->CalcTextSizeA(S(9),FLT_MAX,0,logs[i].v).x;
            const float tw2=TitleFont->CalcTextSizeA(S(10.5f),FLT_MAX,0,logs[i].t).x;
            Text(d,ImVec2(x0+S(20),y0+S(2)),9,IM_COL32(170,155,255,255),logs[i].v,0,true);
            Text(d,ImVec2(x0+S(20)+vw+S(8),y0+S(1)),10.5f,ink,logs[i].t,0,true);
            if(latest) Text(d,ImVec2(x0+S(20)+vw+S(8)+tw2+S(8),y0+S(3)),8,green,"LATEST",0,true);
            WrapText(d,ImVec2(x0+S(20),y0+S(17)),9,Muted(),logs[i].desc,colW-S(32),S(11.5f),y0+rowH,false);
        }
        d->PopClipRect();
    }

    ImGui::SetCursorScreenPos(o);
    ImGui::Dummy(ImVec2(w,std::max(S(10),availH-S(2))));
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
    
    const char* kVersion="V0.7";
    

    ImDrawList* d=ImGui::GetWindowDrawList();
    const ImVec2 o=ImGui::GetCursorScreenPos();
    const float w=ImGui::GetContentRegionAvail().x;
    const float availH=ImGui::GetContentRegionAvail().y;
    const float gap=S(10), rad=S(14);
    const ImU32 accent=IM_COL32(104,88,255,255);
    const ImU32 ink=IM_COL32(235,238,255,255);
    const ImU32 green=IM_COL32(120,230,170,255);
    const ImU32 yellow=IM_COL32(255,200,110,255);
    const ImU32 divider=IM_COL32(44,48,100,170);
    float y=0.f;

    
    const float heroH=std::max(S(92),std::min(availH*0.28f,S(120)));
    {
        const ImVec2 h0(o.x,o.y), h1(o.x+w,o.y+heroH);
        d->AddRectFilled(h0,h1,IM_COL32(22,20,60,245),rad);
        d->PushClipRect(h0,h1,true);
        d->AddCircleFilled(ImVec2(h1.x-S(10),h0.y+S(10)),S(90),IM_COL32(104,88,255,36),64);
        d->AddCircle(ImVec2(h1.x-S(10),h0.y+S(10)),S(58),IM_COL32(140,120,255,60),64,S(1.2f));
        d->PopClipRect();
        d->AddRect(h0,h1,IM_COL32(104,88,255,150),rad,0,S(1.2f));

        const float lr=S(28);
        const ImVec2 c(h0.x+S(16)+lr,h0.y+heroH*.5f);
        d->AddCircleFilled(c,lr,IM_COL32(104,88,255,60),48);
        d->AddCircle(c,lr,IM_COL32(150,130,255,255),48,S(1.8f));
        DrawBuildIcon(d,c,S(26),IM_COL32(210,202,255,255));

        const float tx=c.x+lr+S(16);
        Text(d,ImVec2(tx,h0.y+S(14)),10,Muted(),"BUILT ON",0,true);
        char big[96]; snprintf(big,sizeof(big),"%s  /  %s",BuildDateStr().c_str(),__TIME__);
        Text(d,ImVec2(tx,h0.y+S(30)),19,ink,big,0,true);
        const bool rel=(strcmp(BuildConfig(),"RELEASE")==0);
        float px=tx; const float py=h0.y+heroH-S(30);
        px+=PillAt(d,ImVec2(px,py),BuildConfig(),
                   rel?IM_COL32(40,160,110,60):IM_COL32(200,150,40,60),rel?green:yellow,rel?green:yellow)+S(8);
        px+=PillAt(d,ImVec2(px,py),BuildAbi(),IM_COL32(104,88,255,70),IM_COL32(200,192,255,255),IM_COL32(170,155,255,255))+S(8);
        PillAt(d,ImVec2(px,py),kVersion,IM_COL32(104,88,255,70),IM_COL32(200,192,255,255),IM_COL32(170,155,255,255));
    }
    y+=heroH+gap;

    
    const float gridH=std::max(S(130),std::min(availH*0.42f,S(175)));
    {
        static std::string sdk; if(sdk.empty()) sdk=SysProp("ro.build.version.sdk");
        char scl[24]; snprintf(scl,sizeof(scl),"%.2fx",Scale);
        const int sec=(int)ImGui::GetTime();
        char up[24]; snprintf(up,sizeof(up),"%02d:%02d:%02d",sec/3600,(sec/60)%60,sec%60);
        const bool rel=(strcmp(BuildConfig(),"RELEASE")==0);

        const std::vector<InfoItem> items={
            {"BUILD DATE",BuildDateStr(),ink},{"BUILD TIME",__TIME__,ink},
            {"VERSION",kVersion,ink},{"CONFIG",BuildConfig(),rel?green:yellow},
            {"COMPILER",BuildCompiler(),ink},{"C++ STANDARD",BuildCppStd(),ink},
            {"TARGET ABI",BuildAbi(),ink},{"ANDROID API",sdk,ink},
            {"DEAR IMGUI",IMGUI_VERSION,ink},{"GRAPHICS","OPENGL ES",ink},
            {"UI SCALE",scl,ink},{"SESSION UPTIME",up,green}};

        const int cols=(w>S(520))?4:3;
        const int rows=((int)items.size()+cols-1)/cols;
        const ImVec2 a(o.x,o.y+y), b(a.x+w,a.y+gridH);
        CardFrame(d,a,b,"BUILD DETAILS");
        d->PushClipRect(a,b,true);
        const float gx=a.x+S(12), gy=a.y+S(34);
        const float gw=w-S(24), gh=gridH-S(34)-S(6);
        const float cw=gw/cols, rh=gh/rows;
        for(int r=1;r<rows;++r) d->AddLine(ImVec2(gx,gy+r*rh),ImVec2(gx+gw,gy+r*rh),divider,S(1.f));
        for(int c=1;c<cols;++c) d->AddLine(ImVec2(gx+c*cw,gy+S(4)),ImVec2(gx+c*cw,gy+gh-S(4)),divider,S(1.f));
        for(size_t k=0;k<items.size();++k) {
            const int cI=(int)k%cols, rI=(int)k/cols;
            const float tx=gx+cI*cw+S(10), ty=gy+rI*rh;
            d->PushClipRect(ImVec2(gx+cI*cw,ty),ImVec2(gx+(cI+1)*cw-S(4),ty+rh),true);
            Text(d,ImVec2(tx,ty+rh*.5f-S(11)),8,Muted(),items[k].label,0,true);
            Text(d,ImVec2(tx,ty+rh*.5f+S(1)),11,items[k].col,items[k].value.c_str(),0,true);
            d->PopClipRect();
        }
        d->PopClipRect();
    }
    y+=gridH+gap;

    
    const float pH=availH-y-S(4);
    if(pH>=S(70)) {
        const ImVec2 a(o.x,o.y+y), b(a.x+w,a.y+pH);
        CardFrame(d,a,b,"BUILD PIPELINE");
        d->PushClipRect(a,b,true);
        const char* sn[4]={"SOURCE","COMPILE","LINK","READY"};
        const char* sc[4]={"UI header","Android NDK clang","Link and pack","Build complete"};
        const float stepW=(w-S(32))/4.f;
        const float cy=a.y+S(34)+S(12);
        for(int i=0;i<3;++i) {
            const float x1=a.x+S(16)+(i+.5f)*stepW+S(14), x2=a.x+S(16)+(i+1.5f)*stepW-S(14);
            d->AddLine(ImVec2(x1,cy),ImVec2(x2,cy),IM_COL32(70,190,140,200),S(1.6f));
        }
        for(int i=0;i<4;++i) {
            const float cx=a.x+S(16)+(i+.5f)*stepW;
            d->AddCircleFilled(ImVec2(cx,cy),S(11),IM_COL32(24,60,52,255),24);
            d->AddCircle(ImVec2(cx,cy),S(11),IM_COL32(70,190,140,255),24,S(1.6f));
            d->AddLine(ImVec2(cx-S(4.5f),cy),ImVec2(cx-S(1),cy+S(3.5f)),green,S(1.8f));
            d->AddLine(ImVec2(cx-S(1),cy+S(3.5f)),ImVec2(cx+S(4.5f),cy-S(3.5f)),green,S(1.8f));
            TextCenter(d,cx,cy+S(17),9.5f,ink,sn[i],true);
            if(pH>=S(96)) TextCenter(d,cx,cy+S(30),8.5f,Muted(),sc[i],false);
        }
        if(pH>=S(124)) {
            WrapText(d,ImVec2(a.x+S(16),cy+S(48)),9,Muted(),
                "Build date and time come straight from the compiler, so they refresh every time the project is rebuilt.",
                w-S(32),S(11.5f),b.y-S(6),false);
        }
        d->PopClipRect();
    }

    ImGui::SetCursorScreenPos(o);
    ImGui::Dummy(ImVec2(w,std::max(S(10),availH-S(2))));
}

static void RadialShowHome() {
    Page=6; PendingSection=nullptr; ResetGestures();
    RadialExpanded=false; ContentVisible=false; RadialAnim=0.f; ContentAnim=0.f;
}

static void RadialMenu() {
    
    static int lastFrame=-100;
    const int nowFrame=ImGui::GetFrameCount();
    if(nowFrame-lastFrame>2) RadialShowHome();
    lastFrame=nowFrame;

    RadialAnim+=((RadialExpanded?1.f:0.f)-RadialAnim)*std::min(1.f,ImGui::GetIO().DeltaTime*14.f);
    if(!RadialExpanded && RadialAnim<0.02f) RadialAnim=0.f;
    const float re=Ease(RadialAnim);

    const ImVec2 display=UsableDisplaySize();
    if(display.x<S(100) || display.y<S(140)) return;
    const float panelW=S(430), panelH=std::min(S(430),display.y-S(40));
    const bool sideBySide=display.x>S(1050);
    static ImVec2 radialOffset(0,0);
    ImVec2 p;
    if(sideBySide) p=ImVec2(MainPanelPos.x-panelW-S(14), MainPanelPos.y+(MainPanelSize.y-panelH)*.5f);
    else           p=ImVec2(S(10),std::max(S(54),(display.y-panelH)*.5f));

    
    const float mg=S(40);
    radialOffset.x=std::max(mg-panelW*.5f-p.x,std::min(radialOffset.x,display.x-mg-panelW*.5f-p.x));
    radialOffset.y=std::max(mg-panelH*.5f-p.y,std::min(radialOffset.y,display.y-mg-panelH*.5f-p.y));
    p.x+=radialOffset.x; p.y+=radialOffset.y;

    ImGui::SetNextWindowPos(p,ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(panelW,panelH),ImGuiCond_Always);
    const ImGuiWindowFlags flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar;

    if(ImGui::Begin("##floating_radial",nullptr,flags)) {
        ImGui::SetWindowFontScale(Scale*18.f/22.f);
        auto* d=ImGui::GetWindowDrawList();
        const ImGuiIO& io=ImGui::GetIO();

        
        const char* navNames[]={"HOME","VISUALS","MOVE","AIM","MEMORY","SETTINGS","SKINS","ABOUT","BUILD"};
        const int   pageOf[]  ={6,0,1,2,3,4,5,7,8};
        const int   N=(int)(sizeof(navNames)/sizeof(navNames[0]));
        const float popU        =11.f;
        const float rOutU       =std::min(panelW,panelH)/Scale*.5f-popU-6.f;
        const float logoFrac    =0.23f;
        const float logoGapFrac =0.10f;
        const float rLogoU      =rOutU*logoFrac;
        const float rInU        =rOutU*(logoFrac+logoGapFrac);
        const float gapPxU      =4.f;
        const float cornerOutU  =6.f;
        const float cornerInU   =3.f;
        const float contentPos  =0.50f;
        const float RPI=3.14159265f;
        

        const float cx=panelW/Scale*.5f, cy=panelH/Scale*.5f;
        const ImVec2 hub(p.x+S(cx),p.y+S(cy));
        const float rOut=S(rOutU), rIn=S(rInU), rLogo=S(rLogoU);
        const float step=360.f/N;

        
        const float mdx=io.MousePos.x-hub.x, mdy=io.MousePos.y-hub.y;
        const float mdist=std::sqrt(mdx*mdx+mdy*mdy);
        int hoverSlice=-1;
        if(RadialExpanded && re>0.6f && mdist>=rIn && mdist<=rOut+S(popU)) {
            float ang=std::atan2(mdy,mdx)*180.f/RPI + 90.f + step*.5f;
            while(ang<0.f) ang+=360.f;
            while(ang>=360.f) ang-=360.f;
            hoverSlice=std::min(N-1,(int)(ang/step));
        }

        
        static bool   lgDown=false, lgMoved=false;
        static ImVec2 lgStart(0,0), lgLast(0,0);
        const float hitR=rLogo+S(12);
        const bool onLogo=(mdx*mdx+mdy*mdy)<=hitR*hitR;

        if(ImGui::IsMouseClicked(0) && onLogo) {
            lgDown=true; lgMoved=false; lgStart=io.MousePos; lgLast=io.MousePos;
        }
        if(lgDown && io.MouseDown[0]) {
            const float tx=io.MousePos.x-lgStart.x, ty=io.MousePos.y-lgStart.y;
            if(!lgMoved && (tx*tx+ty*ty)>S(8)*S(8)) { lgMoved=true; lgLast=io.MousePos; }
            if(lgMoved) {
                radialOffset.x+=io.MousePos.x-lgLast.x;
                radialOffset.y+=io.MousePos.y-lgLast.y;
                lgLast=io.MousePos;
            }
        }
        if(lgDown && ImGui::IsMouseReleased(0)) {
            if(!lgMoved) {   
                if(!RadialExpanded)     { RadialExpanded=true; ContentVisible=true; }
                else if(ContentVisible) { ContentVisible=false; }
                else                    { RadialExpanded=false; }
            }
            lgDown=false; lgMoved=false;
        }

        
        if(RadialExpanded && re>0.6f) {
            ImGui::SetCursorPos(V(cx-rOutU-popU,cy-rOutU-popU));
            if(Tap("##radial_wheel",V((rOutU+popU)*2,(rOutU+popU)*2)) && hoverSlice>=0 && pageOf[hoverSlice]>=0) {
                Page=pageOf[hoverSlice];
                ContentVisible=true;
                PendingSection=nullptr; ResetGestures();
            }
        }

        
        const float halfGap=S(gapPxU)*.5f;
        const float cOut=S(cornerOutU), cIn=S(cornerInU);
        const int M=24;

        if(re>0.02f) for(int i=0;i<N;++i) {
            const int pid=pageOf[i];
            const bool real=(pid>=0);
            const bool active=real&&ContentVisible&&(Page==pid);
            const bool hover=real&&(hoverSlice==i);
            const float ri=rIn;
            const float roFull=rOut+(active?S(popU):(hover?S(4.f):0.f));
            const float ro=ri+(roFull-ri)*re;

            const float a =(-90.f+i*step)*RPI/180.f;
            const float hs=step*.5f*RPI/180.f;
            const float oA0=a-hs+std::asin(halfGap/ro), oA1=a+hs-std::asin(halfGap/ro);
            const float iA0=a-hs+std::asin(halfGap/ri), iA1=a+hs-std::asin(halfGap/ri);
            const float Lout=ro*(oA1-oA0);
            const float Lin =ri*(iA1-iA0);

            const ImU32 fill  = ScaleAlpha(active ? IM_COL32(104,88,255,255)
                              : hover  ? IM_COL32(36,40,88,235)
                                       : IM_COL32(15,18,40,220),re);
            const ImU32 border= ScaleAlpha(active ? IM_COL32(190,178,255,255)
                                       : IM_COL32(48,52,104,170),re);

            ImVec2 outerPts[M+1], innerPts[M+1];
            for(int k=0;k<=M;++k) {
                const float s=0.5f-0.5f*std::cos(RPI*k/M);
                const float e=std::min(s,1.f-s);
                float insO=0.f, insI=0.f;
                const float uo=e*Lout, ui=e*Lin;
                if(uo<cOut) { const float q=cOut-uo; insO=cOut-std::sqrt(std::max(0.f,cOut*cOut-q*q)); }
                if(ui<cIn ) { const float q=cIn -ui; insI=cIn -std::sqrt(std::max(0.f,cIn *cIn -q*q)); }
                const float ao=oA0+(oA1-oA0)*s, ai=iA0+(iA1-iA0)*s;
                outerPts[k]=ImVec2(hub.x+std::cos(ao)*(ro-insO),hub.y+std::sin(ao)*(ro-insO));
                innerPts[k]=ImVec2(hub.x+std::cos(ai)*(ri+insI),hub.y+std::sin(ai)*(ri+insI));
            }

            const ImDrawListFlags oldFlags=d->Flags;
            d->Flags&=~ImDrawListFlags_AntiAliasedFill;
            for(int k=0;k<M;++k)
                d->AddQuadFilled(outerPts[k],outerPts[k+1],innerPts[k+1],innerPts[k],fill);
            d->Flags=oldFlags;

            for(int k=0;k<=M;++k) d->PathLineTo(outerPts[k]);
            for(int k=M;k>=0;--k) d->PathLineTo(innerPts[k]);
            d->PathStroke(border,ImDrawFlags_Closed,S(active?1.4f:0.9f));

            
            const float ca=std::max(0.f,(re-0.45f)/0.55f);
            const float rC=ri+(ro-ri)*contentPos;
            const ImVec2 c(hub.x+std::cos(a)*rC,hub.y+std::sin(a)*rC);
            const ImU32 ic=ScaleAlpha(active?IM_COL32(255,255,255,255)
                          :real  ?IM_COL32(170,180,220,255):IM_COL32(95,102,140,255),ca);
            if(pid==6) DrawHomeIcon(d,ImVec2(c.x,c.y-S(8)),S(18),ic,
                                    active?ScaleAlpha(IM_COL32(104,88,255,255),ca):ScaleAlpha(IM_COL32(15,18,40,255),ca));
            else if(pid==7) DrawInfoIcon(d,ImVec2(c.x,c.y-S(8)),S(18),ic);
            else if(pid==8) DrawBuildIcon(d,ImVec2(c.x,c.y-S(8)),S(18),ic);
            else Icon(d,ImVec2(c.x-S(9),c.y-S(17)),S(18),NavIconIdx(pid),ic);

            const ImVec2 ls=TitleFont->CalcTextSizeA(S(9.f),FLT_MAX,0,navNames[i]);
            Text(d,ImVec2(c.x-ls.x*.5f,c.y+S(5)),9.f,
                 ScaleAlpha(active?IM_COL32(255,255,255,255):(real?Muted():IM_COL32(95,102,140,255)),ca),
                 navNames[i],0,true);
        }

        
        static bool logoTried=false;
        if(!LogoTex && !logoTried) {
            logoTried=true;
            LogoTex=LoadTextureFromMemory(jayhax_data,(int)sizeof(jayhax_data));
        }
        
        if(re<0.5f) {
            const float pul=0.5f+0.5f*std::sin((float)ImGui::GetTime()*3.f);
            d->AddCircle(hub,rLogo+S(5.f+3.f*pul),
                         ScaleAlpha(IM_COL32(150,130,255,170),(1.f-re*2.f)*(0.35f+0.65f*pul)),64,S(1.6f));
        }
        d->AddCircleFilled(hub,rLogo+S(2),IM_COL32(0,0,0,255),64);
        if(LogoTex) {
            d->AddImageRounded(LogoTex,
                ImVec2(hub.x-rLogo,hub.y-rLogo),ImVec2(hub.x+rLogo,hub.y+rLogo),
                ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE,rLogo);
        }
        d->AddCircle(hub,rLogo+S(1.5f),IM_COL32(150,130,255,255),64,S(1.8f));

        
        DrawLogoStats(d,hub,rLogo,std::max(0.f,1.f-re*2.5f));
    }
    ImGui::End();
}

static void NavigationSheet() {
    const float target=NavigationOpen?1.f:0.f;
    NavigationProgress+=(target-NavigationProgress)*std::min(1.f,ImGui::GetIO().DeltaTime*19.f);
    if(std::fabs(NavigationProgress-target)<.005f) NavigationProgress=target;
    if(NavigationProgress<=.001f) return;
    const ImVec2 display=UsableDisplaySize();
    const bool narrow=display.x<S(600);
    const ImVec2 size(std::min(S(790),display.x-S(24)),std::min(S(narrow?485:380),display.y-S(100)));
    const ImVec2 p((display.x-size.x)*.5f,display.y-S(62)-size.y+(1-NavigationProgress)*size.y);
    ImGui::SetNextWindowPos(ImVec2(0,0)); ImGui::SetNextWindowSize(display);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
    const ImGuiWindowFlags flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBackground;
    if(ImGui::Begin("##navigation_backdrop",nullptr,flags)) {
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(0,0),display,IM_COL32(3,6,12,(int)(160*NavigationProgress)));
        if(ImGui::InvisibleButton("##dismiss",display)) NavigationOpen=false;
    }
    ImGui::End(); ImGui::PopStyleVar();
    ImGui::SetNextWindowPos(p); ImGui::SetNextWindowSize(size);
    if(ImGui::Begin("##glass_navigation",nullptr,flags)) {
        ImGui::SetWindowFontScale(Scale*18.f/22.f);
        auto* d=ImGui::GetWindowDrawList();
        d->PushClipRect(p,Add(p,size),false);
        d->AddRectFilled(p,Add(p,size),IM_COL32(29,36,48,249),S(32));
        Glass(d,p,size,32);
        d->PopClipRect();
        ImGui::SetCursorPos(V(0,0));
        const bool handle=ImGui::InvisibleButton("##sheet_handle",ImVec2(size.x,S(32)));
        if((ImGui::IsItemActive() && ImGui::GetMouseDragDelta(0).y>S(28)) || handle) NavigationOpen=false;
        d->AddRectFilled(ImVec2(p.x+size.x*.5f-S(23),p.y+S(12)),ImVec2(p.x+size.x*.5f+S(23),p.y+S(16)),IM_COL32(238,244,255,160),S(2));
        Text(d,Add(p,V(22,39)),25,Ink(),"Navigation",0,true);
        Text(d,Add(p,V(22,72)),13,Muted(),"Choose a tab, then jump to a section.",size.x-S(44));
        ImGui::SetCursorPos(V(16,102));
        if(ImGui::BeginChild("##nav_content",ImVec2(size.x-S(32),size.y-S(116)),false)) {
            auto* tileDraw=ImGui::GetWindowDrawList();
            const int columns=narrow?3:5;
            if(ImGui::BeginTable("##tabs",columns,ImGuiTableFlags_SizingStretchSame)) {
                for(int i=0;i<6;++i) {
                    ImGui::TableNextColumn(); ImGui::PushID(i);
                    const ImVec2 tile=ImGui::GetCursorScreenPos();
                    const ImVec2 tileSize(ImGui::GetContentRegionAvail().x,S(86));
                    if(Tap("##tab",tileSize)) { Page=i; PendingSection=nullptr; ResetGestures(); }
                    Glass(tileDraw,tile,tileSize,23,Page==i,ImGui::IsItemHovered());
                    Icon(tileDraw,ImVec2(tile.x+tileSize.x*.5f-S(13),tile.y+S(12)),S(26),i,Ink());
                    const float textWidth=BodyFont->CalcTextSizeA(S(14),FLT_MAX,0,Pages[i]).x;
                    Text(tileDraw,ImVec2(tile.x+(tileSize.x-textWidth)*.5f,tile.y+S(49)),14,Ink(),Pages[i]);
                    if(Page==i) tileDraw->AddCircleFilled(ImVec2(tile.x+tileSize.x*.5f,tile.y+S(75)),S(2),Ink(),12);
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            ImGui::Spacing();
            ImGui::Text("%s sections",Pages[Page]);
            if(ImGui::BeginTable("##sections",narrow?1:2,ImGuiTableFlags_SizingStretchSame)) {
                for(int i=0;i<4 && Sections[Page][i];++i) {
                    ImGui::TableNextColumn();
                    if(Button(Sections[Page][i],ImVec2(-1,S(42)))) {
                        PendingSection=Sections[Page][i]; NavigationOpen=false;
                    }
                }
                ImGui::EndTable();
            }
            if(Button("Open selected tab",ImVec2(-1,S(44)),true)) NavigationOpen=false;
            ExclusiveDrag=false; ContentScroll();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

} // namespace StudioUI
#include "CompactPanel.h"
namespace StudioUI {
static void Draw() {
    if(UsableDisplaySize().x<100 || UsableDisplaySize().y<140) return;
    custom::touch::Update();
    Theme theme(menu);
#ifndef STUDIO_STANDALONE_PREVIEW
    if(!isLogin) { LoginPanel(); return; }
#endif
    CompactPanel();
}
} // namespace StudioUI

#include "../src/main/jni/Preview/PreviewState.h"
#include "../src/main/jni/UI/ApplicationUI.h"
#include "../src/main/jni/Trigger/TriggerOverlay.h"
#include "../src/main/jni/ImGui/imgui_impl_opengl3.h"
#include <EGL/eglext.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <set>
#include <vector>
#include <cstdio>
JavaVM* VM=nullptr;
static bool AccessMode=false,AccessPending=false,AccessRemember=false;
static char AccessKey[129]{};
static std::string AccessError;
static int Submissions=0,Pastes=0;
static std::unordered_map<ImGuiID, ImRect> Items;

void ImGuiTestEngineHook_ItemAdd(ImGuiContext*, ImGuiID id, const ImRect& bounds, const ImGuiLastItemData*) {
    if (id) Items.insert_or_assign(id, bounds);
}
void ImGuiTestEngineHook_ItemInfo(ImGuiContext*, ImGuiID, const char*, ImGuiItemStatusFlags) {}
void ImGuiTestEngineHook_Log(ImGuiContext*, const char*, ...) {}
const char* ImGuiTestEngine_FindItemDebugLabel(ImGuiContext*, ImGuiID) { return nullptr; }

static void Background(int width,int height) {
    glViewport(0,0,width,height);glDisable(GL_SCISSOR_TEST);
    glClearColor(.34f,.42f,.45f,1);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);
    for(int y=0;y<height;y+=24) for(int x=0;x<width;x+=24) {
        const bool alternate=((x/24+y/24)&1)!=0;
        glScissor(x,y,24,24);glClearColor(alternate?.53f:.32f,alternate?.64f:.43f,alternate?.65f:.47f,1);glClear(GL_COLOR_BUFFER_BIT);
    }
    glScissor(width/2-55,0,110,height);glClearColor(.22f,.30f,.33f,1);glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
}
static void Save(const std::filesystem::path& path,int width,int height) {
    std::vector<unsigned char> pixels(width*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    std::ofstream file(path,std::ios::binary);file<<"P6\n"<<width<<' '<<height<<"\n255\n";
    for(int y=height-1;y>=0;--y) for(int x=0;x<width;++x) file.write(reinterpret_cast<char*>(pixels.data()+(y*width+x)*4),3);
    assert(file.good());
}
static void Frame(int width=1280,int height=720) {
    auto& io=ImGui::GetIO();io.DisplaySize=ImVec2(width,height);io.DeltaTime=1.f/60.f;
    Items.clear();
    ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();Background(width,height);
    clay::Capture(width,height,StudioUI::ContentVisible,false,ImGui::GetTime());
    if(AccessMode) {
        custom::touch::Update();StudioUI::Theme theme(menu);
        const auto actions=StudioUI::DrawAccessPanel(AccessKey,sizeof(AccessKey),AccessRemember,AccessPending,AccessError);
        Submissions+=actions.submit;Pastes+=actions.paste;
    } else {
        PhantomTrigger::DrawCrosshair(ImGui::GetBackgroundDrawList(), width, height);
        StudioUI::Draw();
    }
    ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    assert(glGetError()==GL_NO_ERROR);
    assert(GImGui->StyleVarStack.Size==0 && GImGui->ColorStack.Size==0);
}
static ImVec2 Point(float x,float y) {return StudioUI::Add(StudioUI::CompactPosition,StudioUI::V(x,y));}
static void Move(ImVec2 at,int width=1280,int height=720) {
    auto& io=ImGui::GetIO();io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);io.AddMousePosEvent(at.x,at.y);Frame(width,height);
}
static void Down(ImVec2 at,int width=1280,int height=720) {Move(at,width,height);ImGui::GetIO().AddMouseButtonEvent(0,true);Frame(width,height);}
static void TouchUp(int width=1280,int height=720) {ImGui::GetIO().AddMouseButtonEvent(0,false);Frame(width,height);Frame(width,height);}
static void Click(ImVec2 at,int width=1280,int height=720) {Down(at,width,height);TouchUp(width,height);}
static ImRect SwipeArea() {
    auto* window=ImGui::FindWindowByName("##shai_restore");assert(window && window->Active);
    return Items.at(window->GetID("##swipe_open"));
}
static void SwipeOpen(int width=1280,int height=720) {
    const auto start=SwipeArea().GetCenter();
    Down(start,width,height);Move(ImVec2(start.x,start.y-StudioUI::S(96)),width,height);
    assert(!StudioUI::ContentVisible);
    TouchUp(width,height);assert(StudioUI::ContentVisible);
    for(int i=0;i<20;++i) Frame(width,height);
}
static ImGuiWindow* Content() {
    auto* root=ImGui::FindWindowByName("##shai_panel");assert(root);
    for(auto* window:GImGui->Windows)
        if(window->ParentWindow==root && window->Active && std::strstr(window->Name,"##compact_content")) return window;
    assert(false);return nullptr;
}
static ImRect Control(const char* card, const char* label, const char* widget = "##toggle", bool twoColumns = true) {
    ImGuiID seed = Content()->ID;
    if (twoColumns) seed = ImHashStr("##control_columns", 0, seed);
    seed = ImHashStr("##card", 0, ImHashStr(card, 0, seed));
    const auto labelId = ImHashStr(label, 0, seed);
    const auto id = widget ? ImHashStr(widget, 0, labelId) : labelId;
    const auto found = Items.find(id);
    if (found == Items.end()) std::fprintf(stderr, "Missing control %s / %s\n", card, label);
    assert(found != Items.end());
    assert(Content()->InnerClipRect.Overlaps(found->second));
    return found->second;
}
static void InputChecks() {
    StudioUI::ContentVisible=true;StudioUI::CompactPosition=ImVec2(-1,-1);Frame();Frame();
    const int pages[]{6,0,1,2,3,5,4};
    for(int i=0;i<7;++i) {Click(Point(22,57+i*39));assert(StudioUI::Page==pages[i]);}
    StudioUI::Page=1;Config.ExtraMenu.NoCrouch=false;Config.ExtraMenu.NoSprintFire=false;Frame();Frame();
    const auto movement = Control("Movement", "No Crouch");
    const auto pickup = Control("Pickup", "Fast Pickup");
    assert(pickup.Min.x > movement.Max.x && std::fabs(pickup.Min.y - movement.Min.y) < 2.f);
    Click(movement.GetCenter());assert(Config.ExtraMenu.NoCrouch);
    Click(Control("Movement", "No Sprint Fire Delay").GetCenter());assert(Config.ExtraMenu.NoSprintFire);
    Config.ExtraMenu.NoCrouch=false;
    auto start=Control("Movement", "No Crouch").GetCenter();
    Down(start);custom::touch::Cancel();ImGui::ClearActiveID();TouchUp();
    assert(!Config.ExtraMenu.NoCrouch);
    Config.ExtraMenu.PickupRange=1.f;
    auto track=Control("Pickup", "Pickup Range", "##value");
    start=ImVec2(track.Min.x+track.GetWidth()*.2f,track.GetCenter().y);
    Down(start);Move(ImVec2(track.Min.x+track.GetWidth()*.83f,start.y));TouchUp();
    assert(Config.ExtraMenu.PickupRange>2.f && Config.ExtraMenu.PickupRange<=3.f);
    const float range=Config.ExtraMenu.PickupRange;
    start=Control("Pickup", "Pickup Range", "##value").GetCenter();
    Down(start);Move(ImVec2(start.x,start.y-StudioUI::S(70)));TouchUp();
    assert(Config.ExtraMenu.PickupRange==range);
    Config.ExtraMenu.Speedhack=false;Config.ExtraMenu.SpeedhackValue=1.f;
    Click(Control("Travel", "Speed hack").GetCenter());assert(Config.ExtraMenu.Speedhack);
    auto speed=Control("Travel", "Speed multiplier", "##value");
    start=ImVec2(speed.Min.x+speed.GetWidth()*.8f,speed.GetCenter().y);
    Down(start);Move(ImVec2(speed.Max.x-1,start.y));TouchUp();
    assert(Config.ExtraMenu.SpeedhackValue>49 && Config.ExtraMenu.SpeedhackValue<=50);
    Click(Control("Travel", "Speed hack").GetCenter());assert(!Config.ExtraMenu.Speedhack);
    StudioUI::Page=2;PhantomTrigger::SetSettings({});Frame();Frame();
    Click(Control("Triggerbot", "Triggerbot").GetCenter());assert(PhantomTrigger::GetSettings().enabled);
    Config.Aim.LauncherTracking = false;
    Click(Control("Additional controls", "Auto Track").GetCenter());assert(Config.Aim.LauncherTracking);
    Click(Control("Additional controls", "Auto Track targets", "##value").GetCenter());
    auto* launcherPopup = GImGui->OpenPopupStack.Size ? GImGui->OpenPopupStack.back().Window : nullptr;
    assert(launcherPopup && launcherPopup->Active);
    Click(Items.at(ImHashStr("Vehicles", 0, launcherPopup->GetID(1))).GetCenter());
    assert(Config.Aim.LauncherTargets == 1);
    auto fov = Control("Assistance", "Field of view", "##value");
    auto fovStart = ImVec2(fov.Min.x + fov.GetWidth() * .2f, fov.GetCenter().y);
    Down(fovStart);Move(ImVec2(fov.Min.x + fov.GetWidth() * .6f, fovStart.y));TouchUp();
    assert(Config.Aim.size > 250 && Config.Aim.size < 350);
    Config.Aim.size = 0;
    Config.Aim.LauncherTargets = 2;
    Click(Control("Additional controls", "Auto Track").GetCenter());assert(!Config.Aim.LauncherTracking);
    StudioUI::Page=3;Config.ExtraMenu.Hit=false;Frame();Frame();
    Click(Control("Hitbox", "Adjustable Hitbox").GetCenter());assert(Config.ExtraMenu.Hit);
    const bool recoil = Config.ExtraMenu.Recoil;
    start=Control("Weapon handling", "No recoil").GetCenter();
    Down(start);Move(ImVec2(start.x,start.y-StudioUI::S(80)));TouchUp();
    assert(Config.ExtraMenu.Recoil==recoil);
    const auto* content=Content();
    const float expected=std::min(content->ScrollMax.y,StudioUI::S(80));
    assert(expected>0 && std::fabs(content->Scroll.y-expected)<1.f);
    StudioUI::Page=4;Config.ExtraMenu.Blueprints=false;Frame();Frame();
    Click(Control("Blueprints", "Equippable Blueprints").GetCenter());assert(Config.ExtraMenu.Blueprints);
    BlueprintTierFilter::SetMask(0);
    Click(Control("Blueprints", "Blueprint tiers", "##value").GetCenter());
    auto* tiersPopup=GImGui->OpenPopupStack.Size?GImGui->OpenPopupStack.back().Window:nullptr;
    assert(tiersPopup && tiersPopup->Active);
    Click(Items.at(ImHashStr("Mythic",0,tiersPopup->GetID(1))).GetCenter());
    assert(BlueprintTierFilter::GetMask()==BlueprintTierFilter::Mythic && GImGui->OpenPopupStack.Size);
    Click(Items.at(ImHashStr("Legendary",0,tiersPopup->GetID(2))).GetCenter());
    assert(BlueprintTierFilter::GetMask()==(BlueprintTierFilter::Mythic|BlueprintTierFilter::Legendary) && GImGui->OpenPopupStack.Size);
    Click(Items.at(ImHashStr("Mythic",0,tiersPopup->GetID(1))).GetCenter());
    assert(BlueprintTierFilter::GetMask()==BlueprintTierFilter::Legendary);
    Click(Items.at(ImHashStr("All blueprints",0,tiersPopup->GetID(0))).GetCenter());
    assert(BlueprintTierFilter::GetMask()==0);
    Click(ImVec2(1120,160));assert(!GImGui->OpenPopupStack.Size);
    Config.ExtraMenu.AntiFpsDrop=false;Config.ExtraMenu.MaxFrameRate=false;
    Click(Control("Performance", "Anti FPS drop").GetCenter());assert(Config.ExtraMenu.AntiFpsDrop);
    Click(Control("Performance", "Maximum frame rate").GetCenter());assert(Config.ExtraMenu.MaxFrameRate);
    const auto before=StudioUI::CompactPosition;
    start=Point(22,16);Down(start);Move(ImVec2(start.x+30,start.y+15));TouchUp();
    assert(StudioUI::CompactPosition.x>before.x+20 && StudioUI::CompactPosition.y>before.y+10);
    const auto beforeSidebar=StudioUI::CompactPosition;
    start=Point(22,420);Down(start);Move(ImVec2(start.x+24,start.y+12));TouchUp();
    assert(StudioUI::CompactPosition.x>beforeSidebar.x+15 && StudioUI::CompactPosition.y>beforeSidebar.y+7);
    Click(Point(687,16));assert(!StudioUI::ContentVisible);
    SwipeOpen();
    for(int page=0;page<9;++page) {StudioUI::Page=page;Frame();Frame();}
    StudioUI::Page=1;
    Frame(360,720);Frame(360,720);
    const auto stackedMovement=Control("Movement", "No Crouch", "##toggle", false);
    const auto stackedPickup=Control("Pickup", "Fast Pickup", "##toggle", false);
    assert(std::fabs(stackedPickup.Min.x-stackedMovement.Min.x)<2.f && stackedPickup.Min.y>stackedMovement.Max.y);
    std::puts("Destination UI: seven sidebar routes, feature bindings, drag/collapse/swipe restore, tap cancellation, single-rate touch scrolling and slider gestures passed");
}
static void SwipeChecks(const std::filesystem::path& output) {
    const int savedPage=StudioUI::Page;
    StudioUI::ContentVisible=false;StudioUI::BottomInset=0;Frame();Frame();
    Save(output/"menu-swipe-handle.ppm",1280,720);
    const auto start=SwipeArea().GetCenter();
    Click(start);assert(!StudioUI::ContentVisible);
    Down(start);Move(ImVec2(start.x,start.y-StudioUI::S(16)));TouchUp();assert(!StudioUI::ContentVisible);
    Down(start);Move(ImVec2(start.x+StudioUI::S(120),start.y-StudioUI::S(24)));TouchUp();assert(!StudioUI::ContentVisible);
    Down(start);Move(ImVec2(start.x,start.y+StudioUI::S(24)));TouchUp();assert(!StudioUI::ContentVisible);
    Down(ImVec2(start.x-StudioUI::S(110),start.y));Move(ImVec2(start.x,start.y-StudioUI::S(96)));
    TouchUp();assert(!StudioUI::ContentVisible);
    Down(start);Move(ImVec2(start.x,start.y-StudioUI::S(96)));
    custom::touch::Cancel();ImGui::ClearActiveID();TouchUp();assert(!StudioUI::ContentVisible);
    Down(start);Move(ImVec2(start.x,start.y-StudioUI::S(96)));
    assert(!StudioUI::ContentVisible && StudioUI::RestoreLift.value>0);
    Save(output/"menu-swipe-drag.ppm",1280,720);
    TouchUp();assert(StudioUI::ContentVisible && StudioUI::Page==savedPage);
    auto* panel=ImGui::FindWindowByName("##shai_panel");assert(panel);
    assert(panel->Pos.y>StudioUI::CompactPosition.y+StudioUI::S(40));
    Save(output/"menu-swipe-opening.ppm",1280,720);
    for(int i=0;i<20;++i) Frame();
    assert(std::fabs(panel->Pos.y-StudioUI::CompactPosition.y)<1.f);
    Save(output/"menu-swipe-open.ppm",1280,720);
    const ImVec2 layouts[]{ImVec2(1280,720),ImVec2(640,360),ImVec2(360,720)};
    for(const auto layout:layouts) {
        const int width=static_cast<int>(layout.x),height=static_cast<int>(layout.y);
        StudioUI::ContentVisible=false;StudioUI::BottomInset=32;Frame(width,height);Frame(width,height);
        const auto area=SwipeArea();
        assert(area.Min.x>=0 && area.Max.x<=width && area.Max.y<=height-StudioUI::BottomInset);
        if(width==360) Save(output/"menu-swipe-portrait.ppm",width,height);
        SwipeOpen(width,height);assert(StudioUI::Page==savedPage);
    }
    StudioUI::ContentVisible=false;Frame();Frame();
    const auto rotatingStart=SwipeArea().GetCenter();
    Down(rotatingStart);Move(ImVec2(rotatingStart.x,rotatingStart.y-StudioUI::S(96)));
    Frame(360,720);TouchUp(360,720);assert(!StudioUI::ContentVisible);
    StudioUI::BottomInset=0;StudioUI::ContentVisible=true;Frame();Frame();
    std::puts("Swipe handle: upward release opens with animation; taps, short, sideways, downward, outside, canceled and rotated gestures stay closed; three layouts and Android bottom insets passed");
}
static void CrosshairChecks(const std::filesystem::path& output) {
    StudioUI::Page = 2;
    StudioUI::ContentVisible = true;
    StudioUI::CompactPosition = ImVec2(-1, -1);
    PhantomTrigger::SetSettings({});
    TriggerDotStyle::appearance = {};
    Frame();Frame();
    Click(Control("Triggerbot", "Crosshair").GetCenter());
    assert(PhantomTrigger::GetSettings().showDot);
    Click(Control("Triggerbot", "Crosshair style", "##value").GetCenter());
    auto* popup = GImGui->OpenPopupStack.Size ? GImGui->OpenPopupStack.back().Window : nullptr;
    assert(popup && popup->Active);
    Click(Items.at(ImHashStr("Cross", 0, popup->GetID(1))).GetCenter());
    assert(TriggerDotStyle::appearance.shape == TriggerDotStyle::Shape::Cross);
    auto size = Control("Triggerbot", "Crosshair size", "##value");
    auto start = ImVec2(size.Min.x + size.GetWidth() * .2f, size.GetCenter().y);
    Down(start);Move(ImVec2(size.Min.x + size.GetWidth() * .6f, start.y));TouchUp();
    assert(TriggerDotStyle::appearance.radius > 16);
    Save(output/"crosshair-controls.ppm", 1280, 720);
    Click(Control("Triggerbot", "Crosshair adjustments", nullptr).GetCenter());
    auto gap = Control("Triggerbot", "Crosshair gap", "##value");
    start = ImVec2(gap.Min.x + gap.GetWidth() * .2f, gap.GetCenter().y);
    Down(start);Move(ImVec2(gap.Min.x + gap.GetWidth() * .8f, start.y));TouchUp();
    assert(TriggerDotStyle::appearance.gap > 16);
    Click(Control("Triggerbot", "Crosshair adjustments", nullptr).GetCenter());
    Click(Control("Triggerbot", "Reset crosshair", nullptr).GetCenter());
    assert(TriggerDotStyle::appearance.shape == TriggerDotStyle::Shape::Dot &&
        TriggerDotStyle::appearance.radius == 3 && TriggerDotStyle::appearance.gap == 3);
    Click(Control("Triggerbot", "Crosshair").GetCenter());
    assert(!PhantomTrigger::GetSettings().showDot);
    StudioUI::ContentVisible = false;
    Frame();Frame();
    const auto pixels = [] {
        std::vector<unsigned char> result(200 * 200 * 4);
        glReadPixels(540, 260, 200, 200, GL_RGBA, GL_UNSIGNED_BYTE, result.data());
        return result;
    };
    const auto baseline = pixels();
    auto settings = PhantomTrigger::GetSettings();
    settings.showDot = true;
    PhantomTrigger::SetSettings(settings);
    std::set<std::uint64_t> signatures;
    for (int shape = 0; shape < 5; ++shape) {
        auto& style = TriggerDotStyle::appearance;
        style = {};
        style.shape = static_cast<TriggerDotStyle::Shape>(shape);
        style.radius = 10;
        style.gap = 4;
        style.thickness = 3;
        style.outline = 2;
        style.color[0] = .15f;style.color[1] = 1;style.color[2] = .45f;
        style.offsetX = 20;style.offsetY = -12;
        Frame();Frame();
        const auto rendered = pixels();
        assert(rendered != baseline);
        std::uint64_t signature = 1469598103934665603ULL;
        for (auto channel : rendered) signature = (signature ^ channel) * 1099511628211ULL;
        signatures.insert(signature);
        Save(output/("crosshair-" + std::to_string(shape) + ".ppm"), 1280, 720);
    }
    assert(signatures.size() == 5);
    settings.showDot = false;
    PhantomTrigger::SetSettings(settings);
    TriggerDotStyle::appearance = {};
    StudioUI::ContentVisible = true;
    Frame();
    std::puts("Crosshair: enable/disable, style selection, size/gap adjustments, reset and five distinct rendered styles passed");
}

static void DropdownChecks(const std::filesystem::path& output) {
    const auto original=BlueprintTierFilter::GetMask();
    for(const auto size:{ImVec2(1280,720),ImVec2(1280,576),ImVec2(640,360),ImVec2(360,720)}) {
        const int width=static_cast<int>(size.x),height=static_cast<int>(size.y);
        StudioUI::Page=4;StudioUI::ContentVisible=true;StudioUI::CompactPosition=ImVec2(-1,-1);
        StudioUI::BottomInset=height==576?28:0;
        BlueprintTierFilter::SetMask(0);Frame(width,height);Frame(width,height);
        const auto field=Control("Blueprints","Blueprint tiers","##value",width!=360);
        assert(field.GetHeight()>=48);
        Click(field.GetCenter(),width,height);
        auto* popup=GImGui->OpenPopupStack.Size?GImGui->OpenPopupStack.back().Window:nullptr;
        assert(popup && popup->Active);
        assert(popup->Pos.x>=0 && popup->Pos.y>=0 && popup->Pos.x+popup->Size.x<=width);
        assert(popup->Pos.y+popup->Size.y<=height-StudioUI::BottomInset);
        assert(popup->CalcFontSize()>=16);
        const char* names[]{"All blueprints","Mythic","Legendary","Epic","Common"};
        for(int i=0;i<5;++i) assert(Items.at(ImHashStr(names[i],0,popup->GetID(i))).GetHeight()>=48);
        const auto reveal=[&](int index) {
            for(int attempt=0;attempt<10;++attempt) {
                const auto row=Items.at(ImHashStr(names[index],0,popup->GetID(index)));
                if(popup->InnerClipRect.Contains(row.GetCenter())) return;
                const auto before=BlueprintTierFilter::GetMask();
                const auto start=popup->InnerClipRect.GetCenter();
                Down(start,width,height);
                Move(ImVec2(start.x,start.y+(row.GetCenter().y>popup->InnerClipRect.Max.y?-70:70)),width,height);
                TouchUp(width,height);
                assert(BlueprintTierFilter::GetMask()==before && GImGui->OpenPopupStack.Size);
            }
            assert(false);
        };
        reveal(1);Click(Items.at(ImHashStr(names[1],0,popup->GetID(1))).GetCenter(),width,height);
        assert(BlueprintTierFilter::GetMask()==BlueprintTierFilter::Mythic && GImGui->OpenPopupStack.Size);
        if(popup->ScrollMax.y>0) {
            const auto before=popup->Scroll.y;
            const auto mask=BlueprintTierFilter::GetMask();
            const auto start=popup->InnerClipRect.GetCenter();
            Down(start,width,height);Move(ImVec2(start.x,start.y-70),width,height);TouchUp(width,height);
            assert(popup->Scroll.y>before && BlueprintTierFilter::GetMask()==mask && GImGui->OpenPopupStack.Size);
        }
        reveal(4);Click(Items.at(ImHashStr(names[4],0,popup->GetID(4))).GetCenter(),width,height);
        assert(BlueprintTierFilter::GetMask()==(BlueprintTierFilter::Mythic|BlueprintTierFilter::Common));
        Save(output/("dropdown-"+std::to_string(width)+"x"+std::to_string(height)+".ppm"),width,height);
        Click(ImVec2(width-2,height-2),width,height);assert(!GImGui->OpenPopupStack.Size);
    }
    BlueprintTierFilter::SetMask(original);StudioUI::BottomInset=0;Frame();Frame();
    std::puts("Dropdowns: 48-pixel touch fields/rows, readable text, viewport/inset bounds, multi-select persistence and swipe scrolling without accidental selection at four display sizes passed");
}

static void MultisampleCheck() {
    GLuint fbo,buffer;glGenFramebuffers(1,&fbo);glGenRenderbuffers(1,&buffer);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);glBindRenderbuffer(GL_RENDERBUFFER,buffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER,4,GL_RGBA8,1280,720);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,buffer);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    Background(1280,720);clay::Capture(1280,720,true,false,ImGui::GetTime()+2);
    assert(clay::materialValid && glGetError()==GL_NO_ERROR);
    GLint current;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&current);assert(static_cast<GLuint>(current)==fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,0);glDeleteFramebuffers(1,&fbo);glDeleteRenderbuffers(1,&buffer);
    std::puts("Frosted glass: multisample framebuffer resolve and framebuffer-state restoration passed");
}
static void CachedDrawCheck() {
    Frame();Frame();
    const auto read=[] {
        std::vector<unsigned char> pixels(1280*720*4);
        glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;
    };
    const auto before=read();
    auto* data=ImGui::GetDrawData();
    const auto frame=GImGui->FrameCount,vertices=data->TotalVtxCount;
    for(int i=0;i<16;++i) {
        Background(1280,720);
        ImGui_ImplOpenGL3_RenderDrawData(data);
        assert(glGetError()==GL_NO_ERROR && data->TotalVtxCount==vertices && GImGui->FrameCount==frame);
    }
    assert(read()==before);
    std::puts("Cached overlay: repeated drawing without layout rebuild remains pixel-identical with live glass callbacks and valid GL state");
}
static ImRect PreviewControl(const char* label,const char* widget=nullptr,int width=1280,int height=720) {
    for(int step=0;step<120;++step) {
        const bool columns=Content()->WorkRect.GetWidth()>=StudioUI::S(490);
        auto seed=Content()->ID;
        if(columns) seed=ImHashStr("##control_columns",0,seed);
        seed=ImHashStr("##card",0,ImHashStr("Lucky Draw",0,seed));
        auto id=ImHashStr(label,0,seed);if(widget) id=ImHashStr(widget,0,id);
        const auto at=Items.find(id);
        if(at!=Items.end()) {
            const auto clip=Content()->InnerClipRect;
            if(clip.Contains(at->second.GetCenter())) return at->second;
            Content()->Scroll.y=std::max(0.f,std::min(Content()->ScrollMax.y,
                Content()->Scroll.y+at->second.GetCenter().y-clip.GetCenter().y));
        } else Content()->Scroll.y=std::min(Content()->ScrollMax.y,step*StudioUI::S(48));
        Frame(width,height);Frame(width,height);
    }
    std::fprintf(stderr,"Preview control not reachable: %s\n",label);assert(false);return {};
}
static void LocalPreviewChecks(const std::filesystem::path& output) {
    auto& session=spin_flex::Current();
    StudioUI::Page=3;StudioUI::ContentVisible=true;StudioUI::CompactPosition=ImVec2(-1,-1);
    Config.ExtraMenu.Hit=false;session.SetEnabled(false);StudioUI::LocalPreviewOpen=false;
    Frame();Frame();Content()->Scroll.y=0;Frame();Frame();
    assert(session.Balance()==0 && !session.Enabled() && session.Draw(0)->progress==0);
    Click(PreviewControl("Spin To Flex","##toggle").GetCenter());assert(session.Enabled());
    Click(PreviewControl("Open local preview").GetCenter());assert(StudioUI::LocalPreviewOpen);
    const auto open=[&](int width=1280,int height=720) {
        Click(PreviewControl("##preview_cp",nullptr,width,height).GetCenter(),width,height);
        assert(GImGui->OpenPopupStack.Size);
        auto* popup=GImGui->OpenPopupStack.back().Window;assert(popup && popup->Active);return popup;
    };
    ImGuiWindow* popup=open();
    const auto key=[&](const char* label) {return Items.at(popup->GetID(label));};
    const auto type=[&](const std::string& text) {
        Click(key("Clear").GetCenter());
        for(const char c:text) {const char label[]{c,0};Click(key(label).GetCenter());}
    };
    type("500000");Click(key("Apply").GetCenter());assert(session.Balance()==500000 && session.Draw(0)->progress==0);
    const auto first=PreviewControl("Spin preview");assert(first.GetHeight()>=48);
    Click(first.GetCenter());assert(session.Balance()==499970 && session.Draw(0)->progress==1 && session.Reveal().active);
    Click(first.GetCenter());assert(session.Balance()==499970 && session.Draw(0)->progress==1);
    Save(output/"spin-local-reveal.ppm",1280,720);
    const auto elapsed=session.Reveal().elapsed;
    StudioUI::ContentVisible=false;Frame();Frame();assert(session.Reveal().elapsed==elapsed && session.Balance()==499970);
    StudioUI::ContentVisible=true;Frame();Frame();
    Click(PreviewControl("Skip reveal").GetCenter());assert(!session.Reveal().active && session.Balance()==499970);
    Click(PreviewControl("Spin preview").GetCenter());assert(session.Balance()==499890 && session.Draw(0)->progress==2);
    session.SkipReveal();Frame();Frame();
    Click(PreviewControl("Close local preview").GetCenter());assert(!StudioUI::LocalPreviewOpen && session.Balance()==499890);
    Click(PreviewControl("Spin To Flex","##toggle").GetCenter());assert(!session.Enabled() && session.Draw(0)->progress==2);
    Click(PreviewControl("Spin To Flex","##toggle").GetCenter());assert(session.Enabled());
    Click(PreviewControl("Open local preview").GetCenter());assert(session.Balance()==499890);
    const auto select=[&](int index) {
        Click(PreviewControl("Local draw","##value").GetCenter());
        auto* choices=GImGui->OpenPopupStack.back().Window;assert(choices && choices->Active);
        Click(Items.at(ImHashStr(session.Draw(index)->title.data(),0,choices->GetID(index))).GetCenter());
        assert(session.SelectedIndex()==static_cast<std::size_t>(index));
    };
    select(1);assert(session.Draw(1)->progress==0 && session.CurrentQuote().cost==20);
    Click(PreviewControl("Spin preview").GetCenter());assert(session.Balance()==499870 && session.Draw(1)->progress==1 && session.Draw(0)->progress==2);
    session.SkipReveal();select(0);assert(session.CurrentQuote().cost==150 && session.Draw(0)->progress==2);
    popup=open();type("42");Click(key("Cancel").GetCenter());assert(session.Balance()==499870);
    popup=open();type("18446744073709551616");Click(key("Apply").GetCenter());
    assert(GImGui->OpenPopupStack.Size && session.Balance()==499870 && session.CurrentStatus()==spin_flex::Status::InvalidAmount);
    type("18446744073709551615");Click(key("Apply").GetCenter());
    assert(session.Balance()==std::numeric_limits<std::uint64_t>::max() && session.Draw(0)->progress==2);
    popup=open();Click(key("Clear").GetCenter());Click(key("Apply").GetCenter());
    assert(GImGui->OpenPopupStack.Size && session.Balance()==std::numeric_limits<std::uint64_t>::max());
    Click(key("0").GetCenter());Click(key("Apply").GetCenter());assert(session.Balance()==0 && session.Draw(0)->progress==2);
    Click(PreviewControl("Spin preview").GetCenter());assert(session.Balance()==0 && session.Draw(0)->progress==2 && session.CurrentStatus()==spin_flex::Status::InsufficientCP);
    Save(output/"spin-local-insufficient.ppm",1280,720);
    const ImVec2 sizes[]{{1280,720},{1280,576},{640,360},{360,720}};
    for(const auto size:sizes) {
        const int width=static_cast<int>(size.x),height=static_cast<int>(size.y);
        StudioUI::CompactPosition=ImVec2(-1,-1);StudioUI::BottomInset=height==576?28:0;
        Frame(width,height);Frame(width,height);Content()->Scroll.y=0;Frame(width,height);Frame(width,height);
        const auto field=PreviewControl("##preview_cp",nullptr,width,height);assert(field.GetHeight()>=48);
        char name[80];std::snprintf(name,sizeof(name),"spin-local-%dx%d.ppm",width,height);Save(output/name,width,height);
        popup=open(width,height);Frame(width,height);Frame(width,height);
        assert(popup->Pos.x>=0 && popup->Pos.y>=0 && popup->Pos.x+popup->Size.x<=width+1 &&
            popup->Pos.y+popup->Size.y<=height-StudioUI::BottomInset+1);
        for(const char* label:{"0","1","Clear","Delete","Cancel","Apply"}) {
            const auto bounds=key(label);assert(bounds.GetWidth()>=48 && bounds.GetHeight()>=48);
        }
        std::snprintf(name,sizeof(name),"spin-local-keypad-%dx%d.ppm",width,height);Save(output/name,width,height);
        if(!popup->InnerClipRect.Contains(key("Cancel").GetCenter())) {
            popup->Scroll.y=popup->ScrollMax.y;Frame(width,height);Frame(width,height);
        }
        Click(key("Cancel").GetCenter(),width,height);assert(!GImGui->OpenPopupStack.Size);
    }
    session.SetEnabled(false);StudioUI::LocalPreviewOpen=false;StudioUI::BottomInset=0;
    StudioUI::CompactPosition=ImVec2(-1,-1);Frame();Frame();
    std::puts("Local preview UI: CP debit/progression, double tap, animation/skip, hide/reopen retention, disable/resume, independent catalogs, visible input/funds errors and four touch layouts passed");
}
static ImVec2 AccessPoint(float x,float y) {return StudioUI::Add(StudioUI::AccessPosition,StudioUI::V(x,y));}
static void AccessChecks(const std::filesystem::path& output) {
    AccessMode=true;AccessError.clear();
    for(const auto size:{ImVec2(1280,720),ImVec2(640,360),ImVec2(360,720)}) {
        for(int i=0;i<4;++i) Frame(size.x,size.y);
        assert(StudioUI::AccessPosition.x>=0 && StudioUI::AccessPosition.y>=0);
        assert(StudioUI::AccessSize.x<size.x && StudioUI::AccessSize.y<size.y);
        const auto name=size.x==1280?"login":size.x==640?"login-landscape":"login-portrait";
        Save(output/(std::string(name)+".ppm"),size.x,size.y);
    }
    Frame();Frame();
    Click(AccessPoint(80,185));assert(AccessRemember);
    Click(AccessPoint(90,227));assert(Pastes==1);
    std::snprintf(AccessKey,sizeof(AccessKey),"%s","fixture-key");
    Click(AccessPoint(340,227));assert(Submissions==1);
    AccessPending=true;Frame();Click(AccessPoint(340,227));Click(AccessPoint(80,185));
    assert(Submissions==1 && AccessRemember);
    Save(output/"login-pending.ppm",1280,720);
    AccessPending=false;AccessError="Access key rejected";Frame();
    Save(output/"login-rejected.ppm",1280,720);
    AccessMode=false;AccessKey[0]='\0';Frame();
    std::puts("SHAI login UI: centered landscape/portrait layouts, remember/paste/submit controls, pending-input lockout and readable panel rejection passed");
}
int main(int argc,char** argv) {
    assert(argc==2 || argc==3);const std::filesystem::path output(argv[1]);std::filesystem::create_directories(output);
    auto platform=reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));assert(platform);
    const auto display=platform(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);EGLint major,minor;assert(eglInitialize(display,&major,&minor));
    assert(eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint attributes[]{EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig config;EGLint count;assert(eglChooseConfig(display,attributes,&config,1,&count)&&count);
    const EGLint contextAttributes[]{EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto context=eglCreateContext(display,config,EGL_NO_CONTEXT,contextAttributes);
    const EGLint surfaceAttributes[]{EGL_WIDTH,1280,EGL_HEIGHT,720,EGL_NONE};
    const auto surface=eglCreatePbufferSurface(display,config,surfaceAttributes);assert(eglMakeCurrent(display,surface,surface,context));
    ImGui::CreateContext();GImGui->TestEngineHookItems=true;
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DeltaTime=1.f/60.f;
    StudioUI::Initialize(io);InitializePreviewState();
    menu[0]=173.f/255.f;menu[1]=192.f/255.f;menu[2]=1;
    Config.ExtraMenu.NoCrouch=Config.ExtraMenu.NoSprintFire=Config.ExtraMenu.NoSlideFatigue=true;
    Config.ExtraMenu.FastPickup=true;Config.ExtraMenu.PickupRange=2.2f;Config.ExtraMenu.Hit=true;Config.ExtraMenu.HitboxScale=2.5f;
    pickup::available=slide_fatigue::available=true;
    if(argc==3) {
        auto image=std::make_shared<ui_assets::Pixels>();image->width=1024;image->height=576;image->frames=132;image->columns=16;image->duration=16.466667;
        std::ifstream file(argv[2],std::ios::binary);image->rgba={std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        assert(image->rgba.size()==1024*576*4);
        auto snapshot=std::make_shared<ui_assets::Snapshot>();snapshot->video=image;ui_assets::Publish(snapshot);
    }
    assert(ImGui_ImplOpenGL3_Init("#version 300 es"));
    const int pages[]{1,3,2,4,1,1};const char* names[]{"movement","memory","trigger","blueprints","landscape","portrait"};
    for(int i=0;i<6;++i) {
        const int width=i==4?640:i==5?360:1280,height=i==4?360:720;
        StudioUI::Page=pages[i];StudioUI::ContentVisible=true;StudioUI::CompactPosition=ImVec2(-1,-1);
        for(int frame=0;frame<(i==0?48:4);++frame) {
            io.DisplaySize=ImVec2(width,height);ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();
            Background(width,height);clay::Capture(width,height,true,false,ImGui::GetTime());
            StudioUI::Draw();ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            assert(glGetError()==GL_NO_ERROR);assert(clay::materialValid);
            assert(GImGui->StyleVarStack.Size==0 && GImGui->ColorStack.Size==0);
        }
        Save(output/(std::string(names[i])+".ppm"),width,height);
    }
    StudioUI::Page=1;StudioUI::ContentVisible=true;io.DisplaySize=ImVec2(1280,720);io.DeltaTime=8.f;
    ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();Background(1280,720);clay::Capture(1280,720,true,false,ImGui::GetTime());StudioUI::Draw();ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    Save(output/"video-later.ppm",1280,720);assert(glGetError()==GL_NO_ERROR);
    AccessChecks(output);InputChecks();SwipeChecks(output);CrosshairChecks(output);DropdownChecks(output);LocalPreviewChecks(output);CachedDrawCheck();MultisampleCheck();
    ImGui_ImplOpenGL3_Shutdown();ImGui::DestroyContext();eglTerminate(display);
    std::puts("Destination UI: production controls and frosted shader rendered in six layouts; balanced stacks and GL state passed");
    return 0;
}

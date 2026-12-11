#include "../src/main/jni/Preview/PreviewState.h"
#include "../src/main/jni/UI/ApplicationUI.h"
#include "../src/main/jni/UI/Crosshair.h"
#include "../src/main/jni/ImGui/imgui_impl_opengl3.h"
#include <EGL/eglext.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <set>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include "../src/main/jni/ImGui/stb_image.h"
JavaVM* VM=nullptr;
static bool AccessMode=false,AccessPending=false,AccessRemember=false;
static char AccessKey[129]{};
static std::string AccessError;
static int Submissions=0,Pastes=0;
static std::unordered_map<ImGuiID, ImRect> Items;
static std::unordered_map<ImGuiID, ImVec2> ItemSpacing;

void ImGuiTestEngineHook_ItemAdd(ImGuiContext* context, ImGuiID id, const ImRect& bounds, const ImGuiLastItemData*) {
    if(id) {
        Items.insert_or_assign(id,bounds);
        ItemSpacing.insert_or_assign(id,context->Style.ItemSpacing);
    }
}
void ImGuiTestEngineHook_ItemInfo(ImGuiContext*, ImGuiID, const char*, ImGuiItemStatusFlags) {}
void ImGuiTestEngineHook_Log(ImGuiContext*, const char*, ...) {}
const char* ImGuiTestEngine_FindItemDebugLabel(ImGuiContext*, ImGuiID) { return nullptr; }

static bool DrawBackdrop(int width,int height) {
    const char* path=std::getenv("SHAI_PREVIEW_BACKDROP");
    if(!path || !path[0]) return false;
    static GLuint program=0,texture=0,vertexArray=0;
    static int imageWidth=0,imageHeight=0;
    GLint previousProgram,previousArray,previousActive,previousTexture,previousSampler;
    glGetIntegerv(GL_CURRENT_PROGRAM,&previousProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&previousArray);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&previousActive);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousTexture);
    glGetIntegerv(GL_SAMPLER_BINDING,&previousSampler);
    if(!program) {
        const auto compile=[](GLenum type,const char* source) {
            const GLuint shader=glCreateShader(type);
            glShaderSource(shader,1,&source,nullptr);glCompileShader(shader);
            GLint compiled=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&compiled);assert(compiled);
            return shader;
        };
        const char* vertexSource=R"(#version 300 es
            out vec2 uv;
            void main() {
                vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));
                uv=vec2(p.x,1.0-p.y);
                gl_Position=vec4(p*2.0-1.0,0.0,1.0);
            })";
        const char* fragmentSource=R"(#version 300 es
            precision mediump float;
            in vec2 uv;
            uniform sampler2D image;
            uniform vec2 crop;
            out vec4 color;
            void main() { color=texture(image,(uv-0.5)*crop+0.5); })";
        const GLuint vertex=compile(GL_VERTEX_SHADER,vertexSource);
        const GLuint fragment=compile(GL_FRAGMENT_SHADER,fragmentSource);
        program=glCreateProgram();glAttachShader(program,vertex);glAttachShader(program,fragment);glLinkProgram(program);
        glDeleteShader(vertex);glDeleteShader(fragment);
        GLint linked=0;glGetProgramiv(program,GL_LINK_STATUS,&linked);assert(linked);
        int channels=0;
        auto* pixels=stbi_load(path,&imageWidth,&imageHeight,&channels,4);
        if(!pixels) std::fprintf(stderr,"Cannot load SHAI_PREVIEW_BACKDROP %s\n",path);
        assert(pixels && imageWidth>0 && imageHeight>0);
        glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,imageWidth,imageHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        stbi_image_free(pixels);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenVertexArrays(1,&vertexArray);
        std::printf("Preview backdrop loaded from %s\n",path);
    }
    const bool blend=glIsEnabled(GL_BLEND),depth=glIsEnabled(GL_DEPTH_TEST),cull=glIsEnabled(GL_CULL_FACE);
    glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
    glUseProgram(program);glBindVertexArray(vertexArray);glBindTexture(GL_TEXTURE_2D,texture);glBindSampler(0,0);
    glUniform1i(glGetUniformLocation(program,"image"),0);
    const float viewportAspect=static_cast<float>(width)/height;
    const float imageAspect=static_cast<float>(imageWidth)/imageHeight;
    glUniform2f(glGetUniformLocation(program,"crop"),std::min(1.f,viewportAspect/imageAspect),std::min(1.f,imageAspect/viewportAspect));
    glDrawArrays(GL_TRIANGLES,0,3);
    glUseProgram(previousProgram);glBindVertexArray(previousArray);
    glBindTexture(GL_TEXTURE_2D,previousTexture);glBindSampler(0,previousSampler);glActiveTexture(previousActive);
    if(blend) glEnable(GL_BLEND);
    if(depth) glEnable(GL_DEPTH_TEST);
    if(cull) glEnable(GL_CULL_FACE);
    return true;
}
static void Background(int width,int height) {
    glViewport(0,0,width,height);glDisable(GL_SCISSOR_TEST);
    if(DrawBackdrop(width,height)) return;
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
    Items.clear();ItemSpacing.clear();
    ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();Background(width,height);
    clay::Capture(width,height,StudioUI::ContentVisible,false,ImGui::GetTime());
    if(AccessMode) {
        custom::touch::Update();StudioUI::Theme theme(menu);
        const auto actions=StudioUI::DrawAccessPanel(AccessKey,sizeof(AccessKey),AccessRemember,AccessPending,AccessError);
        Submissions+=actions.submit;Pastes+=actions.paste;
    } else {
        crosshair::Draw(ImGui::GetBackgroundDrawList(), width, height);
        StudioUI::Draw();
    }
    ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    assert(glGetError()==GL_NO_ERROR);
    assert(GImGui->StyleVarStack.Size==0 && GImGui->ColorStack.Size==0);
}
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
static ImRect PanelItem(const char* label, int page=-1) {
    auto* root=ImGui::FindWindowByName("##shai_panel");assert(root && root->Active);
    const auto seed=page<0?root->ID:root->GetID(page);
    const auto found=Items.find(ImHashStr(label,0,seed));
    assert(found!=Items.end());
    return found->second;
}
static ImRect Control(const char* card, const char* label, const char* widget="##toggle", bool reveal=true) {
    auto* content=Content();
    ImGuiID id=0;
    for(const auto seed:{ImHashStr("##control_columns",0,content->ID),content->ID}) {
        const auto cardId=ImHashStr("##card",0,ImHashStr(card,0,seed));
        const auto labelId=ImHashStr(label,0,cardId);
        const auto candidate=widget?ImHashStr(widget,0,labelId):labelId;
        if(Items.count(candidate)) {id=candidate;break;}
    }
    if(!id) std::fprintf(stderr,"Missing control %s / %s\n",card,label);
    assert(id);
    auto bounds=Items.at(id);
    if(reveal && (bounds.Min.y<content->InnerClipRect.Min.y || bounds.Max.y>content->InnerClipRect.Max.y)) {
        const float delta=bounds.GetCenter().y-content->InnerClipRect.GetCenter().y;
        ImGui::SetScrollY(content,content->Scroll.y+delta);
        const auto display=ImGui::GetIO().DisplaySize;
        Frame(static_cast<int>(display.x),static_cast<int>(display.y));
        Frame(static_cast<int>(display.x),static_cast<int>(display.y));
        bounds=Items.at(id);
    }
    if(reveal) assert(content->InnerClipRect.Overlaps(bounds));
    return bounds;
}
static void InputChecks() {
    StudioUI::ContentVisible=true;StudioUI::CompactPosition=ImVec2(-1,-1);Frame();Frame();
    const int pages[]{6,0,1,2,3,5,4};
    for(const auto page:pages) {
        const auto item=PanelItem("##page",page);
        assert(item.Min.x>=0 && item.Min.y>=0 && item.Max.x<=1280 && item.Max.y<=720);
        Click(item.GetCenter());assert(StudioUI::Page==page);
    }
    StudioUI::Page=0;Frame();Frame();
    const auto moreSettings=Content()->GetID("More overlay settings");
    const auto details=ImHashStr("##card",0,ImHashStr("Player details",0,Content()->ID));
    const auto playerLines=ImHashStr("##toggle",0,ImHashStr("Player lines",0,details));
    assert(!Items.count(playerLines));
    Click(Items.at(moreSettings).GetCenter());
    const bool originalLines=Config.ESPMenu.isPlayerLine;
    Click(Control("Player details","Player lines").GetCenter());
    assert(Config.ESPMenu.isPlayerLine!=originalLines);
    Click(Control("Player details","Player lines").GetCenter());
    assert(Config.ESPMenu.isPlayerLine==originalLines);
    ImGui::SetScrollY(Content(),0);Frame();Frame();
    Click(Items.at(moreSettings).GetCenter());
    assert(!Items.count(playerLines));
    StudioUI::Page=1;Config.ExtraMenu.NoCrouch=false;Config.ExtraMenu.NoSprintFire=false;Frame();Frame();
    const auto movement=Control("Movement","No Crouch");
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
    StudioUI::Page=2;crosshair::enabled=false;Frame();Frame();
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
    const float initialScroll=Content()->Scroll.y;
    Down(start);Move(ImVec2(start.x,start.y-StudioUI::S(80)));TouchUp();
    assert(Config.ExtraMenu.Recoil==recoil);
    const auto* content=Content();
    const float expected=std::min(content->ScrollMax.y,initialScroll+StudioUI::S(80));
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
    Click(PanelItem("##move_header").GetCenter());assert(!GImGui->OpenPopupStack.Size);
    const auto before=StudioUI::CompactPosition;
    start=PanelItem("##move_header").GetCenter();Down(start);Move(ImVec2(start.x+30,start.y+15));TouchUp();
    assert(StudioUI::CompactPosition.x>before.x+20 && StudioUI::CompactPosition.y>before.y+10);
    const auto beforeSidebar=StudioUI::CompactPosition;
    start=PanelItem("##sidebar_grip").GetCenter();Down(start);Move(ImVec2(start.x+24,start.y+12));TouchUp();
    assert(StudioUI::CompactPosition.x>beforeSidebar.x+15 && StudioUI::CompactPosition.y>beforeSidebar.y+7);
    Click(PanelItem("##collapse").GetCenter());assert(!StudioUI::ContentVisible);
    SwipeOpen();
    for(int page=0;page<9;++page) {StudioUI::Page=page;Frame();Frame();}
    StudioUI::Page=1;
    for(const auto layout:{ImVec2(640,360),ImVec2(360,720)}) {
        const int width=static_cast<int>(layout.x),height=static_cast<int>(layout.y);
        Frame(width,height);Frame(width,height);
        const auto* panel=ImGui::FindWindowByName("##shai_panel");assert(panel);
        assert(panel->Pos.x>=0 && panel->Pos.y>=0 && panel->Pos.x+panel->Size.x<=width && panel->Pos.y+panel->Size.y<=height);
        for(const auto page:pages) {
            const auto item=PanelItem("##page",page);
            assert(item.Min.x>=0 && item.Min.y>=0 && item.Max.x<=width && item.Max.y<=height);
            Click(item.GetCenter(),width,height);assert(StudioUI::Page==page);
        }
    }
    StudioUI::Page=1;Frame(360,720);Frame(360,720);
    const auto stackedMovement=Control("Movement","No Crouch","##toggle",false);
    const auto stackedPickup=Control("Pickup","Fast Pickup","##toggle",false);
    assert(std::fabs(stackedPickup.Min.x-stackedMovement.Min.x)<2.f && stackedPickup.Min.y>stackedMovement.Max.y);
    Click(Control("Pickup","Fast Pickup").GetCenter(),360,720);
    assert(!Config.ExtraMenu.FastPickup);
    std::puts("Destination UI: seven sidebar routes at three screen sizes, feature bindings, drag/collapse/swipe restore, tap cancellation, single-rate touch scrolling and slider gestures passed");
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
    crosshair::enabled=false;
    crosshair::appearance = {};
    Frame();Frame();
    Click(Control("Crosshair", "Crosshair").GetCenter());
    assert(crosshair::enabled);
    Click(Control("Crosshair", "Crosshair style", "##value").GetCenter());
    auto* popup = GImGui->OpenPopupStack.Size ? GImGui->OpenPopupStack.back().Window : nullptr;
    assert(popup && popup->Active);
    Click(Items.at(ImHashStr("Cross", 0, popup->GetID(1))).GetCenter());
    assert(crosshair::appearance.shape == crosshair::Shape::Cross);
    auto size = Control("Crosshair", "Crosshair size", "##value");
    auto start = ImVec2(size.Min.x + size.GetWidth() * .2f, size.GetCenter().y);
    Down(start);Move(ImVec2(size.Min.x + size.GetWidth() * .6f, start.y));TouchUp();
    assert(crosshair::appearance.radius > 16);
    Save(output/"crosshair-controls.ppm", 1280, 720);
    Click(Control("Crosshair", "Crosshair adjustments", nullptr).GetCenter());
    auto gap = Control("Crosshair", "Crosshair gap", "##value");
    start = ImVec2(gap.Min.x + gap.GetWidth() * .2f, gap.GetCenter().y);
    Down(start);Move(ImVec2(gap.Min.x + gap.GetWidth() * .8f, start.y));TouchUp();
    assert(crosshair::appearance.gap > 16);
    Click(Control("Crosshair", "Crosshair adjustments", nullptr).GetCenter());
    Click(Control("Crosshair", "Reset crosshair", nullptr).GetCenter());
    assert(crosshair::appearance.shape == crosshair::Shape::Dot &&
        crosshair::appearance.radius == 3 && crosshair::appearance.gap == 3);
    Click(Control("Crosshair", "Crosshair").GetCenter());
    assert(!crosshair::enabled);
    StudioUI::ContentVisible = false;
    Frame();Frame();
    const auto pixels = [] {
        std::vector<unsigned char> result(200 * 200 * 4);
        glReadPixels(540, 260, 200, 200, GL_RGBA, GL_UNSIGNED_BYTE, result.data());
        return result;
    };
    const auto baseline = pixels();
    crosshair::enabled=true;
    std::set<std::uint64_t> signatures;
    for (int shape = 0; shape < 5; ++shape) {
        auto& style = crosshair::appearance;
        style = {};
        style.shape = static_cast<crosshair::Shape>(shape);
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
    crosshair::enabled=false;
    crosshair::appearance = {};
    StudioUI::ContentVisible = true;
    Frame();
    std::puts("Crosshair: enable/disable, style selection, size/gap adjustments, reset and five distinct rendered styles passed");
}

static void MaterialChecks() {
    auto& io=ImGui::GetIO();io.DisplaySize=ImVec2(1280,720);io.DeltaTime=1.f/60.f;
    ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();
    glViewport(0,0,1280,720);glDisable(GL_SCISSOR_TEST);
    glClearColor(.08f,.08f,.08f,1);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);glScissor(640,0,640,720);
    glClearColor(.92f,.92f,.92f,1);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
    clay::Capture(1280,720,true,true,ImGui::GetTime()+4);
    assert(clay::materialValid && clay::sceneValid);
    auto* draw=ImGui::GetBackgroundDrawList();
    clay::Frosted(draw,ImVec2(340,180),ImVec2(940,480),24,.44f);
    const ImVec4 tint(.2f,.18f,.26f,1.f);
    clay::Soft(draw,ImVec2(120,180),ImVec2(260,320),24,tint,1.f);
    clay::Soft(draw,ImVec2(1020,180),ImVec2(1160,320),24,tint,-1.f);
    ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    const auto brightness=[](int x,int y) {
        unsigned char pixel[4]{};glReadPixels(x,719-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        return (pixel[0]+pixel[1]+pixel[2])/3.f;
    };
    const float transmitted=brightness(760,330)-brightness(520,330);
    const float edge=brightness(642,330)-brightness(638,330);
    const float raised=brightness(190,184)-brightness(190,315);
    const float recessed=brightness(1090,184)-brightness(1090,315);
    assert(transmitted>60.f && edge>=0 && edge<transmitted*.8f);
    assert(raised>4.f && recessed<-4.f);
    assert(glGetError()==GL_NO_ERROR);
    std::printf("Native materials: transmitted contrast %.1f, softened edge %.1f, raised bevel %.1f, recessed bevel %.1f passed\n",transmitted,edge,raised,recessed);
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
    Config.ESPMenu.Esp=Config.ESPMenu.Box=Config.ESPMenu.Name=Config.ESPMenu.Distance=true;
    Config.ESPMenu.Vehicles=false;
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
    struct CaptureLayout {int page,width,height;const char* name;};
    const CaptureLayout layouts[]{
        {0,1280,720,"visuals"},{1,1280,720,"movement"},{2,1280,720,"aim"},
        {3,1280,720,"memory"},{4,1280,720,"blueprints"},{5,1280,720,"skins"},
        {6,1280,720,"home"},{7,1280,720,"about"},{8,1280,720,"build"},
        {0,640,360,"landscape"},{0,360,720,"portrait"}
    };
    for(const auto& layout:layouts) {
        StudioUI::Page=layout.page;StudioUI::ContentVisible=true;StudioUI::CompactPosition=ImVec2(-1,-1);
        for(int frame=0;frame<48;++frame) {
            io.DisplaySize=ImVec2(layout.width,layout.height);ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();
            Background(layout.width,layout.height);clay::Capture(layout.width,layout.height,true,false,ImGui::GetTime());
            StudioUI::Draw();ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            assert(glGetError()==GL_NO_ERROR);assert(clay::materialValid);
            assert(GImGui->StyleVarStack.Size==0 && GImGui->ColorStack.Size==0);
        }
        if(layout.page==0 && layout.width==1280) {
            const auto* content=Content();
            assert(content->Scroll.y==0);
            for(const auto* label:{"Names","Distance"}) {
                const auto id=ImHashStr("##toggle",0,ImHashStr(label,0,content->ID));
                auto bounds=Items.at(id);
                const auto spacing=ItemSpacing.at(id);
                bounds.Min.x+=std::floor(spacing.x*.5f);
                bounds.Max.x-=spacing.x-std::floor(spacing.x*.5f);
                bounds.Min.y+=std::floor(spacing.y*.5f);
                bounds.Max.y-=spacing.y-std::floor(spacing.y*.5f);
                const auto clip=content->InnerClipRect;
                assert(bounds.Min.x>=clip.Min.x-1 && bounds.Max.x<=clip.Max.x+1);
                assert(bounds.Min.y>=clip.Min.y-1 && bounds.Max.y<=clip.Max.y+1);
            }
        }
        Save(output/(std::string(layout.name)+".ppm"),layout.width,layout.height);
    }
    StudioUI::Page=1;StudioUI::ContentVisible=true;io.DisplaySize=ImVec2(1280,720);io.DeltaTime=8.f;
    ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();Background(1280,720);clay::Capture(1280,720,true,false,ImGui::GetTime());StudioUI::Draw();ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    Save(output/"video-later.ppm",1280,720);assert(glGetError()==GL_NO_ERROR);
    AccessChecks(output);InputChecks();SwipeChecks(output);CrosshairChecks(output);MultisampleCheck();MaterialChecks();
    ImGui_ImplOpenGL3_Shutdown();ImGui::DestroyContext();eglTerminate(display);
    std::puts("Destination UI: production controls and frosted shader rendered across nine pages and three screen sizes; balanced stacks and GL state passed");
}

#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include "../src/main/jni/Hacks/Feature/EspNames.h"
#include "../src/main/jni/Hacks/Feature/EspHealthBars.h"
#include "../src/main/jni/Trigger/TriggerOverlay.h"
static bool enabled=true;
static int viewportCalls=0;
namespace PhantomTrigger {
Settings GetSettings() noexcept {Settings s;s.showDot=enabled;return s;}
bool GetViewportCenter(float& x,float& y) noexcept {++viewportCalls;x=.87f;y=.94f;return true;}
}
int main() {
    esp_names::Cache cache;esp_snapshot::Pawn state{};state.playerInfo=5;
    int reads=0,measures=0;std::string next="Alpha";
    const auto read=[&](const auto&) {++reads;return next;};
    const auto measure=[&](const auto& s) {++measures;return static_cast<float>(s.size());};
    for(int i=0;i<30;++i) {
        cache.Begin(1,2,i/60.);assert(cache.Get(3,state,read)=="Alpha");assert(cache.Width(3,nullptr,12,measure)==5);
    }
    assert(reads==1 && measures==1);
    next="Beta";cache.Begin(1,2,.51);assert(cache.Get(3,state,read)=="Beta");assert(cache.Width(3,nullptr,12,measure)==4);
    assert(reads==2 && measures==2);
    state.playerInfo=6;cache.Begin(1,2,.52);cache.Get(3,state,read);assert(reads==3);
    cache.Begin(1,2,.53,true);cache.Get(3,state,read);assert(reads==4);
    cache.Begin(1,2,1.2,true);cache.Get(3,state,read);assert(reads==4);
    next=std::string(95,'A')+"\xe4\xb8\x80";cache.Begin(1,2,1.6,true);assert(cache.Get(3,state,read)==std::string(95,'A'));
    cache.Begin(1,2,5,true);assert(cache.Size()==0);
    next="";assert(cache.Get(3,state,read)=="UNKNOWN");
    cache.Begin(9,2,5,true);assert(cache.Size()==0);
    for(std::uintptr_t id=100;id<1500;++id) {cache.Get(id,state,read);assert(cache.Size()<=512);}
    cache.Begin(9,10,5,true);assert(cache.Size()==0);
    cache.Get(3,state,read);cache.Begin(9,10,1,true);assert(cache.Size()==0);
    cache.Get(3,state,read);cache.Clear();assert(cache.Size()==0);

    esp_layout::Box box;
    assert(esp_layout::Bounds({320,180},{320,280},420,box) && box.Visible(640,480));
    assert(box.hi.x-box.lo.x<60 && box.lo.y<180 && box.hi.y>280 && std::fabs(box.Center()-320)<=.5f);
    assert(!esp_layout::Bounds({0,std::numeric_limits<float>::quiet_NaN()},{320,280},420,box));
    assert(!esp_layout::Bounds({0,0},{0,1},420,box));

    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;
    io.Fonts->AddFontDefault();unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    for(const auto size:std::array<ImVec2,3>{{{1280,576},{2340,1080},{576,1280}}}) {
        for(const auto shape:{TriggerDotStyle::Shape::Dot,TriggerDotStyle::Shape::Cross,TriggerDotStyle::Shape::CircleCross}) {
            for(const auto offset:std::array<ImVec2,2>{{{0,0},{17,-13}}}) {
                io.DisplaySize=size;io.DeltaTime=1.f/60;ImGui::NewFrame();
                TriggerDotStyle::appearance={};auto& style=TriggerDotStyle::appearance;
                style.shape=shape;style.offsetX=offset.x;style.offsetY=offset.y;
                auto* draw=ImGui::GetBackgroundDrawList();PhantomTrigger::DrawCrosshair(draw,size.x,size.y);
                assert(!draw->VtxBuffer.empty());
                ImVec2 lo(size.x,size.y),hi(0,0);
                for(const auto& vertex:draw->VtxBuffer) {
                    lo.x=std::min(lo.x,vertex.pos.x);lo.y=std::min(lo.y,vertex.pos.y);
                    hi.x=std::max(hi.x,vertex.pos.x);hi.y=std::max(hi.y,vertex.pos.y);
                }
                assert(std::fabs((lo.x+hi.x)*.5f-size.x*.5f-offset.x)<.01f);
                assert(std::fabs((lo.y+hi.y)*.5f-size.y*.5f-offset.y)<.01f);ImGui::Render();
            }
        }
    }
    assert(viewportCalls==0);
    enabled=false;ImGui::NewFrame();auto* draw=ImGui::GetBackgroundDrawList();
    PhantomTrigger::DrawCrosshair(draw,1280,576);assert(draw->VtxBuffer.empty());ImGui::Render();
    ImGui::DestroyContext();
    std::puts("Overlay tests: bounded owned names, timed reads, width reuse, Unicode boundary, match reset, box proportions and centered crosshair at three display sizes passed");
}

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>
#include <sys/mman.h>
#define __fastcall
#include "../src/main/jni/ImGui/imgui.h"
#include "../src/main/jni/IL2CppSDKGenerator/BasicStructs/Vector2.h"
#include "../src/main/jni/IL2CppSDKGenerator/BasicStructs/Vector3.hpp"
#include "../src/main/jni/IL2CppSDKGenerator/BasicStructs/Quaternion.h"
#include "../src/main/jni/Hacks/Feature/Init_Hacks.h"
#include "../src/main/jni/Hacks/StructGame/Defines.h"
#include "../src/main/jni/Hacks/StructGame/StructSDK.h"
#include "../src/main/jni/Security/Access.h"
#include "license_gate_stub.h"
#include "../src/main/jni/Hacks/Feature/DrawESP.h"

static int shots=0,instantCalls=0,projectileCalls=0,aimCalls=0,projections=0;
namespace PhantomTrigger {void NotifyNativeShot(std::uintptr_t) noexcept {++shots;}}
using Address=std::uintptr_t;
template<std::size_t Size> using Block=std::array<unsigned char,Size>;
template<class T,std::size_t Size> static void Put(Block<Size>& block,std::size_t offset,T value) {
    assert(offset+sizeof(value)<=Size);std::memcpy(block.data()+offset,&value,sizeof(value));
}
template<class T> static Address At(T& value) {return reinterpret_cast<Address>(&value);}
static Address currentMatch=0,currentPawn=0,currentCamera=0;
static Address currentBrPawn=0;
static Address Match() {return currentMatch;}
static Address Local() {return currentPawn;}
static Address CameraObject() {return currentCamera;}
static Address BrPawn(void*,const void*) {return currentBrPawn;}
static int Width() {return 640;}
static int Height() {return 480;}
static Vector3 Position(Transform* object) {
    Vector3 value{};assert(managed_read::Read(reinterpret_cast<Address>(object),0x18,value));return value;
}
static Vector3 Project(Camera*,Vector3 value) {++projections;return value;}
static Transform* CameraTransform(Component* object) {
    Address value=0;assert(managed_read::Read(reinterpret_cast<Address>(object),0x18,value));return reinterpret_cast<Transform*>(value);
}
static void Rotate(Address,Quaternion) {++aimCalls;}
static void Instant(Address,Vector3,Vector3,bool) {++instantCalls;}
static void Projectile(void*,Vector3,Vector3,void*,int,int,bool,Vector3) {++projectileCalls;}
struct Library {
    static constexpr std::size_t size=0xA400000;
    unsigned char* memory=static_cast<unsigned char*>(mmap(nullptr,size,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
    Library() {assert(memory!=MAP_FAILED);m_unity=reinterpret_cast<Address>(memory);}
    ~Library() {munmap(memory,size);}
    template<class T> void Bind(Address offset,T function) {
        const auto pointer=reinterpret_cast<Address>(function);auto* code=memory+offset;
#if defined(__x86_64__)
        const unsigned char prefix[]{0x48,0xb8},suffix[]{0xff,0xe0};
        std::memcpy(code,prefix,2);std::memcpy(code+2,&pointer,8);std::memcpy(code+10,suffix,2);
#elif defined(__aarch64__)
        const std::uint32_t instructions[]{0x58000050,0xd61f0200};
        std::memcpy(code,instructions,8);std::memcpy(code+8,&pointer,8);
#else
#error Unsupported native test architecture
#endif
        __builtin___clear_cache(reinterpret_cast<char*>(code),reinterpret_cast<char*>(code+16));
    }
};
static int Frame(float density=420) {
    auto& io=ImGui::GetIO();io.DisplaySize=ImVec2(640,480);io.DeltaTime=1.f/60;
    ImGui::NewFrame();DrawESP(ImGui::GetBackgroundDrawList(),640,480,density);ImGui::Render();
    const auto* data=ImGui::GetDrawData();
    for(int i=0;i<data->CmdListsCount;++i) {
        const auto* list=data->CmdLists[i];
        assert(list->VtxBuffer.Size<65536);
        for(const auto& vertex:list->VtxBuffer) assert(std::isfinite(vertex.pos.x) && std::isfinite(vertex.pos.y));
    }
    return data->TotalVtxCount;
}
int main() {
    Library library;
    library.Bind(0x801191C,Match);library.Bind(0x8012814,Local);library.Bind(0x52D5CDC,CameraObject);
    library.Bind(0x8016060,BrPawn);
    library.Bind(0x532DF40,Position);library.Bind(0x52D5820,Project);library.Bind(0x530005C,Width);library.Bind(0x53000C0,Height);
    library.Bind(0xA37B3A0,CameraTransform);library.Bind(0x5386048,Rotate);
    Block<0x200> match{};
    Block<0x680> info{};
    Block<0x638> local{},enemy{};
    Block<0x30> mesh{},head{},camera{};
    Block<0x20> list{};
    Block<0x20+512*sizeof(Address)> items{};
    Block<0x900> nickname{};
    Put(local,0x78,At(info));Put(local,0x550,std::uint8_t{1});Put(local,0x630,At(mesh));
    Put(enemy,0x78,At(info));Put(enemy,0x550,std::uint8_t{1});Put(enemy,0x630,At(mesh));Put(enemy,0x310,At(head));Put(enemy,0x5c8,At(info));
    Put(info,0x34,100.f);Put(info,0x38,100.f);Put(info,0x78,std::uint32_t{3});Put(info,0x170,At(nickname));
    const std::u16string name=u"Long player nickname \U0001F680";
    Put(nickname,0x10,static_cast<std::int32_t>(name.size()));std::memcpy(nickname.data()+0x14,name.data(),name.size()*2);
    Put(mesh,0x10,Address{1});Put(mesh,0x18,Vector3{320,200,100});Put(head,0x10,Address{1});Put(head,0x18,Vector3{320,300,100});
    Put(camera,0x10,Address{1});Put(camera,0x18,At(mesh));
    Put(match,0x178,At(list));Put(list,0x10,At(items));Put(list,0x18,std::int32_t{1});Put(items,0x18,std::uint64_t{100});
    for(std::size_t i=0;i<100;++i) Put(items,0x20+i*sizeof(Address),At(enemy));
    currentMatch=At(match);currentPawn=At(local);currentCamera=At(camera);
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;
    io.Fonts->AddFontDefault();unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    float color[]{1,1,1,1};
    Config.sColorsESPPLAYER={color,color,color,color,color};Config.sColorsESPBOT={color,color,color,color,color};
    Config.sColorsESPOTHERS.PovOTHERS=color;Config.ESPMenu.Esp=true;Config.ESPMenu.Count=true;
    Config.Aim.By=EAim::Crosshair;Config.Aim.size=50;
    const int single=Frame();assert(single>0 && totalEnemies==1 && projections==0);
    Put(list,0x18,std::int32_t{100});const int crowd=Frame();assert(crowd-single<128 && totalEnemies==100 && projections==0);
    Config.ESPMenu.isPlayerLine=Config.ESPMenu.Box=Config.ESPMenu.Health=Config.ESPMenu.Name=Config.ESPMenu.Distance=true;
    assert(Frame()>crowd);Frame(std::numeric_limits<float>::quiet_NaN());
    const auto originalNickname=nickname;
    const std::u16string longName(1024,u'\u4e00');
    Put(nickname,0x10,std::int32_t{1024});std::memcpy(nickname.data()+0x14,longName.data(),longName.size()*2);
    Put(items,0x18,std::uint64_t{512});Put(list,0x18,std::int32_t{512});
    for(std::size_t i=100;i<512;++i) Put(items,0x20+i*sizeof(Address),At(enemy));
    assert(Frame()>0 && totalEnemies==512);
    nickname=originalNickname;Put(list,0x18,std::int32_t{100});
    Put(info,0x38,0.f);Frame();assert(!totalEnemies);Put(info,0x38,100.f);
    Put(items,0x20,Address{1});Frame();assert(totalEnemies==99);Put(items,0x20,At(enemy));
    Put(head,0x10,Address{0});Frame();Put(head,0x10,Address{1});
    Put(head,0x18,Vector3{std::numeric_limits<float>::quiet_NaN(),0,1});Frame();Put(head,0x18,Vector3{320,300,100});
    for(int round=0;round<100;++round) {
        currentMatch=0;assert(!Frame() && !totalEnemies);
        currentMatch=At(match);assert(Frame()>0 && totalEnemies==100);
    }
    const auto savedEsp=Config.ESPMenu;
    const auto savedAimBy=Config.Aim.By;
    Config.ESPMenu={};Config.ESPMenu.Esp=Config.ESPMenu.Health=true;Config.Aim.By=EAim::Distance;
    Put(list,0x18,std::int32_t{1});Put(info,0x34,50.f);Put(info,0x608,std::int32_t{100});Put(info,0x60C,std::int32_t{150});
    const auto coloredVertices=[](ImU32 color) {
        std::vector<ImVec2> result;const auto* data=ImGui::GetDrawData();
        for(int i=0;i<data->CmdListsCount;++i) for(const auto& vertex:data->CmdLists[i]->VtxBuffer)
            if(vertex.col==color) result.push_back(vertex.pos);
        return result;
    };
    Frame();assert(coloredVertices(esp_health::armorColor).empty());
    const auto hp=coloredVertices(IM_COL32(255,255,0,235));assert(hp.size()>=4);
    float minX=640,maxX=0,minY=480,maxY=0;
    for(const auto& point:hp) {minX=std::min(minX,point.x);maxX=std::max(maxX,point.x);minY=std::min(minY,point.y);maxY=std::max(maxY,point.y);}
    esp_layout::Box box;assert(esp_layout::Bounds({320,180},{320,280},420,box));
    const float gap=box.lo.x-maxX;assert(gap>=4 && gap<=8 && maxX-minX<=6 && maxY-minY>40);
    currentBrPawn=currentPawn;Frame();assert(coloredVertices(esp_health::armorColor).size()>=4);
    currentBrPawn=0;Frame();assert(coloredVertices(esp_health::armorColor).empty());
    currentBrPawn=currentPawn;Put(info,0x60C,std::int32_t{0});Frame();assert(coloredVertices(esp_health::armorColor).empty());
    currentBrPawn=0;Config.ESPMenu=savedEsp;Config.Aim.By=savedAimBy;Put(list,0x18,std::int32_t{100});Put(info,0x34,100.f);
    Config.ESPMenu.Alert=true;Put(head,0x18,Vector3{-40,300,100});Frame();
    const auto alerts=coloredVertices(IM_COL32(255,160,48,220));assert(!alerts.empty());
    for(const auto& point:alerts) assert(point.x>=0 && point.x<=640 && point.y>=0 && point.y<=480);
    Put(head,0x18,Vector3{320,300,100});Config.ESPMenu=savedEsp;
    oWeaponFireComponent_Instant_CreateBulletLine=Instant;oCreateBulletProjectile=Projectile;
    Config.Aim.AimSilent=true;Config.Aim.By=EAim::Distance;Config.Aim.Trigger=EAimTrigger::None;
    Put(enemy,0x310,Address{1});
    WeaponFireComponent_Instant_CreateBulletLine(1,{},{},false);CreateBulletProjectile(nullptr,{},{},nullptr,0,0,false,{});
    assert(instantCalls==1 && projectileCalls==1 && shots==2);
    Put(enemy,0x310,At(head));Config.Aim.Aimbot360=true;AimBot_Func();assert(aimCalls==1);
    currentMatch=0;AimBot_Func();assert(aimCalls==1);
    license_test::allowed=false;assert(!Frame());
    ImGui::DestroyContext();
    std::puts("ESP renderer: side health, MP armor suppression, BR armor, mode transitions, 100-player drawing, 512-entry/long-name vertex limits, finite vertices, 100 match transitions and aim-hook passthrough passed");
}

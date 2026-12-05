#include "RecoveryTiming.h"
#include "../../Runtime/ManagedRead.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iterator>
#include <limits>
#include <mutex>

namespace recovery_timing {
namespace {
using Method=const void*;
using Timer=float(*)(Address,Method);
using ComponentTimer=float(*)(Address,Address,Address,Method);
using TotalTimer=float(*)(Address,int,Method);
using Save=void(*)(Address,std::uint32_t,float,std::uint8_t,Method);
using PhantomTrigger::NativeProfileDetail::CodeCheck;
constexpr CodeCheck profile[]{
    {"BR save timing differs",0x5B7606C,{0xff,0x43,0x01,0xd1,0xe8,0x0b,0x00,0xfd,0xfe,0x0f,0x00,0xf9,0xf8,0x5f,0x02,0xa9}},
    {"MP save timing differs",0xBEF770C,{0xe8,0x0f,0x1d,0xfc,0xfe,0x07,0x00,0xf9,0xf6,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9}},
    {"Battle team save timing differs",0xA428254,{0xe8,0x0f,0x1d,0xfc,0xfe,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9,0xf5,0x03,0x00,0xaa}},
    {"Medicine use duration differs",0x6DA5B1C,{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x14,0x38,0x04,0xb0,0xf3,0x03,0x00,0xaa}},
    {"Medicine animation duration differs",0x6DA5C68,{0xe8,0x0f,0x1e,0xfc,0xfe,0x07,0x00,0xf9,0xf4,0x4f,0x01,0xa9,0x14,0x38,0x04,0xb0}},
    {"MP medicine duration differs",0x8468B08,{0xfe,0x0f,0x1d,0xf8,0xf6,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9,0x56,0x82,0x03,0xb0}},
    {"Armor plate action duration differs",0x6D9B378,{0xff,0xc3,0x00,0xd1,0xe8,0x0b,0x00,0xfd,0xfe,0x0f,0x00,0xf9,0xf4,0x4f,0x02,0xa9}},
    {"Vest action duration differs",0x6D9B4F4,{0xff,0xc3,0x00,0xd1,0xe8,0x0b,0x00,0xfd,0xfe,0x0f,0x00,0xf9,0xf4,0x4f,0x02,0xa9}},
    {"Vest total duration differs",0x6DA5868,{0xe8,0x0f,0x1d,0xfc,0xfe,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9,0xf3,0x03,0x00,0xaa}},
    {"Recovery match lookup differs",0x801191C,{0xfe,0x4f,0xbf,0xa9,0xf3,0xa4,0x03,0xd0,0x68,0x5e,0x4f,0x39,0xe8,0x00,0x00,0x37}},
    {"Recovery local pawn lookup differs",0x8012814,{0xfe,0x4f,0xbf,0xa9,0xf3,0xa4,0x03,0xb0,0x68,0xca,0x50,0x39,0xe8,0x00,0x00,0x37}}
};
std::mutex installationMutex;
Queries queries{};
Address verifiedBase=0;
std::array<bool,9> installed{};
Save originalBrSave=nullptr,originalMpSave=nullptr,originalBtSave=nullptr;
Timer originalUse=nullptr,originalAnimation=nullptr,originalPlateAction=nullptr,originalVestAction=nullptr;
ComponentTimer originalComponentUse=nullptr;
TotalTimer originalVestTotal=nullptr;

Address NativeMatch() {return reinterpret_cast<Address(*)(void*,Method)>(verifiedBase+0x801191C)(nullptr,nullptr);}
Address NativePawn() {return reinterpret_cast<Address(*)(void*,Method)>(verifiedBase+0x8012814)(nullptr,nullptr);}
template<class T> T Field(Address object,std::size_t offset) noexcept {
    T value{};managed_read::Read(object,offset,value);return value;
}
template<class T> bool Write(Address object,std::size_t offset,const T& value) noexcept {
    return object && offset<=std::numeric_limits<Address>::max()-object &&
        managed_read::Copy(reinterpret_cast<Address>(&value),reinterpret_cast<void*>(object+offset),sizeof(value));
}
bool Enabled(std::uint32_t flag) noexcept {
    return available.load(std::memory_order_acquire) && (requested.load(std::memory_order_acquire)&flag) &&
        license::Allows(license::Capability::Features);
}
bool LocalPawn(Address pawn) {
    return pawn && queries.match && queries.pawn && queries.match() && queries.pawn()==pawn && Field<unsigned char>(pawn,0x550)==1;
}
bool LocalItem(Address object) {return object && LocalPawn(Field<Address>(object,0x50));}
std::uint32_t Kind(Address object) {
    const auto type=Field<Address>(object,0);
    const auto name=Field<Address>(type,0x10);
    std::array<char,64> text{};
    if(!managed_read::Copy(name,text.data(),text.size()) || std::find(text.begin(),text.end(),'\0')==text.end()) return 0;
    const char* medicine[]{"BRUseMedicineItem","BRUseMedicineGeneralItem","BRUseItemMilk"};
    const char* armor[]{"BRUseItemArmorPlate","BRUseItemWarZoneVest","BRUseItemVest","BRUseItemVestAdd",
        "BRUseItemVestFull","BRUseItemVestSuper","BRUseItemItemVestAddTower"};
    for(const auto* value:medicine) if(std::strcmp(text.data(),value)==0) return medicineFlag;
    for(const auto* value:armor) if(std::strcmp(text.data(),value)==0) return armorFlag;
    return std::strcmp(text.data(),"BRUseItemSaveSelf")==0?reviveFlag:0;
}
bool ActiveItem(Address object) {
    if(!available.load(std::memory_order_acquire) || !Requested() || !license::Allows(license::Capability::Features)) return false;
    const auto kind=Kind(object);
    return kind && (requested.load(std::memory_order_acquire)&kind) && LocalItem(object);
}
float Shorten(float value,float maximum) noexcept {
    return std::isfinite(value) && value>0?std::min(value,maximum):value;
}
void BeginSave(Address pawn,std::uint32_t target,float remaining,std::uint8_t source,Method method,Save original) {
    if(Enabled(reviveFlag) && LocalPawn(pawn) && std::isfinite(remaining) && remaining>=0)
        remaining=remaining==0?fastSeconds:Shorten(remaining,fastSeconds);
    if(original) original(pawn,target,remaining,source,method);
}
void BrSave(Address pawn,std::uint32_t target,float remaining,std::uint8_t source,Method method) {
    BeginSave(pawn,target,remaining,source,method,originalBrSave);
}
void MpSave(Address pawn,std::uint32_t target,float remaining,std::uint8_t source,Method method) {
    BeginSave(pawn,target,remaining,source,method,originalMpSave);
}
void BtSave(Address pawn,std::uint32_t target,float remaining,std::uint8_t source,Method method) {
    BeginSave(pawn,target,remaining,source,method,originalBtSave);
}
float UseTime(Address object,Method method) {
    const float value=originalUse?originalUse(object,method):0;
    return ActiveItem(object)?Shorten(value,fastMilliseconds):value;
}
float AnimationTime(Address object,Method method) {
    const float value=originalAnimation?originalAnimation(object,method):0;
    if(!ActiveItem(object)) return value;
    const float shortened=Shorten(value,fastSeconds);
    if(shortened!=value && !Write(object,0x30,shortened)) return value;
    return shortened;
}
float ComponentUseTime(Address object,Address config,Address info,Method method) {
    const float value=originalComponentUse?originalComponentUse(object,config,info,method):0;
    const auto pawn=Field<Address>(object,0x20);
    return Enabled(medicineFlag) && info && LocalPawn(pawn) && Field<Address>(pawn,0x5C8)==info?
        Shorten(value,fastMilliseconds):value;
}
float PlateAction(Address object,Method method) {
    const float value=originalPlateAction?originalPlateAction(object,method):0;
    return Enabled(armorFlag) && LocalItem(object)?Shorten(value,fastSeconds):value;
}
float VestAction(Address object,Method method) {
    const float value=originalVestAction?originalVestAction(object,method):0;
    return Enabled(armorFlag) && LocalItem(object)?Shorten(value,fastSeconds):value;
}
float VestTotal(Address object,int count,Method method) {
    const float value=originalVestTotal?originalVestTotal(object,count,method):0;
    if(!Enabled(armorFlag) || !LocalItem(object) || count<1 || count>4096 || !std::isfinite(value) || value<=0) return value;
    std::array<float,3> phases{};
    float previousTime=0;
    if(!managed_read::Read(object,0x78,phases) || !managed_read::Read(object,0x30,previousTime)) return value;
    for(auto& phase:phases) {
        if(!std::isfinite(phase) || phase<0) return value;
        phase=Shorten(phase,fastSeconds);
    }
    const float total=phases[0]+phases[1]*count+phases[2];
    if(!Write(object,0x30,total)) return value;
    if(!Write(object,0x78,phases)) {Write(object,0x30,previousTime);return value;}
    return total;
}
}
void Configure(Queries value) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(!available.load(std::memory_order_acquire)) queries=value;
}
bool Install(Address base) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(!base || (verifiedBase && verifiedBase!=base)) return false;
    if(available.load(std::memory_order_acquire)) return true;
    if(!Requested()) return false;
    if(!verifiedBase) {
        const char* reason=nullptr;
        if(!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,profile,std::size(profile),reason)) return false;
        verifiedBase=base;
        if(!queries.match) queries.match=NativeMatch;
        if(!queries.pawn) queries.pawn=NativePawn;
    }
    const auto hook=[&](std::size_t index,void* replacement,auto& original) {
        if(installed[index]) return;
        installed[index]=DobbyHook(reinterpret_cast<void*>(base+profile[index].rva),replacement,
            reinterpret_cast<void**>(&original))==0 && original;
    };
    hook(0,reinterpret_cast<void*>(BrSave),originalBrSave);
    hook(1,reinterpret_cast<void*>(MpSave),originalMpSave);
    hook(2,reinterpret_cast<void*>(BtSave),originalBtSave);
    hook(3,reinterpret_cast<void*>(UseTime),originalUse);
    hook(4,reinterpret_cast<void*>(AnimationTime),originalAnimation);
    hook(5,reinterpret_cast<void*>(ComponentUseTime),originalComponentUse);
    hook(6,reinterpret_cast<void*>(PlateAction),originalPlateAction);
    hook(7,reinterpret_cast<void*>(VestAction),originalVestAction);
    hook(8,reinterpret_cast<void*>(VestTotal),originalVestTotal);
    const bool ready=std::all_of(installed.begin(),installed.end(),[](bool value) {return value;});
    available.store(ready,std::memory_order_release);return ready;
}
}

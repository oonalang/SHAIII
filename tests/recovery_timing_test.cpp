#include "../src/main/jni/System/Hooks/RecoveryTiming.h"
#include "../src/main/jni/Runtime/ManagedRead.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <unordered_map>

using Address=std::uintptr_t;
using Method=const void*;
template<std::size_t Size> using Block=std::array<unsigned char,Size>;
template<class T,std::size_t Size> static void Put(Block<Size>& block,std::size_t offset,T value) {
    assert(offset+sizeof(value)<=Size);std::memcpy(block.data()+offset,&value,sizeof(value));
}
template<class T> static Address At(T& value) {return reinterpret_cast<Address>(&value);}
template<class T> static T Get(Address object,std::size_t offset) {
    T value{};assert(managed_read::Read(object,offset,value));return value;
}
static Address currentMatch=1,currentPawn=0;
static Address Match() {return currentMatch;}
static Address Pawn() {return currentPawn;}
static constexpr Address base=0x100000;
static std::unordered_map<Address,void*> replacements;
static Address failed=0x6DA5B1C;
static bool compatible=false;
static int installs=0,profileChecks=0,calls=0;
static Address seenObject=0,seenConfig=0,seenInfo=0;
static Method seenMethod=nullptr;
static std::uint32_t seenTarget=0;
static std::uint8_t seenSource=0;
static float seenRemaining=0,timerValue=2500,actionValue=3;
static void SaveOriginal(Address object,std::uint32_t target,float remaining,std::uint8_t source,Method method) {
    ++calls;seenObject=object;seenTarget=target;seenRemaining=remaining;seenSource=source;seenMethod=method;
}
static float TimerOriginal(Address object,Method method) {
    ++calls;seenObject=object;seenMethod=method;return timerValue;
}
static float ActionOriginal(Address object,Method method) {
    ++calls;seenObject=object;seenMethod=method;return actionValue;
}
static float ComponentOriginal(Address object,Address config,Address info,Method method) {
    ++calls;seenObject=object;seenConfig=config;seenInfo=info;seenMethod=method;return timerValue;
}
static float TotalOriginal(Address object,int count,Method method) {
    ++calls;seenObject=object;seenMethod=method;
    const std::array<float,3> phases{1,2,1};const float total=2.f+2.f*count;
    assert(managed_read::Copy(At(phases),reinterpret_cast<void*>(object+0x78),sizeof(phases)));
    assert(managed_read::Copy(At(total),reinterpret_cast<void*>(object+0x30),sizeof(total)));
    return total;
}
extern "C" int DobbyHook(void* address,void* replacement,void** original) {
    ++installs;const Address rva=reinterpret_cast<Address>(address)-base;
    replacements[rva]=replacement;
    if(rva==0x5B7606C || rva==0xBEF770C || rva==0xA428254) *original=reinterpret_cast<void*>(SaveOriginal);
    else if(rva==0x8468B08) *original=reinterpret_cast<void*>(ComponentOriginal);
    else if(rva==0x6DA5868) *original=reinterpret_cast<void*>(TotalOriginal);
    else if(rva==0x6DA5B1C) *original=reinterpret_cast<void*>(TimerOriginal);
    else *original=reinterpret_cast<void*>(ActionOriginal);
    return rva==failed?-1:0;
}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateEntrypoints(std::uintptr_t,const CodeCheck* checks,std::size_t count,const char*&) noexcept {
    ++profileChecks;assert(checks && count==11);
    for(std::size_t i=0;i<9;++i) assert(checks[i].rva!=0xA0C6944 && checks[i].rva!=0xA0BB1EC);
    return compatible;
}
}
template<class T> static T Hook(Address rva) {return reinterpret_cast<T>(replacements.at(rva));}
int main() {
    using namespace recovery_timing;
    using Save=void(*)(Address,std::uint32_t,float,std::uint8_t,Method);
    using Timer=float(*)(Address,Method);
    using Component=float(*)(Address,Address,Address,Method);
    using Total=float(*)(Address,int,Method);
    Block<0x640> local{},remote{};
    Block<0x680> info{};
    Block<0x100> item{},config{},component{};
    Block<0x20> type{};
    std::array<char,64> name{};
    const auto kind=[&](const char* value) {name.fill(0);std::strncpy(name.data(),value,name.size()-1);};
    currentPawn=At(local);Put(local,0x550,std::uint8_t{1});Put(remote,0x550,std::uint8_t{1});Put(local,0x5C8,At(info));
    Put(type,0x10,At(name));Put(item,0,At(type));Put(item,0x50,currentPawn);Put(item,0x68,At(config));Put(component,0x20,currentPawn);
    Put(component,0x28,std::uint8_t{1});
    kind("BRUseMedicineGeneralItem");const auto configBefore=config;
    Configure({Match,Pawn});
    assert(!Install(base) && installs==0 && profileChecks==0);
    Publish(true,true,true);
    assert(Read().revive && Read().medicine && Read().armor);
    assert(!Install(base) && installs==0 && profileChecks==1);
    compatible=true;
    assert(!Install(base) && installs==9 && !available.load());
    int metadata=0;
    const auto use=Hook<Timer>(0x6DA5B1C);
    assert(use(At(item),&metadata)==timerValue);
    failed=0;assert(Install(base) && installs==10 && available.load());
    assert(Install(base) && installs==10 && !Install(base+1));
    for(const auto rva:{Address{0x5B7606C},Address{0xBEF770C},Address{0xA428254}}) {
        const auto save=Hook<Save>(rva);const int before=calls;
        save(currentPawn,42,0,7,&metadata);
        assert(calls==before+1 && seenRemaining==fastSeconds && seenTarget==42 && seenSource==7 && seenMethod==&metadata);
        save(currentPawn,42,5,7,&metadata);assert(seenRemaining==fastSeconds);
        save(currentPawn,42,.01f,7,&metadata);assert(seenRemaining==.01f);
        save(At(remote),42,5,7,&metadata);assert(seenRemaining==5);
        save(currentPawn,42,-1,7,&metadata);assert(seenRemaining==-1);
        save(currentPawn,42,std::numeric_limits<float>::quiet_NaN(),7,&metadata);assert(std::isnan(seenRemaining));
    }
    assert(use(At(item),&metadata)==fastMilliseconds && seenMethod==&metadata);
    const auto animation=Hook<Timer>(0x6DA5C68);
    assert(animation(At(item),&metadata)==fastSeconds && Get<float>(At(item),0x30)==fastSeconds);
    Publish(false,true,false);kind("BRUseItemArmorPlate");
    assert(use(At(item),&metadata)==timerValue);
    Publish(false,false,true);assert(use(At(item),&metadata)==fastMilliseconds);
    kind("BRUseMedicineGeneralItem");assert(use(At(item),&metadata)==timerValue);
    kind("BRUseItemDMZSearch");Publish(true,true,true);assert(use(At(item),&metadata)==timerValue);
    kind("BRUseItemSaveSelf");Publish(false,true,true);assert(use(At(item),&metadata)==timerValue);
    Publish(true,false,false);assert(use(At(item),&metadata)==fastMilliseconds);
    kind("BRUseMedicineGeneralItem");Publish(true,true,true);
    Put(item,0x50,At(remote));assert(use(At(item),&metadata)==timerValue);Put(item,0x50,currentPawn);
    currentMatch=0;assert(use(At(item),&metadata)==timerValue);currentMatch=1;
    Put(local,0x550,std::uint8_t{0});assert(use(At(item),&metadata)==timerValue);Put(local,0x550,std::uint8_t{1});
    timerValue=10;assert(use(At(item),&metadata)==10);
    timerValue=0;assert(use(At(item),&metadata)==0);
    timerValue=std::numeric_limits<float>::quiet_NaN();assert(std::isnan(use(At(item),&metadata)));
    timerValue=2500;
    const auto mp=Hook<Component>(0x8468B08);
    assert(mp(At(component),At(config),At(info),&metadata)==fastMilliseconds && seenConfig==At(config) && seenInfo==At(info) && seenMethod==&metadata);
    assert(mp(At(component),At(config),1,&metadata)==timerValue);
    kind("BRUseItemArmorPlate");
    const auto plate=Hook<Timer>(0x6D9B378),vest=Hook<Timer>(0x6D9B4F4);
    assert(plate(At(item),&metadata)==fastSeconds && vest(At(item),&metadata)==fastSeconds);
    const auto total=Hook<Total>(0x6DA5868);
    assert(std::fabs(total(At(item),3,&metadata)-5*fastSeconds)<.0001f);
    const auto phases=Get<std::array<float,3>>(At(item),0x78);
    for(float phase:phases) assert(phase==fastSeconds);
    assert(std::fabs(Get<float>(At(item),0x30)-5*fastSeconds)<.0001f);
    assert(config==configBefore);
    Publish(true,true,false);assert(total(At(item),3,&metadata)==8 && plate(At(item),&metadata)==actionValue);
    Publish(true,true,true);license_test::allowed=false;
    assert(use(At(item),&metadata)==timerValue && plate(At(item),&metadata)==actionValue);
    assert(mp(At(component),At(config),At(info),&metadata)==timerValue);
    Hook<Save>(0x5B7606C)(currentPawn,42,0,7,&metadata);assert(seenRemaining==0);
    license_test::allowed=true;Publish(false,false,false);
    assert(use(At(item),&metadata)==timerValue && !Requested());
    std::puts("Recovery timing: local ownership, float milliseconds/seconds, independent toggles, armor phases, save metadata, match changes, invalid durations, profile rejection, partial retry and authorization passed");
}

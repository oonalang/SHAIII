#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"

namespace frame_rate {
inline constexpr int unlockedCeiling=99999;
inline constexpr int presentationRequest=360;
inline constexpr std::uint64_t rateMask=(1ull<<17)-1;
struct Options {
    bool unlock=false,custom=false,ultra=false;
    int regular=60,high=240;
    bool Active() const {return unlock||custom||ultra;}
    int Target() const {return ultra?high:custom?regular:unlockedCeiling;}
    int ForLevel(int original,int level) const {return original>0?(ultra&&level>=5?high:custom?regular:original):original;}
};
inline int Fps(float value,int fallback,int minimum=30) {
    return std::isfinite(value)&&value>=minimum?static_cast<int>(std::clamp(std::round(value),float(minimum),float(unlockedCeiling))):fallback;
}
inline Options Normalize(bool unlock,bool custom,float regular,bool ultra,float high) {
    return {unlock,custom,ultra,Fps(regular,60),Fps(high,240)};
}
inline Options Configured(bool custom,float regular,bool ultra,float high) {
    return Normalize(true,custom,regular,ultra,high);
}
inline Options MaximumOptions(bool enabled) {
    return Normalize(enabled,enabled,unlockedCeiling,enabled,unlockedCeiling);
}
inline std::atomic<std::uint64_t> settings{(60ull<<3)|(120ull<<20)};
inline std::atomic<int> reportedDisplayMaximum{0};
inline std::atomic<bool> displayKnown{false};
inline std::atomic<float> measuredSwapFps{0};
inline std::atomic<bool> available{false};
inline void Publish(Options value) {
    value=Normalize(value.unlock,value.custom,value.regular,value.ultra,value.high);
    settings.store((value.unlock?1ull:0ull)|(value.custom?2ull:0ull)|(value.ultra?4ull:0ull)|
        (std::uint64_t(value.regular)<<3)|(std::uint64_t(value.high)<<20));
}
inline Options Read() {
    const auto value=settings.load();
    return Normalize(value&1,value&2,(value>>3)&rateMask,value&4,(value>>20)&rateMask);
}
class DeviceState {
    void* instance_=nullptr;
    std::array<unsigned char,20> original_{};
    bool changed_=false;
public:
    void Reset(void* instance) {if(instance==instance_) {instance_=nullptr;changed_=false;}}
    void Apply(void* instance,const Options& options) {
        if(!instance) return;
        auto* data=static_cast<unsigned char*>(instance)+0x40;
        if(instance_!=instance) {instance_=instance;std::memcpy(original_.data(),data,original_.size());changed_=false;}
        if(options.Active()) {
            int mp=0,br=0;std::memcpy(&mp,original_.data()+4,4);std::memcpy(&br,original_.data()+8,4);
            const int limit=options.Target();
            mp=std::max(mp,limit);br=std::max(br,limit);
            data[0]=data[12]=1;std::memcpy(data+4,&mp,4);std::memcpy(data+8,&br,4);changed_=true;
        } else if(changed_) {std::memcpy(data,original_.data(),original_.size());changed_=false;}
    }
};
struct Target {std::uintptr_t rva;const char* member;std::array<unsigned char,16> bytes;};
inline constexpr std::array<Target,6> profile{{
    {0xAFAAEF8,"GetMaxSupportedFrameRateLevel(int)",{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0xf4,0x03,0x00,0xaa,0xe0,0x3b,0x84,0x52}},
    {0xAFAC1C4,"GetMaxSupportedFrameRateLevelForDevice()",{0xfe,0x4f,0xbf,0xa9,0xf3,0x03,0x00,0xaa,0x00,0x3c,0x84,0x52,0x20,0x00,0xa0,0x72}},
    {0xAFAC128,"GetMaxFrameRateLevel(int)",{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0xf3,0x03,0x00,0xaa,0xe0,0x3d,0x84,0x52}},
    {0xAFAC238,"GetUltraFrameValue(int)",{0xfe,0x57,0xbe,0xa9,0xf4,0x4f,0x01,0xa9,0xd5,0x28,0x02,0xf0,0xf3,0x03,0x01,0x2a}},
    {0xAFAC73C,"GetFrameRateValue(int,int)",{0xff,0x03,0x01,0xd1,0xfe,0x0b,0x00,0xf9,0xf6,0x57,0x02,0xa9,0xf4,0x4f,0x03,0xa9}},
    {0xAFAB394,"SetUltraFrameRateDeviceInfo(bool,int,int,int,bool)",{0xff,0x43,0x02,0xd1,0xfd,0x7b,0x03,0xa9,0xfc,0x6f,0x04,0xa9,0xfa,0x67,0x05,0xa9}},
}};
inline bool Matches(const Target& target,const unsigned char* data,std::size_t size) {
    return data&&size>=target.bytes.size()&&std::memcmp(data,target.bytes.data(),target.bytes.size())==0;
}
#ifdef __ANDROID__
}
#include <link.h>
namespace frame_rate {
inline DeviceState device;
inline std::mutex installationMutex;
inline std::uintptr_t verifiedBase=0;
inline std::array<bool,7> installed{};
inline int (*applicationGet)(void*,const void*)=nullptr;
inline void (*originalApplicationSet)(void*,int,const void*)=nullptr;
inline std::atomic<int> gameRequested{60};
inline std::atomic<bool> requestSeen{false};
inline int appliedTarget=0;
inline bool applicationApplied=false;
inline std::mutex deviceMutex;
inline thread_local bool configuring=false;
inline Options Current() {return available.load()&&license::Allows(license::Capability::Features)?Read():Options{};}
inline void Apply(void* instance) {if(configuring||!available.load()) return;std::lock_guard<std::mutex> lock(deviceMutex);device.Apply(instance,Current());}
inline int (*originalSupported)(void*,int,const void*)=nullptr;
inline int (*originalDevice)(void*,const void*)=nullptr;
inline int (*originalMaximum)(void*,int,const void*)=nullptr;
inline int (*originalUltra)(void*,int,const void*)=nullptr;
inline int (*originalValue)(void*,int,int,const void*)=nullptr;
inline void (*originalInfo)(void*,bool,int,int,int,bool,const void*)=nullptr;
inline int Supported(void* instance,int level,const void* info) {Apply(instance);return instance&&Current().Active()?9:originalSupported?originalSupported(instance,level,info):level;}
inline int Device(void* instance,const void* info) {Apply(instance);return instance&&Current().Active()?9:originalDevice?originalDevice(instance,info):0;}
inline int Maximum(void* instance,int level,const void* info) {Apply(instance);return instance&&Current().Active()?9:originalMaximum?originalMaximum(instance,level,info):level;}
inline int Ultra(void* instance,int level,const void* info) {Apply(instance);return Current().ForLevel(originalUltra?originalUltra(instance,level,info):0,level);}
inline int Value(void* instance,int level,int mode,const void* info) {Apply(instance);return Current().ForLevel(originalValue?originalValue(instance,level,mode,info):0,level);}
inline void Info(void* instance,bool enabled,int mp,int br,int quality,bool customized,const void* info) {
    const bool nested=configuring;configuring=true;
    if(originalInfo) originalInfo(instance,enabled,mp,br,quality,customized,info);
    configuring=nested;
    if(!nested&&available.load()) {std::lock_guard<std::mutex> lock(deviceMutex);device.Reset(instance);device.Apply(instance,Current());}
}
inline void ApplicationSet(void* object,int target,const void* info) {
    gameRequested.store(target,std::memory_order_release);
    requestSeen.store(true,std::memory_order_release);
    const auto options=Current();
    if(options.Active()) target=options.Target();
    if(originalApplicationSet) originalApplicationSet(object,target,info);
}
inline void Tick() {
    if(!available.load(std::memory_order_acquire) || !originalApplicationSet || !applicationGet) return;
    const auto options=Current();
    if(options.Active()) {
        const int target=options.Target();
        if(!applicationApplied && !requestSeen.exchange(true,std::memory_order_acq_rel))
            gameRequested.store(applicationGet(nullptr,nullptr),std::memory_order_release);
        if(!applicationApplied || appliedTarget!=target) {
            originalApplicationSet(nullptr,target,nullptr);appliedTarget=target;applicationApplied=true;
        }
    } else if(applicationApplied) {
        originalApplicationSet(nullptr,gameRequested.load(std::memory_order_acquire),nullptr);
        applicationApplied=false;appliedTarget=0;
    }
}
inline bool Executable(std::uintptr_t address,std::size_t size) {
    struct Query {std::uintptr_t address;std::size_t size;bool found=false;} query{address,size};
    dl_iterate_phdr([](dl_phdr_info* info,std::size_t,void* context) {
        auto& q=*static_cast<Query*>(context);
        if(!info->dlpi_name||!std::strstr(info->dlpi_name,"libunity.so")) return 0;
        for(unsigned i=0;i<info->dlpi_phnum;++i) {
            const auto& segment=info->dlpi_phdr[i];const auto lo=info->dlpi_addr+segment.p_vaddr;
            if(segment.p_type==PT_LOAD&&(segment.p_flags&(PF_R|PF_X))==(PF_R|PF_X)&&q.address>=lo&&q.address-lo<=segment.p_memsz&&q.size<=segment.p_memsz-(q.address-lo)) {q.found=true;return 1;}
        }
        return 0;
    },&query);
    return query.found;
}
template<class Hook> inline bool Install(std::uintptr_t base,Hook hook) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(available.load(std::memory_order_acquire)) return base==verifiedBase;
    if(!base || !Read().Active() || (verifiedBase && verifiedBase!=base)) return false;
    if(!verifiedBase) {
        using PhantomTrigger::NativeProfileDetail::CodeCheck;
        std::array<CodeCheck,8> checks{};
        for(std::size_t i=0;i<profile.size();++i) checks[i]={profile[i].member,profile[i].rva,profile[i].bytes};
        checks[6]={"Unity frame-rate getter differs",0x52CCCBC,{0xfe,0x0f,0x1f,0xf8,0xe2,0xab,0xae,0x97,0xfe,0x07,0x41,0xf8,0x00,0x00,0x1f,0xd6}};
        checks[7]={"Unity frame-rate setter differs",0x52CCCCC,{0xfe,0x4f,0xbf,0xa9,0xf3,0x03,0x01,0x2a,0xe0,0xab,0xae,0x97,0xe1,0x03,0x00,0xaa}};
        const char* reason=nullptr;
        if(!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,checks.data(),checks.size(),reason)) return false;
        verifiedBase=base;applicationGet=reinterpret_cast<int(*)(void*,const void*)>(base+0x52CCCBC);
    }
    void* replacements[]{reinterpret_cast<void*>(Supported),reinterpret_cast<void*>(Device),reinterpret_cast<void*>(Maximum),reinterpret_cast<void*>(Ultra),reinterpret_cast<void*>(Value),reinterpret_cast<void*>(Info),reinterpret_cast<void*>(ApplicationSet)};
    void** originals[]{reinterpret_cast<void**>(&originalSupported),reinterpret_cast<void**>(&originalDevice),reinterpret_cast<void**>(&originalMaximum),reinterpret_cast<void**>(&originalUltra),reinterpret_cast<void**>(&originalValue),reinterpret_cast<void**>(&originalInfo),reinterpret_cast<void**>(&originalApplicationSet)};
    for(std::size_t i=0;i<installed.size();++i) {
        if(installed[i]) continue;
        const auto rva=i<profile.size()?profile[i].rva:0x52CCCCC;
        installed[i]=hook(reinterpret_cast<void*>(base+rva),replacements[i],originals[i])==0 && *originals[i];
    }
    const bool ready=std::all_of(installed.begin(),installed.end(),[](bool value) {return value;});
    available.store(ready,std::memory_order_release);return ready;
}
#endif
}

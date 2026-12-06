#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "license_gate_stub.h"
#include "../src/main/jni/System/Hooks/FrameRate.h"
static bool validProfile=false;
static int validations=0,hookCalls=0,setCalls=0,seenTarget=0,getCalls=0;
static void* seenObject=nullptr;
static const void* seenMetadata=nullptr;
static int Supported(void*,int,const void*) {return 5;}
static int Device(void*,const void*) {return 4;}
static int Ultra(void*,int,const void*) {return 90;}
static int Value(void*,int,int,const void*) {return 60;}
static void Info(void*,bool,int,int,int,bool,const void*) {}
static int Get(void*,const void*) {++getCalls;return seenTarget?seenTarget:60;}
static void Set(void* object,int target,const void* metadata) {++setCalls;seenObject=object;seenTarget=target;seenMetadata=metadata;}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateEntrypoints(std::uintptr_t,const CodeCheck* checks,std::size_t count,const char*&) noexcept {
    ++validations;assert(count==8 && checks[6].rva==0x52CCCBC && checks[7].rva==0x52CCCCC);return validProfile;
}
}
int main() {
    assert(frame_rate::Normalize(true,true,30,true,30).high==30);
    for(const auto rates:std::array<std::array<int,2>,4>{{{{99999,65537}},{{511,99999}},{{99999,99999}},{{360,144}}}}) {
        frame_rate::Publish(frame_rate::Normalize(true,true,rates[0],true,rates[1]));
        const auto read=frame_rate::Read();
        assert(read.regular==rates[0] && read.high==rates[1] && read.unlock && read.custom && read.ultra);
    }
    frame_rate::Publish({});
    assert(frame_rate::Normalize(true,true,100000,true,100000).high==99999);
    constexpr std::uintptr_t base=0x100000;
    int fail=1;
    const auto hook=[&](void* address,void*,void** original) {
        ++hookCalls;
        const auto rva=reinterpret_cast<std::uintptr_t>(address)-base;
        if(rva==frame_rate::profile[1].rva && fail-- >0) return -1;
        void* functions[]{reinterpret_cast<void*>(Supported),reinterpret_cast<void*>(Device),reinterpret_cast<void*>(Supported),reinterpret_cast<void*>(Ultra),reinterpret_cast<void*>(Value),reinterpret_cast<void*>(Info),reinterpret_cast<void*>(Set)};
        std::size_t index=6;
        for(std::size_t i=0;i<frame_rate::profile.size();++i) if(rva==frame_rate::profile[i].rva) index=i;
        *original=functions[index];return 0;
    };
    using frame_rate::Publish;using frame_rate::Normalize;
    assert(!frame_rate::Install(base,hook) && validations==0 && hookCalls==0);
    Publish(Normalize(true,true,120,true,120));
    assert(!frame_rate::Install(base,hook) && validations==1 && hookCalls==0);
    validProfile=true;assert(!frame_rate::Install(base,hook) && hookCalls==7 && !frame_rate::available.load());
    assert(frame_rate::Install(base,hook) && hookCalls==8 && validations==2);
    assert(frame_rate::Install(base,hook) && !frame_rate::Install(base+1,hook) && hookCalls==8);
    frame_rate::applicationGet=Get;
    std::array<unsigned char,0x60> instance{};
    const int mp=60,br=40;std::memcpy(instance.data()+0x44,&mp,4);std::memcpy(instance.data()+0x48,&br,4);
    const auto baseline=instance;int metadata=9;
    assert(frame_rate::Supported(instance.data(),6,&metadata)==9);
    assert(frame_rate::Device(instance.data(),&metadata)==9 && frame_rate::Maximum(instance.data(),6,&metadata)==9);
    assert(frame_rate::Ultra(instance.data(),9,&metadata)==120 && frame_rate::Value(instance.data(),9,0,&metadata)==120);
    frame_rate::ApplicationSet(instance.data(),60,&metadata);
    assert(seenTarget==120 && seenObject==instance.data() && seenMetadata==&metadata);
    frame_rate::Tick();assert(seenTarget==120 && getCalls==0);
    const auto calls=setCalls;for(int i=0;i<1000;++i) frame_rate::Tick();assert(setCalls==calls);
    frame_rate::ApplicationSet(instance.data(),45,&metadata);assert(seenTarget==120);
    Publish(Normalize(false,false,60,false,120));frame_rate::Tick();assert(seenTarget==45);
    assert(frame_rate::Supported(instance.data(),6,&metadata)==5 && instance==baseline);
    frame_rate::ApplicationSet(instance.data(),60,&metadata);assert(seenTarget==60 && seenMetadata==&metadata);
    Publish(Normalize(true,true,144,true,144));frame_rate::Tick();assert(seenTarget==144);
    for(const int display:{0,60,90,120,144,165,240}) {
        frame_rate::reportedDisplayMaximum=display;
        Publish(frame_rate::MaximumOptions(true));frame_rate::Tick();
        assert(seenTarget==99999 && frame_rate::Ultra(instance.data(),9,&metadata)==99999 &&
            frame_rate::Value(instance.data(),5,0,&metadata)==99999);
        frame_rate::ApplicationSet(instance.data(),60,&metadata);
        assert(seenTarget==99999 && seenMetadata==&metadata);
    }
    int configuredMp=0,configuredBr=0;
    std::memcpy(&configuredMp,instance.data()+0x44,4);std::memcpy(&configuredBr,instance.data()+0x48,4);
    assert(configuredMp==99999 && configuredBr==99999);
    Publish(Normalize(true,false,60,false,240));frame_rate::Tick();assert(seenTarget==99999);
    license_test::allowed=false;frame_rate::Tick();assert(seenTarget==60);
    assert(frame_rate::Ultra(instance.data(),9,&metadata)==90 && frame_rate::Value(instance.data(),9,0,&metadata)==60);
    frame_rate::Supported(instance.data(),6,&metadata);assert(instance==baseline);
    std::puts("Frame-rate tests: validated entrypoints, partial install retry, level/FPS units, Unity static ABI, game-request preservation, target changes and license/disable restoration passed");
}

#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <sys/mman.h>
#include "license_gate_stub.h"
#include "../src/main/jni/System/Hooks/MovementSpeed.h"
#include "../src/main/jni/Hacks/Feature/SkinModels.h"
static bool validProfile=false;
static int hookCalls=0;
static const void* seenMetadata=nullptr;
static void* seenObject=nullptr;
static int Original(void* object,const void* metadata) {
    seenObject=object;seenMetadata=metadata;
    skin_models::Resource resource{};
    return managed_read::Read(reinterpret_cast<std::uintptr_t>(object),0x10,resource)?resource.InventoryModelID:0;
}
extern "C" int DobbyHook(void*,void*,void** original) {++hookCalls;*original=reinterpret_cast<void*>(Original);return 0;}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateEntrypoints(std::uintptr_t,const CodeCheck* checks,std::size_t count,const char*&) noexcept {
    assert(count==1 && checks[0].rva==0x8146024);return validProfile;
}
}
int main() {
    using namespace movement_speed;
    assert(Publish(true,50)==50 && Read()==50);
    assert(Publish(true,500)==50 && Publish(true,.1f)==.5f);
    for(float value:{0.f,-1.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}) assert(Publish(true,value)==1);
    TimeState time;int setters=0;float applied=0;
    const auto apply=[&](float value) {time.Apply(value,[&](float v) {++setters;applied=v;});};
    apply(Publish(true,50));for(int i=0;i<1000;++i) apply(Read());
    assert(setters==1 && applied==50);
    apply(Publish(false,50));assert(setters==2 && applied==1 && Read()==1);
    apply(1);assert(setters==2);

    using namespace skin_models;
    assert(!Install(0x100000) && hookCalls==0);
    validProfile=true;assert(Install(0x100000) && hookCalls==1);
    assert(Install(0x100000) && !Install(0x200000) && hookCalls==1);
    std::array<unsigned char,0x40> base{},skin{};
    base.fill(0xA5);skin.fill(0x5A);
    Resource prior{1,2,3,4,101,11,102,103,104},selectedResource{5,6,7,8,201,111,202,203,204};
    std::memcpy(base.data()+0x10,&prior,sizeof(prior));std::memcpy(skin.data()+0x10,&selectedResource,sizeof(selectedResource));
    const auto baseline=base;
    const auto address=reinterpret_cast<Address>(base.data()),target=reinterpret_cast<Address>(skin.data());
    assert(Apply(address,selectedResource));Resource actual{};assert(managed_read::Read(address,0x10,actual));
    auto expected=selectedResource;expected.ID=prior.ID;assert(std::memcmp(&actual,&expected,sizeof(actual))==0);
    assert(std::memcmp(base.data(),baseline.data(),0x10)==0 && std::memcmp(base.data()+0x30,baseline.data()+0x30,0x10)==0);
    Resource absent{};assert(!Apply(address,absent));
    absent=selectedResource;absent.FxAssetID=0;absent.ModelAssetIDRaw=0;absent.AvatarModelID=0;
    base=baseline;assert(Apply(address,absent) && managed_read::Read(address,0x10,actual));
    assert(actual.ID==11 && actual.FxAssetID==101 && actual.ModelAssetIDRaw==103 && actual.AvatarModelID==104);
    const auto page=static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    auto* protectedMemory=mmap(nullptr,page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(protectedMemory!=MAP_FAILED);std::memcpy(static_cast<unsigned char*>(protectedMemory)+0x10,&prior,sizeof(prior));
    assert(mprotect(protectedMemory,page,PROT_READ)==0);
    assert(!Apply(reinterpret_cast<Address>(protectedMemory),selectedResource));munmap(protectedMemory,page);
    Register({11},target,111);int metadata=42;
    assert(Model(base.data(),&metadata)==202 && seenObject==skin.data() && seenMetadata==&metadata);
    license_test::allowed=false;assert(Model(base.data(),&metadata)==202 && seenObject==base.data());license_test::allowed=true;
    base=baseline;selectedResource.ID=999;std::memcpy(skin.data()+0x10,&selectedResource,sizeof(selectedResource));
    assert(Model(base.data(),&metadata)==102 && seenObject==base.data());
    assert(Model(reinterpret_cast<void*>(1),&metadata)==0);
    std::puts("Movement/model tests: 50x endpoint, normalization, restore, exact resource layout, guarded writes, cached model redirect, metadata and license passthrough passed");
}

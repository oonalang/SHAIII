#include "CurrencyDisplay.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Runtime/ManagedRead.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <cstring>
#include <mutex>

namespace currency_display {
namespace {
using Method=const void*;
using Formatter=void*(*)(Address,Method);
using PhantomTrigger::NativeProfileDetail::CodeCheck;
constexpr CodeCheck profile[]{
    {"CP total formatter differs",0x5BA329C,{0xfe,0x0f,0x1b,0xf8,0xfa,0x67,0x01,0xa9,0xf8,0x5f,0x02,0xa9,0xf6,0x57,0x03,0xa9}},
    {"CP balance formatter differs",0x5BA3824,{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0xd4,0xc7,0x04,0x90,0xf3,0x03,0x00,0xaa}},
    {"Managed string allocator differs",0x51B8078,{0xe0,0x03,0x01,0x2a,0xd1,0x85,0x89,0x17,0xfb,0xcd,0x89,0x17,0xfe,0x67,0xbc,0xa9}},
    {"Managed string allocation target differs",0x34197C0,{0x2e,0xed,0xff,0x17,0xff,0x03,0x02,0xd1,0xfd,0x7b,0x02,0xa9,0xfc,0x6f,0x03,0xa9}}
};
std::mutex installationMutex;
Address verifiedBase=0;
StringAllocator allocateString=nullptr;
Formatter originals[2]{};
bool installed[2]{};
void* Format(Address instance,Method method,Formatter original) {
    void* native=original?original(instance,method):nullptr;
    if(!instance || !available.load(std::memory_order_acquire) ||
        !requested.load(std::memory_order_acquire) || !license::Allows(license::Capability::Features)) return native;
    const auto text=Decimal(amount.load(std::memory_order_relaxed));
    const auto length=static_cast<int>(std::strlen(text.data()));
    void* replacement=allocateString?allocateString(nullptr,length,nullptr):nullptr;
    int allocatedLength=0;
    if(!replacement || replacement==native ||
        !managed_read::Read(reinterpret_cast<Address>(replacement),0x10,allocatedLength) || allocatedLength!=length) return native;
    std::array<char16_t,21> characters{};
    for(int i=0;i<length;++i) characters[i]=static_cast<char16_t>(text[i]);
    return managed_read::Copy(reinterpret_cast<Address>(characters.data()),
        static_cast<unsigned char*>(replacement)+0x14,(length+1)*sizeof(char16_t))?replacement:native;
}
void* Total(Address instance,Method method) {return Format(instance,method,originals[0]);}
void* Balance(Address instance,Method method) {return Format(instance,method,originals[1]);}
StringAllocator Resolve(Address base) {
#ifdef __ANDROID__
    return reinterpret_cast<StringAllocator>(base+0x51B8078);
#else
    (void)base;return nullptr;
#endif
}
}
bool Install(Address base,StringAllocator allocator) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(available.load(std::memory_order_acquire)) return base==verifiedBase;
    if(!base || !requested.load(std::memory_order_acquire) || (verifiedBase && verifiedBase!=base)) return false;
    if(!verifiedBase) {
        const char* failure=nullptr;
        if(!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,profile,4,failure)) {
            const bool unsupported=failure && (std::strcmp(failure,"Unsupported game library build ID")==0 ||
                failure==profile[0].failure || failure==profile[1].failure ||
                failure==profile[2].failure || failure==profile[3].failure);
            status.store(unsupported?Status::Unsupported:Status::Waiting);return false;
        }
        verifiedBase=base;
    }
    if(!allocateString) allocateString=allocator?allocator:Resolve(base);
    if(!allocateString) {status.store(Status::StringUnavailable);return false;}
    void* replacements[]{reinterpret_cast<void*>(Total),reinterpret_cast<void*>(Balance)};
    for(std::size_t i=0;i<2;++i) {
        if(installed[i]) continue;
        installed[i]=DobbyHook(reinterpret_cast<void*>(base+profile[i].rva),replacements[i],
            reinterpret_cast<void**>(&originals[i]))==0 && originals[i];
    }
    const bool ready=installed[0] && installed[1];
    available.store(ready,std::memory_order_release);
    status.store(ready?Status::Ready:Status::HookFailed);return ready;
}
}

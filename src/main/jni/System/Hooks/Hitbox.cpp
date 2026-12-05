#include "Hitbox.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include <array>
#include <cstddef>
#include <cstring>
#include <mutex>

#if defined(__ANDROID__) && defined(__aarch64__) && !defined(STUDIO_STANDALONE_PREVIEW)
#include "FrameRate.h"
#include "../../IL2CppSDKGenerator/KittyMemory/MemoryPatch.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"

namespace hitbox {
struct Point { float x, y, z; };
static_assert(sizeof(Point)==12);
struct CodeRecord { std::uintptr_t rva; std::array<unsigned char,16> bytes; };
inline constexpr CodeRecord anchors[]{
    {0x801191C, {0xfe,0x4f,0xbf,0xa9,0xf3,0xa4,0x03,0xd0,0x68,0x5e,0x4f,0x39,0xe8,0x00,0x00,0x37}},
    {0x8012814, {0xfe,0x4f,0xbf,0xa9,0xf3,0xa4,0x03,0xb0,0x68,0xca,0x50,0x39,0xe8,0x00,0x00,0x37}}
};
inline constexpr CodeRecord encoded[]{
    {0xC2BE0C8, {0x93,0x11,0x0f,0x0f,0xf9,0x1a,0x06,0x33,0xe7,0x56,0xd8,0xb1,0xd9,0x1a,0x46,0xcf}}
};
inline bool StackEntry(const unsigned char* bytes) noexcept {
    if (!bytes) return false;
    std::uint32_t word = 0;
    std::memcpy(&word, bytes, 4);
    if (word == 0xd503245f || word == 0xd503233f) std::memcpy(&word, bytes + 4, 4);
    return (word & 0xffc003ffu) == 0xd10003ffu ||
           (word & 0xffc003e0u) == 0xa98003e0u ||
           (word & 0xffc003e0u) == 0x6d8003e0u ||
           (word & 0xffc003e0u) == 0xad8003e0u ||
           (word & 0xffe00fe0u) == 0xf8000fe0u;
}
}

namespace buyer_donor {
namespace {
using Meta=const void*;
using Trace=bool(*)(void*,int,void*,void*,hitbox::Point,hitbox::Point,void*,Meta);
using Distance=float(*)(void*,Meta);
Trace traceOriginal=nullptr;
Distance distanceOriginal=nullptr;
MemoryPatch eyePatch;
std::atomic<bool> redApplied{false};
std::mutex installMutex;

bool TraceHook(void* self,int type,void* target,void* collider,hitbox::Point start,
               hitbox::Point direction,void* impact,Meta meta) {
    if (!traceOriginal) return false;
    const bool result=traceOriginal(self,type,target,collider,start,direction,impact,meta);
    if (result) return true;
    return self && target && collider && impact && hitState.load(std::memory_order_acquire)==State::Ready &&
        hitRequested.load(std::memory_order_relaxed) && license::Allows(license::Capability::Features);
}

float DistanceHook(void* self,Meta meta) {
    if (!distanceOriginal) return 0.f;
    if (self && redState.load(std::memory_order_acquire)==State::Ready &&
        redApplied.load(std::memory_order_acquire) && redRequested.load(std::memory_order_relaxed) &&
        license::Allows(license::Capability::Features)) return 50.f;
    return distanceOriginal(self,meta);
}

bool Profile(std::uintptr_t base) noexcept {
    using Check=PhantomTrigger::NativeProfileDetail::CodeCheck;
    const Check checks[]{
        {"Buyer donor profile differs",hitbox::anchors[0].rva,hitbox::anchors[0].bytes},
        {"Buyer donor profile differs",hitbox::anchors[1].rva,hitbox::anchors[1].bytes}
    };
    const char* failure=nullptr;
    return PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,checks,2,failure);
}
}

void Install(std::uintptr_t base) noexcept {
    if (!base || !Pending()) return;
    std::lock_guard<std::mutex> lock(installMutex);
    if (!Pending() || !Profile(base)) return;
    if (hitState.load()==State::Waiting) {
        const auto& entry=hitbox::encoded[0];
        const auto address=base+entry.rva;
        if (!frame_rate::Executable(address,entry.bytes.size())) hitState=State::Unsupported;
        else {
            const auto* bytes=reinterpret_cast<const unsigned char*>(address);
            if (std::memcmp(bytes,entry.bytes.data(),entry.bytes.size())!=0 && hitbox::StackEntry(bytes)) {
                const auto rc=DobbyHook(reinterpret_cast<void*>(address),reinterpret_cast<void*>(TraceHook),reinterpret_cast<void**>(&traceOriginal));
                hitState.store(rc==0 && traceOriginal?State::Ready:State::Failed,std::memory_order_release);
            }
        }
    }
    if (redState.load()==State::Waiting) {
        constexpr std::uintptr_t eyeRva=0xA0B6018, distanceRva=0xB1A2814;
        const auto eye=base+eyeRva, distance=base+distanceRva;
        if (!frame_rate::Executable(eye,8) || !frame_rate::Executable(distance,16)) {
            redState=State::Unsupported;
            return;
        }
        std::uint32_t words[2]{};
        std::memcpy(words,reinterpret_cast<const void*>(eye),sizeof(words));
        constexpr std::uint32_t getter=0x39400000u | (0x198u << 10);
        if (words[0]!=getter || words[1]!=0xD65F03C0u ||
            !hitbox::StackEntry(reinterpret_cast<const unsigned char*>(distance))) return;
        eyePatch=MemoryPatch::createWithHex(eye,"20 00 80 52");
        if (!eyePatch.isValid() || eyePatch.get_PatchSize()!=4) {redState=State::Failed;return;}
        const auto rc=DobbyHook(reinterpret_cast<void*>(distance),reinterpret_cast<void*>(DistanceHook),reinterpret_cast<void**>(&distanceOriginal));
        redState.store(rc==0 && distanceOriginal?State::Ready:State::Failed,std::memory_order_release);
    }
}
void Update(bool hit,bool red,bool authorized) noexcept {
    hitRequested.store(hit && authorized,std::memory_order_release);
    redRequested.store(red && authorized,std::memory_order_release);
    if (redState.load(std::memory_order_acquire)!=State::Ready) return;
    const bool requested=red && authorized && license::Allows(license::Capability::Features);
    const bool previous=redApplied.load(std::memory_order_acquire);
    if (requested!=previous) {
        const bool changed=requested?eyePatch.Modify():eyePatch.Restore();
        if (changed) {
            auto* address=reinterpret_cast<char*>(eyePatch.get_TargetAddress());
            __builtin___clear_cache(address,address+eyePatch.get_PatchSize());
            redApplied.store(requested,std::memory_order_release);
        }
    }
}
}

#else
#if !defined(STUDIO_STANDALONE_PREVIEW)
namespace buyer_donor {
void Install(std::uintptr_t) noexcept {}
void Update(bool,bool,bool) noexcept {}
}
#endif
#endif

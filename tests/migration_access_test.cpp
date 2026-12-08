#define STUDIO_STANDALONE_PREVIEW
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <map>
#include <string>
struct Vector2 {float x,y;};
#include "../src/main/jni/Hacks/Feature/Init_Hacks.h"
#include "../src/main/jni/Migration/FeatureRuntime.h"
#include "license_gate_stub.h"
static int calls=0;
static void* seenInstance=nullptr;
static const void* seenMetadata=nullptr;
static float Original(void* instance,const void* metadata) {
    ++calls;seenInstance=instance;seenMetadata=metadata;return .375f;
}
int main() {
    int player=0,metadata=0;
    migration::originalSprintDelay=Original;
    migration::noSprintRequested=true;license_test::allowed=false;
    assert(migration::SprintDelay(&player,&metadata)==.375f);
    assert(calls==1 && seenInstance==&player && seenMetadata==&metadata);
    assert(!license::Allows(license::Capability::Features));
    license_test::allowed=true;
    assert(migration::SprintDelay(&player,&metadata)<.0001f && calls==1);
    assert(license::Allows(license::Capability::Features));
    assert(!license::Allows(static_cast<license::Capability>(0)));
    assert(!license::Allows(static_cast<license::Capability>(8)));
    migration::noSprintRequested=false;
    assert(migration::SprintDelay(&player,&metadata)==.375f && calls==2);
    migration::noSprintRequested=true;
    assert(migration::SprintDelay(nullptr,&metadata)==.375f && seenInstance==nullptr);
    Config.ExtraMenu.NoSprintFire=true;Config.ExtraMenu.NoSlideFatigue=true;
    Config.ExtraMenu.FastPickup=true;Config.ExtraMenu.PickupRange=2.4f;
    Config.ExtraMenu.Hit=true;Config.ExtraMenu.HitboxScale=3.2f;
    Config.ExtraMenu.Revive=Config.ExtraMenu.Medicine=Config.ExtraMenu.FastArmorPlate=true;
    Config.ExtraMenu.UnlimitedCP=true;Config.ExtraMenu.CPDisplayAmount=std::numeric_limits<std::uint64_t>::max();
    Config.ExtraMenu.SpinToFlex=true;
    migration::Tick(0,true);
    assert(migration::noSprintRequested && slide_fatigue::enabled);
    assert(pickup::Read().fast && std::fabs(pickup::Read().range-2.4f)<.001f);
    assert(hitbox::Read().enabled && std::fabs(hitbox::Read().scale-3.2f)<.001f);
    assert(recovery_timing::Read().revive && recovery_timing::Read().medicine && recovery_timing::Read().armor);
    assert(currency_display::requested && currency_display::amount==Config.ExtraMenu.CPDisplayAmount);
    assert(spin_flex::requested);
    assert(currency_display::Spend(30));migration::Tick(0,true);
    assert(currency_display::amount==Config.ExtraMenu.CPDisplayAmount-30);
    Config.ExtraMenu.UnlimitedCP=false;migration::Tick(0,true);assert(!currency_display::requested);
    Config.ExtraMenu.UnlimitedCP=true;migration::Tick(0,true);assert(currency_display::requested);
    Config.ExtraMenu.MaxFrameRate=true;
    for(const int display:{0,60,90,120,144,165,240}) {
        frame_rate::reportedDisplayMaximum=display;
        frame_rate::displayKnown=display>0;
        migration::Tick(0,true);
        const auto fps=frame_rate::Read();
        assert(fps.Active() && fps.Target()==99999 && fps.ForLevel(60,5)==99999 && fps.ForLevel(60,9)==99999);
    }
    Config.ExtraMenu.MaxFrameRate=false;migration::Tick(0,true);assert(!frame_rate::Read().Active());
    Config.ExtraMenu.MaxFrameRate=true;
    license_test::allowed=false;migration::Tick(0,false);
    assert(!frame_rate::Read().Active());
    assert(!currency_display::requested);
    assert(spin_flex::requested);
    assert(!recovery_timing::Requested());
    assert(!license::Allows(license::Capability::Features));
    assert(!recovery_timing::Requested());
    assert(migration::SprintDelay(&player,&metadata)==.375f);
    assert(seenInstance==&player && seenMetadata==&metadata);
    std::puts("SHAIII access bridge: authorization/expiry, sprint-delay passthrough, metadata forwarding and migrated settings publication passed");
}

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
int main() {
    license_test::allowed=false;
    migration::Tick(0,true);
    assert(!migration::authorized.load());
    assert(!license::Allows(license::Capability::Features));
    license_test::allowed=true;
    Config.ExtraMenu.FastPickup=true;
    Config.ExtraMenu.PickupRange=2.4f;
    migration::Tick(0,true);
    assert(migration::authorized.load());
    assert(pickup::Read().fast && std::fabs(pickup::Read().range-2.4f)<.001f);
    license_test::allowed=false;
    migration::Tick(0,false);
    assert(!migration::authorized.load());
    assert(!license::Allows(license::Capability::Features));
}

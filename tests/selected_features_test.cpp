#include "../src/main/jni/Trigger/TriggerCore.h"
#include "../src/main/jni/Trigger/TriggerDotStyle.h"
#include <cassert>
using namespace PhantomTrigger;
int main() {
    Settings settings{};
    settings.enabled=true;
    settings.delayMaxMs=12;
    assert(GetDelayBounds(settings).minimum==12);
    assert(GetDelayBounds(settings).maximum==12);
    Frame frame{};
    frame.contextValid=frame.bindingsReady=frame.ammoAvailable=true;
    frame.targetValid=frame.shotReady=true;
    frame.fireMode=FireMode::Automatic;
    Controller controller;
    frame.updateId=1;frame.nowMillis=100;
    assert(!controller.Step(settings,frame).down);
    frame.updateId=2;frame.nowMillis=111;
    assert(!controller.Step(settings,frame).down);
    frame.updateId=3;frame.nowMillis=112;
    assert(controller.Step(settings,frame).down);
    controller.Reset();
    frame.updateId=1;frame.nowMillis=200;
    assert(!controller.Step(settings,frame).down);
    frame.updateId=2;frame.nowMillis=210;frame.targetValid=false;
    assert(!controller.Step(settings,frame).down);
    frame.updateId=3;frame.nowMillis=212;frame.targetValid=true;
    assert(!controller.Step(settings,frame).down);
    frame.updateId=4;frame.nowMillis=224;
    assert(controller.Step(settings,frame).down);
    settings.delayMode=DelayMode::Randomized;
    assert(GetDelayBounds(settings).minimum==10 && GetDelayBounds(settings).maximum==30);
    settings.delayMode=DelayMode::Custom;settings.delayMaxMs=2000;settings.delayMinMs=3000;
    NormalizeDelay(settings);
    assert(settings.delayMinMs==1000&&settings.delayMaxMs==1000);
    TriggerDotStyle::Appearance style;
    style.shape=99;
    TriggerDotStyle::Normalize(style);
    assert(style.shape==0);
    style.shape=4;
    TriggerDotStyle::Normalize(style);
    assert(style.shape==4);
}

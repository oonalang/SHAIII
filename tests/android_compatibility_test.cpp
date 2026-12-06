#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>
#include "license_gate_stub.h"
#include "../src/main/jni/System/Hooks/AndroidFramePacing.h"

enum class Scenario {Unity,Legacy,Restricted,MissingRecord,NoLocalFrame};
static Scenario scenario=Scenario::Unity;
static bool exception=false;
static int frames=0,popped=0,clears=0,lookups=0,privateFields=0,iterations=0,target=0;
static bool pacing=false,displayFailure=false;
static float displayRefresh=60;
static std::vector<float> surfaceRequests;
static JNIEnv* currentEnv=nullptr;
template<class T> static T Handle(std::uintptr_t value) {return reinterpret_cast<T>(value);}
static jobject Activity() {return Handle<jobject>(100);}
static jclass FindClass(JNIEnv*,const char* name) {
    ++lookups;assert(!exception);
    if(pacing) {
        if(std::strcmp(name,"android/view/SurfaceView")==0) return Handle<jclass>(301);
        if(std::strcmp(name,"android/view/ViewGroup")==0) return Handle<jclass>(302);
        if(std::strcmp(name,"android/view/Display$Mode")==0) return Handle<jclass>(303);
    }
    if(std::strcmp(name,"com/unity3d/player/UnityPlayer")==0) {
        if(scenario==Scenario::Unity) return Handle<jclass>(1);
        exception=true;return nullptr;
    }
    assert(std::strcmp(name,"android/app/ActivityThread")==0);return Handle<jclass>(2);
}
static jint PushFrame(JNIEnv*,jint) {
    if(scenario==Scenario::NoLocalFrame) {exception=true;return JNI_ERR;}
    ++frames;return JNI_OK;
}
static jobject PopFrame(JNIEnv*,jobject value) {--frames;++popped;return value;}
static jboolean HasException(JNIEnv*) {return exception;}
static void ClearException(JNIEnv*) {exception=false;++clears;}
static void DeleteRef(JNIEnv*,jobject) {}
static jclass ObjectClass(JNIEnv*,jobject value) {assert(!exception && value);return Handle<jclass>(3);}
static jfieldID StaticField(JNIEnv*,jclass,const char* name,const char*) {
    assert(!exception && std::strcmp(name,"currentActivity")==0);return Handle<jfieldID>(1);
}
static jobject StaticObject(JNIEnv*,jclass,jfieldID) {return Activity();}
static jmethodID StaticMethod(JNIEnv*,jclass,const char* name,const char*) {
    assert(!exception && std::strcmp(name,"currentActivityThread")==0);return Handle<jmethodID>(1);
}
static jobject CallStatic(JNIEnv*,jclass,jmethodID,va_list) {assert(!exception);return Handle<jobject>(2);}
static jfieldID Field(JNIEnv*,jclass,const char* name,const char*) {
    assert(!exception);
    if(std::strcmp(name,"mActivities")==0) {
        ++privateFields;
        if(scenario==Scenario::Restricted) {exception=true;return nullptr;}
        return Handle<jfieldID>(2);
    }
    assert(std::strcmp(name,"activity")==0);
    if(scenario==Scenario::MissingRecord) {exception=true;return nullptr;}
    return Handle<jfieldID>(3);
}
static jobject ObjectField(JNIEnv*,jobject,jfieldID field) {
    assert(!exception);return field==Handle<jfieldID>(3)?Activity():Handle<jobject>(3);
}
static jmethodID Method(JNIEnv*,jclass,const char* name,const char*) {
    assert(!exception);++lookups;
    if(displayFailure && std::strcmp(name,"getRefreshRate")==0) {exception=true;return nullptr;}
    const char* names[]{"values","iterator","hasNext","next","getWindowManager","getDefaultDisplay",
        "getRefreshRate","getSupportedModes","getMode","getPhysicalWidth","getPhysicalHeight",
        "getWindow","getDecorView","getChildCount","getChildAt","getHolder","getSurface","isValid","setFrameRate"};
    for(int i=0;i<19;++i) if(std::strcmp(name,names[i])==0) return Handle<jmethodID>(i+2);
    assert(false);return nullptr;
}
static jobject CallObject(JNIEnv*,jobject,jmethodID method,va_list) {
    assert(!exception);
    if(!pacing) return Handle<jobject>(4);
    switch(reinterpret_cast<std::uintptr_t>(method)) {
        case 6:return Handle<jobject>(200);
        case 7:return Handle<jobject>(201);
        case 9:return Handle<jobject>(202);
        case 10:return Handle<jobject>(203);
        case 13:return Handle<jobject>(204);
        case 14:return Handle<jobject>(205);
        case 16:return Handle<jobject>(206);
        case 17:return Handle<jobject>(207);
        case 18:return Handle<jobject>(208);
        default:assert(false);return nullptr;
    }
}
static jboolean CallBoolean(JNIEnv*,jobject,jmethodID method,va_list) {
    assert(!exception);return method==Handle<jmethodID>(19)?true:iterations++==0;
}
static jint CallInt(JNIEnv*,jobject,jmethodID method,va_list) {
    assert(!exception);
    if(method==Handle<jmethodID>(11)) return 1920;
    if(method==Handle<jmethodID>(12)) return 1080;
    assert(method==Handle<jmethodID>(15));return 1;
}
static jfloat CallFloat(JNIEnv*,jobject,jmethodID method,va_list) {assert(!exception && method==Handle<jmethodID>(8));return displayRefresh;}
static void CallVoid(JNIEnv*,jobject,jmethodID method,va_list args) {
    assert(!exception && method==Handle<jmethodID>(20));
    const float rate=static_cast<float>(va_arg(args,double));assert(va_arg(args,int)==0);
    surfaceRequests.push_back(rate);
}
static jsize ArrayLength(JNIEnv*,jarray) {assert(!exception);return 1;}
static jobject ArrayElement(JNIEnv*,jobjectArray,jsize index) {assert(!exception && index==0);return Handle<jobject>(203);}
static jboolean InstanceOf(JNIEnv*,jobject object,jclass type) {
    return (type==Handle<jclass>(301) && object==Handle<jobject>(206)) ||
        (type==Handle<jclass>(302) && object==Handle<jobject>(205));
}
static jint Environment(JavaVM*,void** result,jint version) {assert(version==JNI_VERSION_1_6);*result=currentEnv;return JNI_OK;}
static int GetTarget(void*,const void*) {return 60;}
static void SetTarget(void*,int value,const void*) {target=value;}
int main() {
    JNINativeInterface table{};
    table.FindClass=FindClass;table.PushLocalFrame=PushFrame;table.PopLocalFrame=PopFrame;
    table.ExceptionCheck=HasException;table.ExceptionClear=ClearException;table.DeleteLocalRef=DeleteRef;
    table.GetObjectClass=ObjectClass;table.GetStaticFieldID=StaticField;table.GetStaticObjectField=StaticObject;
    table.GetStaticMethodID=StaticMethod;table.CallStaticObjectMethodV=CallStatic;table.GetFieldID=Field;
    table.GetObjectField=ObjectField;table.GetMethodID=Method;table.CallObjectMethodV=CallObject;
    table.CallBooleanMethodV=CallBoolean;
    table.CallIntMethodV=CallInt;table.CallFloatMethodV=CallFloat;table.CallVoidMethodV=CallVoid;
    table.GetArrayLength=ArrayLength;table.GetObjectArrayElement=ArrayElement;table.IsInstanceOf=InstanceOf;
    JNIEnv env{&table};
    assert(android_compat::CurrentActivity(&env)==Activity() && !privateFields && !exception && frames==0);
    scenario=Scenario::Legacy;iterations=0;
    assert(android_compat::CurrentActivity(&env)==Activity() && privateFields==1 && !exception && frames==0);
    for(const auto mode:{Scenario::Restricted,Scenario::MissingRecord,Scenario::NoLocalFrame}) {
        scenario=mode;iterations=0;assert(!android_compat::CurrentActivity(&env) && !exception && frames==0);
    }
    const auto before=lookups;
    assert(!android_frame_pacing::Prefer(&env,Activity(),120,28));
    assert(!android_frame_pacing::Prefer(&env,Activity(),0,28));
    assert(!android_frame_pacing::Prefer(&env,Activity(),120,29) && lookups==before && !exception);
    frame_rate::available=true;frame_rate::applicationGet=GetTarget;frame_rate::originalApplicationSet=SetTarget;
    frame_rate::Publish(frame_rate::Normalize(true,true,90,true,90));frame_rate::Tick();assert(target==90);
    frame_rate::Publish({});frame_rate::Tick();assert(target==60);
    assert(clears>=5 && popped==4);
    scenario=Scenario::Unity;pacing=true;currentEnv=&env;
    JNIInvokeInterface invocation{};invocation.GetEnv=Environment;JavaVM vm{&invocation};
    const auto activity=[](JNIEnv*) {return Activity();};
    android_frame_pacing::Controller controller;
    double now=0;
    for(const float report:{60.f,144.f,60.f}) {
        displayRefresh=report;
        controller.Tick(&vm,true,1920,1080,now,activity,30);
        assert(frame_rate::reportedDisplayMaximum==static_cast<int>(report) && frame_rate::displayKnown);
        assert(surfaceRequests.back()==360);
        frame_rate::Publish(frame_rate::MaximumOptions(true));frame_rate::Tick();assert(target==99999);
        const auto calls=surfaceRequests.size();controller.Tick(&vm,true,1920,1080,now+.5,activity,30);
        assert(surfaceRequests.size()==calls);now+=2;
    }
    displayFailure=true;controller.Tick(&vm,true,1920,1080,now,activity,30);now+=2;
    assert(surfaceRequests.back()==360 && !exception);displayFailure=false;
    controller.Tick(&vm,false,1920,1080,now,activity,30);assert(surfaceRequests.back()==0);
    frame_rate::Publish(frame_rate::MaximumOptions(false));frame_rate::Tick();assert(target==60);
    android_frame_pacing::Controller android9;
    const auto calls=surfaceRequests.size();displayRefresh=60;
    android9.Tick(&vm,true,1920,1080,0,activity,28);assert(surfaceRequests.size()==calls);
    frame_rate::Publish(frame_rate::MaximumOptions(true));frame_rate::Tick();assert(target==99999);
    frame_rate::Publish(frame_rate::MaximumOptions(false));frame_rate::Tick();assert(target==60);
    assert(!exception && frames==0);
    std::puts("Android compatibility: safe activity lookup, API 28/29 fallback, 99,999 FPS engine and practical surface requests despite 60 Hz or failed reports, pacing throttle and disable restoration passed");
}

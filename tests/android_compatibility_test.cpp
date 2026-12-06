#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include "license_gate_stub.h"
#include "../src/main/jni/System/Hooks/AndroidFramePacing.h"

enum class Scenario {Unity,Legacy,Restricted,MissingRecord,NoLocalFrame};
static Scenario scenario=Scenario::Unity;
static bool exception=false;
static int frames=0,popped=0,clears=0,lookups=0,privateFields=0,iterations=0,target=0;
template<class T> static T Handle(std::uintptr_t value) {return reinterpret_cast<T>(value);}
static jobject Activity() {return Handle<jobject>(100);}
static jclass FindClass(JNIEnv*,const char* name) {
    ++lookups;assert(!exception);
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
    const char* names[]{"values","iterator","hasNext","next"};
    for(int i=0;i<4;++i) if(std::strcmp(name,names[i])==0) return Handle<jmethodID>(i+2);
    assert(false);return nullptr;
}
static jobject CallObject(JNIEnv*,jobject,jmethodID,va_list) {assert(!exception);return Handle<jobject>(4);}
static jboolean CallBoolean(JNIEnv*,jobject,jmethodID,va_list) {assert(!exception);return iterations++==0;}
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
    std::puts("Android compatibility: public Unity activity, guarded legacy lookup, restricted/missing JNI cleanup, bounded local frames, no API-30 surface calls on API 28/29 and Unity FPS fallback passed");
}

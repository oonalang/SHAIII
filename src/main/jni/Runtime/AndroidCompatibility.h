#pragma once
#include <jni.h>
#include <sys/system_properties.h>
#include <cstdlib>

namespace android_compat {
inline int ApiLevel() {
    static const int level=[] {
        char value[PROP_VALUE_MAX]{};
        if(__system_property_get("ro.build.version.sdk",value)<=0) return 0;
        char* end=nullptr;
        const long parsed=std::strtol(value,&end,10);
        return end!=value && !*end && parsed>0 && parsed<1000?static_cast<int>(parsed):0;
    }();
    return level;
}
inline bool Ok(JNIEnv* env) {
    if(!env->ExceptionCheck()) return true;
    env->ExceptionClear();return false;
}
inline jobject FindActivity(JNIEnv* env) {
    auto unity=env->FindClass("com/unity3d/player/UnityPlayer");
    if(Ok(env) && unity) {
        auto field=env->GetStaticFieldID(unity,"currentActivity","Landroid/app/Activity;");
        if(Ok(env) && field) {
            auto activity=env->GetStaticObjectField(unity,field);
            if(Ok(env) && activity) return activity;
        }
    }
    auto threadClass=env->FindClass("android/app/ActivityThread");
    if(!Ok(env) || !threadClass) return nullptr;
    auto current=env->GetStaticMethodID(threadClass,"currentActivityThread","()Landroid/app/ActivityThread;");
    if(!Ok(env) || !current) return nullptr;
    auto thread=env->CallStaticObjectMethod(threadClass,current);
    if(!Ok(env) || !thread) return nullptr;
    auto activitiesField=env->GetFieldID(threadClass,"mActivities","Landroid/util/ArrayMap;");
    if(!Ok(env) || !activitiesField) return nullptr;
    auto activities=env->GetObjectField(thread,activitiesField);
    if(!Ok(env) || !activities) return nullptr;
    auto mapClass=env->GetObjectClass(activities);
    if(!Ok(env) || !mapClass) return nullptr;
    auto valuesMethod=env->GetMethodID(mapClass,"values","()Ljava/util/Collection;");
    if(!Ok(env) || !valuesMethod) return nullptr;
    auto values=env->CallObjectMethod(activities,valuesMethod);
    if(!Ok(env) || !values) return nullptr;
    auto collectionClass=env->GetObjectClass(values);
    if(!Ok(env) || !collectionClass) return nullptr;
    auto iteratorMethod=env->GetMethodID(collectionClass,"iterator","()Ljava/util/Iterator;");
    if(!Ok(env) || !iteratorMethod) return nullptr;
    auto iterator=env->CallObjectMethod(values,iteratorMethod);
    if(!Ok(env) || !iterator) return nullptr;
    auto iteratorClass=env->GetObjectClass(iterator);
    if(!Ok(env) || !iteratorClass) return nullptr;
    auto hasNext=env->GetMethodID(iteratorClass,"hasNext","()Z");
    if(!Ok(env) || !hasNext) return nullptr;
    auto next=env->GetMethodID(iteratorClass,"next","()Ljava/lang/Object;");
    if(!Ok(env) || !next) return nullptr;
    for(int i=0;i<64;++i) {
        const bool available=env->CallBooleanMethod(iterator,hasNext);
        if(!Ok(env) || !available) break;
        auto record=env->CallObjectMethod(iterator,next);
        if(!Ok(env)) break;
        if(!record) continue;
        auto recordClass=env->GetObjectClass(record);
        if(!Ok(env) || !recordClass) break;
        auto field=env->GetFieldID(recordClass,"activity","Landroid/app/Activity;");
        if(!Ok(env) || !field) break;
        auto activity=env->GetObjectField(record,field);
        if(!Ok(env)) break;
        if(activity) return activity;
        env->DeleteLocalRef(recordClass);env->DeleteLocalRef(record);
    }
    return nullptr;
}
inline jobject CurrentActivity(JNIEnv* env) {
    if(!env || !Ok(env)) return nullptr;
    if(env->PushLocalFrame(32)!=JNI_OK) {Ok(env);return nullptr;}
    auto activity=FindActivity(env);
    if(!Ok(env)) activity=nullptr;
    return env->PopLocalFrame(activity);
}
}

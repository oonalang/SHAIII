#pragma once
#include "FrameRate.h"
#include "../../Runtime/AndroidCompatibility.h"
#include <jni.h>

namespace android_frame_pacing {
inline bool Ok(JNIEnv* env) {
    if(!env->ExceptionCheck()) return true;
    env->ExceptionClear();return false;
}
inline int DisplayMaximum(JNIEnv* env,jobject activity) {
    auto activityClass=env->GetObjectClass(activity);
    auto managerMethod=env->GetMethodID(activityClass,"getWindowManager","()Landroid/view/WindowManager;");
    if(!Ok(env) || !managerMethod) return 0;
    auto manager=env->CallObjectMethod(activity,managerMethod);
    if(!Ok(env) || !manager) return 0;
    auto managerClass=env->GetObjectClass(manager);
    auto displayMethod=env->GetMethodID(managerClass,"getDefaultDisplay","()Landroid/view/Display;");
    if(!Ok(env) || !displayMethod) return 0;
    auto display=env->CallObjectMethod(manager,displayMethod);
    if(!Ok(env) || !display) return 0;
    auto displayClass=env->GetObjectClass(display);
    auto refresh=env->GetMethodID(displayClass,"getRefreshRate","()F");
    if(!Ok(env) || !refresh) return 0;
    float maximum=env->CallFloatMethod(display,refresh);
    if(!Ok(env)) return 0;
    auto modesMethod=env->GetMethodID(displayClass,"getSupportedModes","()[Landroid/view/Display$Mode;");
    if(Ok(env) && modesMethod) {
        auto currentMethod=env->GetMethodID(displayClass,"getMode","()Landroid/view/Display$Mode;");
        auto modeClass=env->FindClass("android/view/Display$Mode");
        if(!Ok(env) || !currentMethod || !modeClass) return frame_rate::Fps(maximum,60);
        auto width=env->GetMethodID(modeClass,"getPhysicalWidth","()I");
        auto height=env->GetMethodID(modeClass,"getPhysicalHeight","()I");
        auto rate=env->GetMethodID(modeClass,"getRefreshRate","()F");
        if(!Ok(env) || !width || !height || !rate) return frame_rate::Fps(maximum,60);
        auto current=env->CallObjectMethod(display,currentMethod);
        auto modes=static_cast<jobjectArray>(env->CallObjectMethod(display,modesMethod));
        if(!Ok(env) || !current || !modes) return frame_rate::Fps(maximum,60);
        const int w=env->CallIntMethod(current,width),h=env->CallIntMethod(current,height);
        const int count=env->GetArrayLength(modes);
        if(!Ok(env) || count<0 || count>256) return frame_rate::Fps(maximum,60);
        for(int i=0;i<count;++i) {
            auto mode=env->GetObjectArrayElement(modes,i);
            if(!Ok(env) || !mode) continue;
            const int mw=env->CallIntMethod(mode,width),mh=env->CallIntMethod(mode,height);
            const float hz=env->CallFloatMethod(mode,rate);
            if(Ok(env) && mw==w && mh==h && std::isfinite(hz)) maximum=std::max(maximum,hz);
            env->DeleteLocalRef(mode);
        }
    } else {
        auto ratesMethod=env->GetMethodID(displayClass,"getSupportedRefreshRates","()[F");
        if(Ok(env) && ratesMethod) {
            auto rates=static_cast<jfloatArray>(env->CallObjectMethod(display,ratesMethod));
            if(Ok(env) && rates) {
                const int count=env->GetArrayLength(rates);
                std::array<jfloat,128> values{};
                if(count>0 && count<=128) {
                    env->GetFloatArrayRegion(rates,0,count,values.data());
                    if(Ok(env)) for(int i=0;i<count;++i) if(std::isfinite(values[i])) maximum=std::max(maximum,values[i]);
                }
            }
        }
    }
    return std::isfinite(maximum) && maximum>=30?frame_rate::Fps(maximum,60):0;
}
inline jobject FindSurface(JNIEnv* env,jobject view,jclass surfaceView,jclass group,jmethodID countMethod,
                           jmethodID childMethod,int depth,int& visited) {
    if(!view || depth>12 || ++visited>256) return nullptr;
    if(env->IsInstanceOf(view,surfaceView)) {
        auto holderMethod=env->GetMethodID(surfaceView,"getHolder","()Landroid/view/SurfaceHolder;");
        if(!Ok(env) || !holderMethod) return nullptr;
        auto holder=env->CallObjectMethod(view,holderMethod);
        if(!Ok(env) || !holder) return nullptr;
        auto holderClass=env->GetObjectClass(holder);
        auto surfaceMethod=env->GetMethodID(holderClass,"getSurface","()Landroid/view/Surface;");
        if(!Ok(env) || !surfaceMethod) return nullptr;
        auto surface=env->CallObjectMethod(holder,surfaceMethod);
        return Ok(env)?surface:nullptr;
    }
    if(!env->IsInstanceOf(view,group)) return nullptr;
    const int count=env->CallIntMethod(view,countMethod);
    if(!Ok(env) || count<0 || count>256) return nullptr;
    for(int i=0;i<count;++i) {
        auto child=env->CallObjectMethod(view,childMethod,i);
        if(!Ok(env) || !child) continue;
        auto surface=FindSurface(env,child,surfaceView,group,countMethod,childMethod,depth+1,visited);
        env->DeleteLocalRef(child);
        if(surface) return surface;
    }
    return nullptr;
}
inline bool Prefer(JNIEnv* env,jobject activity,float rate,int api=android_compat::ApiLevel()) {
    if(api<30) return false;
    auto activityClass=env->GetObjectClass(activity);
    auto windowMethod=env->GetMethodID(activityClass,"getWindow","()Landroid/view/Window;");
    if(!Ok(env) || !windowMethod) return false;
    auto window=env->CallObjectMethod(activity,windowMethod);
    if(!Ok(env) || !window) return false;
    auto windowClass=env->GetObjectClass(window);
    auto decorMethod=env->GetMethodID(windowClass,"getDecorView","()Landroid/view/View;");
    if(!Ok(env) || !decorMethod) return false;
    auto root=env->CallObjectMethod(window,decorMethod);
    auto surfaceView=env->FindClass("android/view/SurfaceView");
    auto group=env->FindClass("android/view/ViewGroup");
    if(!Ok(env) || !root || !surfaceView || !group) return false;
    auto count=env->GetMethodID(group,"getChildCount","()I");
    auto child=env->GetMethodID(group,"getChildAt","(I)Landroid/view/View;");
    if(!Ok(env) || !count || !child) return false;
    int visited=0;auto surface=FindSurface(env,root,surfaceView,group,count,child,0,visited);
    if(!surface) return false;
    auto surfaceClass=env->GetObjectClass(surface);
    auto valid=env->GetMethodID(surfaceClass,"isValid","()Z");
    auto set=env->GetMethodID(surfaceClass,"setFrameRate","(FI)V");
    if(!Ok(env) || !valid || !set) return false;
    if(!env->CallBooleanMethod(surface,valid) || !Ok(env)) return false;
    env->CallVoidMethod(surface,set,rate,0);
    return Ok(env);
}
struct Controller {
    double next=0;
    bool applied=false,previous=false;
    int width=0,height=0;
    template<class Activity> void Tick(JavaVM* vm,bool enabled,int w,int h,double now,Activity activity,
                                      int api=android_compat::ApiLevel()) {
        if(!vm || (!enabled && !applied)) return;
        if(enabled==previous && w==width && h==height && now<next) return;
        previous=enabled;width=w;height=h;next=now+2;
        JNIEnv* env=nullptr;bool attached=false;
        if(vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK) {
            if(vm->AttachCurrentThread(&env,nullptr)!=JNI_OK) return;
            attached=true;
        }
        if(env->PushLocalFrame(128)==JNI_OK) {
            auto current=activity(env);
            if(Ok(env) && current) {
                if(enabled) {
                    const auto maximum=DisplayMaximum(env,current);
                    if(maximum>0) {frame_rate::reportedDisplayMaximum.store(maximum);frame_rate::displayKnown.store(true);}
                }
                const bool set=Prefer(env,current,enabled?static_cast<float>(frame_rate::presentationRequest):0.f,api);
                if(set) applied=enabled;
            }
            Ok(env);env->PopLocalFrame(nullptr);
        } else Ok(env);
        if(attached) vm->DetachCurrentThread();
    }
};
}

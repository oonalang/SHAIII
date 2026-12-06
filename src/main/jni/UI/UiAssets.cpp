#include "UiAssets.h"
#include "../Noctivagous/json.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cctype>
#include <fstream>
#include <iterator>
#include <thread>
#include <sys/stat.h>
#include <cstdio>
#include <cerrno>
#include <cstdlib>
#if defined(__ANDROID__) && !defined(STUDIO_STANDALONE_PREVIEW)
#include <jni.h>
#include <curl/curl.h>
#include "../Runtime/CurlRuntime.h"
#include "../ImGui/stb_image.h"
#include "UiAssetCa.h"
#endif

namespace ui_assets {
namespace {
std::shared_ptr<const Snapshot> current = std::make_shared<const Snapshot>();
std::atomic<bool> busy{false};
double nextRefresh = 0;
double Now() {return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
}
bool ValidUrl(const std::string& url, bool video) {
    if (url.empty()) return true;
    if (url.size()>2048 || url.compare(0,8,"https://")!=0 || url.find_first_of("\r\n\t \\#")!=std::string::npos) return false;
    const auto end=url.find('/',8);
    if (end==std::string::npos) return false;
    const auto host=url.substr(8,end-8);
    if (host.empty() || host.find('@')!=std::string::npos || host.find(':')!=std::string::npos || host.find('.')==std::string::npos) return false;
    auto path=url.substr(end,url.find('?',end)-end);
    std::transform(path.begin(),path.end(),path.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    const auto dot=path.find_last_of('.');if(dot==std::string::npos) return false;
    const auto ext=path.substr(dot);
    return video ? ext==".mp4" || ext==".webm" : ext==".png" || ext==".jpg" || ext==".jpeg";
}
bool Parse(const std::string& text, Settings& settings) {
    if (text.size()>16384) return false;
    try {
        const auto data=nlohmann::json::parse(text);
        if (data.at("schema").get<int>()!=1) return false;
        Settings candidate;
        candidate.useLauncherVideo=data.value("use_launcher_video",true);
        candidate.videoUrl=data.value("logo_video_url",std::string());
        candidate.logoUrl=data.value("logo_image_url",std::string());
        candidate.brandLogoUrl=data.value("brand_logo_url",std::string());
        candidate.brandLabel=data.value("brand_label",std::string("SHAI"));
        if (!ValidUrl(candidate.videoUrl,true) || !ValidUrl(candidate.logoUrl,false) || !ValidUrl(candidate.brandLogoUrl,false) ||
            candidate.brandLabel.empty() || candidate.brandLabel.size()>24) return false;
        for (unsigned char c:candidate.brandLabel) if (!(c>='A'&&c<='Z') && !(c>='0'&&c<='9') && c!=' ' && c!='-' && c!='_') return false;
        settings=std::move(candidate);return true;
    } catch (...) {return false;}
}
std::string LauncherVideo(const std::string& text, bool* valid) {
    if(valid) *valid=false;
    if (text.size()>65536) return {};
    try {
        const auto data=nlohmann::json::parse(text);
        const auto url=data.at("video").at("url").get<std::string>();
        if(!ValidUrl(url,true)) return {};
        if(valid) *valid=true;
        return url;
    } catch (...) {return {};}
}
int FrameAt(const Pixels& image, double elapsed) {
    if (image.frames<2 || !std::isfinite(elapsed) || !std::isfinite(image.duration) || image.duration<=0) return 0;
    return std::min(image.frames-1,static_cast<int>(std::fmod(std::max(0.,elapsed),image.duration)/image.duration*image.frames));
}
std::shared_ptr<const Snapshot> Read() {return std::atomic_load(&current);}
void Publish(std::shared_ptr<const Snapshot> value) {if(value) std::atomic_store(&current,std::move(value));}

#if defined(__ANDROID__) && !defined(STUDIO_STANDALONE_PREVIEW)
namespace {
struct Env {
    JavaVM* vm;JNIEnv* env=nullptr;bool attached=false;
    explicit Env(JavaVM* value):vm(value) {
        if (!vm) return;
        const auto state=vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6);
        if (state==JNI_EDETACHED) {attached=vm->AttachCurrentThread(&env,nullptr)==JNI_OK;if(!attached) env=nullptr;}
        else if(state!=JNI_OK) env=nullptr;
    }
    ~Env() {if(attached) vm->DetachCurrentThread();}
    bool Failed() {if(!env || !env->ExceptionCheck()) return !env;env->ExceptionClear();return true;}
};
std::string CacheDir(Env& j) {
    if (!j.env || j.env->PushLocalFrame(16)<0) return {};
    std::string result;
    auto type=j.env->FindClass("android/app/ActivityThread");
    auto method=type?j.env->GetStaticMethodID(type,"currentApplication","()Landroid/app/Application;"):nullptr;
    auto app=method?j.env->CallStaticObjectMethod(type,method):nullptr;
    if (app && !j.Failed()) {
        auto appType=j.env->GetObjectClass(app);
        auto cacheMethod=j.env->GetMethodID(appType,"getCacheDir","()Ljava/io/File;");
        auto file=cacheMethod?j.env->CallObjectMethod(app,cacheMethod):nullptr;
        auto fileType=file?j.env->GetObjectClass(file):nullptr;
        auto pathMethod=fileType?j.env->GetMethodID(fileType,"getAbsolutePath","()Ljava/lang/String;"):nullptr;
        auto path=pathMethod?static_cast<jstring>(j.env->CallObjectMethod(file,pathMethod)):nullptr;
        if (path && !j.Failed()) {
            const char* chars=j.env->GetStringUTFChars(path,nullptr);
            if(chars) {result=chars;j.env->ReleaseStringUTFChars(path,chars);}
        }
    }
    j.Failed();j.env->PopLocalFrame(nullptr);
    if (!result.empty()) {result+="/extreme-ui";if(mkdir(result.c_str(),0700)!=0 && errno!=EEXIST) result.clear();}
    return result;
}
struct Transfer {std::string bytes;std::size_t maximum;};
std::size_t Receive(char* ptr,std::size_t size,std::size_t count,void* user) {
    auto& transfer=*static_cast<Transfer*>(user);
    if(size && count>static_cast<std::size_t>(-1)/size) return 0;
    const auto length=size*count;
    if(length>transfer.maximum-transfer.bytes.size()) return 0;
    transfer.bytes.append(ptr,length);return length;
}
std::string Fetch(const std::string& url,const std::string& ca,std::size_t maximum) {
    if(curl_runtime::Initialize()!=CURLE_OK) return {};
    auto* curl=curl_easy_init();if(!curl) return {};
    Transfer transfer{{},maximum};
    curl_easy_setopt(curl,CURLOPT_URL,url.c_str());
    curl_easy_setopt(curl,CURLOPT_PROTOCOLS,long(CURLPROTO_HTTPS));
    curl_easy_setopt(curl,CURLOPT_REDIR_PROTOCOLS,long(CURLPROTO_HTTPS));
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
    curl_easy_setopt(curl,CURLOPT_CAINFO,ca.c_str());
    curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,1L);curl_easy_setopt(curl,CURLOPT_MAXREDIRS,3L);
    curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,8L);curl_easy_setopt(curl,CURLOPT_TIMEOUT,25L);
    curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);curl_easy_setopt(curl,CURLOPT_USERAGENT,"SHAI-UI/1.0");
    curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,Receive);curl_easy_setopt(curl,CURLOPT_WRITEDATA,&transfer);
    const auto code=curl_easy_perform(curl);long status=0;
    curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);curl_easy_cleanup(curl);
    return code==CURLE_OK && status==200 ? std::move(transfer.bytes) : std::string();
}
std::shared_ptr<Pixels> Image(const std::string& bytes) {
    int width=0,height=0,channels=0;
    if(bytes.empty() || bytes.size()>4u*1024u*1024u || !stbi_info_from_memory(
        reinterpret_cast<const unsigned char*>(bytes.data()),bytes.size(),&width,&height,&channels) ||
        width<=0 || height<=0 || width>2048 || height>2048) return {};
    auto* rgba=stbi_load_from_memory(reinterpret_cast<const unsigned char*>(bytes.data()),bytes.size(),&width,&height,&channels,4);
    if(!rgba) return {};
    auto result=std::make_shared<Pixels>();result->width=result->height=64;result->rgba.resize(64*64*4);
    const int side=std::min(width,height),left=(width-side)/2,top=(height-side)/2;
    for(int y=0;y<64;++y) for(int x=0;x<64;++x)
        std::copy_n(rgba+((top+y*side/64)*width+left+x*side/64)*4,4,result->rgba.data()+(y*64+x)*4);
    stbi_image_free(rgba);return result;
}
std::shared_ptr<Pixels> Video(Env& j,const std::string& path) {
    if(!j.env || j.env->PushLocalFrame(32)<0) return {};
    std::shared_ptr<Pixels> result;
    auto type=j.env->FindClass("android/media/MediaMetadataRetriever");
    auto ctor=type?j.env->GetMethodID(type,"<init>","()V"):nullptr;
    auto player=ctor?j.env->NewObject(type,ctor):nullptr;
    auto source=type?j.env->GetMethodID(type,"setDataSource","(Ljava/lang/String;)V"):nullptr;
    auto release=type?j.env->GetMethodID(type,"release","()V"):nullptr;
    if(player && source && !j.Failed()) {
        auto text=j.env->NewStringUTF(path.c_str());j.env->CallVoidMethod(player,source,text);j.env->DeleteLocalRef(text);
        const bool sourceReady=!j.Failed();
        if(sourceReady) {
        auto metadata=j.env->GetMethodID(type,"extractMetadata","(I)Ljava/lang/String;");
        auto durationText=metadata?static_cast<jstring>(j.env->CallObjectMethod(player,metadata,9)):nullptr;
        double duration=0;
        if(durationText && !j.Failed()) {
            const char* chars=j.env->GetStringUTFChars(durationText,nullptr);
            if(chars) {duration=std::strtod(chars,nullptr)/1000.;j.env->ReleaseStringUTFChars(durationText,chars);}
        }
        auto scaled=j.env->GetMethodID(type,"getScaledFrameAtTime","(JIII)Landroid/graphics/Bitmap;");
        j.Failed();
        auto frame=j.env->GetMethodID(type,"getFrameAtTime","(JI)Landroid/graphics/Bitmap;");
        auto bitmapType=j.env->FindClass("android/graphics/Bitmap");
        auto bitmapWidth=bitmapType?j.env->GetMethodID(bitmapType,"getWidth","()I"):nullptr;
        auto bitmapHeight=bitmapType?j.env->GetMethodID(bitmapType,"getHeight","()I"):nullptr;
        auto crop=bitmapType?j.env->GetStaticMethodID(bitmapType,"createBitmap","(Landroid/graphics/Bitmap;IIII)Landroid/graphics/Bitmap;"):nullptr;
        auto resize=bitmapType?j.env->GetStaticMethodID(bitmapType,"createScaledBitmap","(Landroid/graphics/Bitmap;IIZ)Landroid/graphics/Bitmap;"):nullptr;
        auto pixels=bitmapType?j.env->GetMethodID(bitmapType,"getPixels","([IIIIIII)V"):nullptr;
        auto recycle=bitmapType?j.env->GetMethodID(bitmapType,"recycle","()V"):nullptr;
        if(!j.Failed() && frame && resize && crop && bitmapWidth && bitmapHeight && pixels && recycle && duration>0 && duration<=60 && std::isfinite(duration)) {
            auto image=std::make_shared<Pixels>();image->frames=std::clamp(int(std::ceil(duration*8)),2,256);
            image->columns=16;image->width=16*64;image->height=((image->frames+15)/16)*64;
            image->duration=duration;image->rgba.resize(image->width*image->height*4);
            auto array=j.env->NewIntArray(64*64);std::vector<jint> values(64*64);bool valid=array!=nullptr;
            for(int i=0;i<image->frames && valid;++i) {
                const jlong time=static_cast<jlong>(duration*1000000.*i/image->frames);
                auto original=scaled?j.env->CallObjectMethod(player,scaled,time,3,128,128):j.env->CallObjectMethod(player,frame,time,3);
                const bool originalFailed=j.Failed();
                if(!original || originalFailed) {valid=false;break;}
                const int width=j.env->CallIntMethod(original,bitmapWidth),height=j.env->CallIntMethod(original,bitmapHeight);
                const int side=std::min(width,height);
                if(j.Failed() || side<=0) {j.env->DeleteLocalRef(original);valid=false;break;}
                auto cropped=j.env->CallStaticObjectMethod(bitmapType,crop,original,(width-side)/2,(height-side)/2,side,side);
                const bool cropFailed=j.Failed();
                if(!cropped || cropFailed) {j.env->DeleteLocalRef(original);valid=false;break;}
                auto small=j.env->CallStaticObjectMethod(bitmapType,resize,cropped,64,64,JNI_TRUE);
                const bool smallFailed=j.Failed();
                if(!small || smallFailed) {j.env->DeleteLocalRef(cropped);j.env->DeleteLocalRef(original);valid=false;break;}
                j.env->CallVoidMethod(small,pixels,array,0,64,0,0,64,64);
                valid=!j.Failed();
                if(valid) {
                    j.env->GetIntArrayRegion(array,0,64*64,values.data());
                    valid=!j.Failed();
                    for(int y=0;y<64 && valid;++y) for(int x=0;x<64;++x) {
                        const auto color=static_cast<std::uint32_t>(values[y*64+x]);
                        const auto at=(((i/16)*64+y)*image->width+(i%16)*64+x)*4;
                        image->rgba[at]=color>>16;image->rgba[at+1]=color>>8;image->rgba[at+2]=color;image->rgba[at+3]=color>>24;
                    }
                }
                if(!j.env->IsSameObject(original,small) && !j.env->IsSameObject(original,cropped)) j.env->CallVoidMethod(original,recycle);
                if(!j.env->IsSameObject(cropped,small)) j.env->CallVoidMethod(cropped,recycle);
                j.env->CallVoidMethod(small,recycle);j.Failed();
                j.env->DeleteLocalRef(small);j.env->DeleteLocalRef(cropped);j.env->DeleteLocalRef(original);
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            if(valid) result=std::move(image);
        }
    }
        }
    if(player && release) {j.Failed();j.env->CallVoidMethod(player,release);j.Failed();}
    j.Failed();j.env->PopLocalFrame(nullptr);return result;
}
void Refresh(JavaVM* vm) {
    Env j(vm);const auto root=CacheDir(j);if(root.empty()) return;
    const auto ca=root+"/ca.pem";
    {std::ofstream file(ca,std::ios::binary);file.write(uiAssetCa,sizeof(uiAssetCa)-1);}
    auto previous=Read();auto next=std::make_shared<Snapshot>();next->settings=previous->settings;
    const auto manifest=Fetch("https://ethnir.x10.mx/ui-assets.php",ca,16384);
    if(!manifest.empty()) {Settings settings;if(Parse(manifest,settings)) next->settings=std::move(settings);}
    next->resolvedVideo=next->settings.videoUrl;
    if(next->settings.useLauncherVideo) {
        bool valid=false;
        next->resolvedVideo=LauncherVideo(Fetch("https://ethnir.x10.mx/online-release.php?action=catalog",ca,65536),&valid);
        if(!valid) next->resolvedVideo=previous->resolvedVideo;
    }
    if(next->resolvedVideo==previous->resolvedVideo) next->video=previous->video;
    if(next->settings.logoUrl==previous->settings.logoUrl) next->logo=previous->logo;
    if(next->settings.brandLogoUrl==previous->settings.brandLogoUrl) next->brandLogo=previous->brandLogo;
    if(!next->settings.logoUrl.empty() && !next->logo) next->logo=Image(Fetch(next->settings.logoUrl,ca,4u*1024u*1024u));
    if(!next->settings.brandLogoUrl.empty() && !next->brandLogo) next->brandLogo=Image(Fetch(next->settings.brandLogoUrl,ca,4u*1024u*1024u));
    if(!next->resolvedVideo.empty() && !next->video) {
        const auto bytes=Fetch(next->resolvedVideo,ca,videoLimit);
        const bool mp4=bytes.size()>=12 && bytes.compare(4,4,"ftyp")==0;
        const bool webm=bytes.size()>=4 && static_cast<unsigned char>(bytes[0])==0x1a && static_cast<unsigned char>(bytes[1])==0x45 &&
            static_cast<unsigned char>(bytes[2])==0xdf && static_cast<unsigned char>(bytes[3])==0xa3;
        if(mp4 || webm) {
            const auto path=root+"/logo.video";
            {std::ofstream file(path,std::ios::binary);file.write(bytes.data(),bytes.size());}
            next->video=Video(j,path);std::remove(path.c_str());
        }
    }
    Publish(std::move(next));
}
}
#endif
void Poll(void* javaVm, bool visible) {
#if defined(__ANDROID__) && !defined(STUDIO_STANDALONE_PREVIEW)
    if(!visible || !javaVm || Now()<nextRefresh || busy.exchange(true)) return;
    nextRefresh=Now()+60.;
    std::thread([javaVm] {try {Refresh(static_cast<JavaVM*>(javaVm));} catch(...) {} busy=false;}).detach();
#else
    (void)javaVm;(void)visible;
#endif
}
}

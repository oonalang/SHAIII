#pragma once
#include "Includes/obfuscate.h"
#include "json.hpp"
#include "../Security/LicenseRuntime.h"
#include "../Security/PanelTransport.h"
#include <limits>
#include "ImGui/imgui.h"
#include <curl/curl.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/md5.h>
#include <jni.h>
#include <string>
#include <sstream>
#include <ctime>
#include <cstdio>
#include <string>
#include <functional>

extern JavaVM* VM;

using json = nlohmann::json;
std::string EXP = " ";
std::string mod_status = " ";
std::string DeviceID;
std::string DeviceModel = " ";
std::string DeviceBrand; 

const char *GetAndroidID(JNIEnv *env, jobject context) {
    jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
    jmethodID getContentResolverMethod = env->GetMethodID(contextClass,OBFUSCATE("getContentResolver"),OBFUSCATE("()Landroid/content/ContentResolver;"));
    jclass settingSecureClass = env->FindClass(OBFUSCATE("android/provider/Settings$Secure"));
    jmethodID getStringMethod = env->GetStaticMethodID(settingSecureClass,OBFUSCATE("getString"), OBFUSCATE("(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;"));

    auto obj = env->CallObjectMethod(context, getContentResolverMethod);
    auto str = (jstring) env->CallStaticObjectMethod(settingSecureClass, getStringMethod, obj,env->NewStringUTF(OBFUSCATE("android_id")));
    return env->GetStringUTFChars(str, 0);
}

const char *GetDeviceModel(JNIEnv *env) {
    jclass buildClass = env->FindClass(OBFUSCATE("android/os/Build"));
    jfieldID modelId = env->GetStaticFieldID(buildClass, OBFUSCATE("MODEL"),OBFUSCATE("Ljava/lang/String;"));

    auto str = (jstring) env->GetStaticObjectField(buildClass, modelId);
    return env->GetStringUTFChars(str, 0);
}

const char *GetDeviceBrand(JNIEnv *env) {
    jclass buildClass = env->FindClass(OBFUSCATE("android/os/Build"));
    jfieldID modelId = env->GetStaticFieldID(buildClass, OBFUSCATE("BRAND"),OBFUSCATE("Ljava/lang/String;"));

    auto str = (jstring) env->GetStaticObjectField(buildClass, modelId);
    return env->GetStringUTFChars(str, 0);
}

const char *GetDeviceUniqueIdentifier(JNIEnv *env, const char *uuid) {
    jclass uuidClass = env->FindClass(OBFUSCATE("java/util/UUID"));

    auto len = strlen(uuid);

    jbyteArray myJByteArray = env->NewByteArray(len);
    env->SetByteArrayRegion(myJByteArray, 0, len, (jbyte *) uuid);

    jmethodID nameUUIDFromBytesMethod = env->GetStaticMethodID(uuidClass,OBFUSCATE("nameUUIDFromBytes"),OBFUSCATE("([B)Ljava/util/UUID;"));
    jmethodID toStringMethod = env->GetMethodID(uuidClass, OBFUSCATE("toString"),OBFUSCATE("()Ljava/lang/String;"));

    auto obj = env->CallStaticObjectMethod(uuidClass, nameUUIDFromBytesMethod, myJByteArray);
    auto str = (jstring) env->CallObjectMethod(obj, toStringMethod);
    return env->GetStringUTFChars(str, 0);
}

std::string CalcMD5(std::string s) {
    std::string result;
    unsigned char hash[MD5_DIGEST_LENGTH];
    char tmp[4];
    MD5_CTX md5;
    MD5_Init(&md5);
    MD5_Update(&md5, s.c_str(), s.length());
    MD5_Final(hash, &md5);
    for (unsigned char i : hash) {
        sprintf(tmp, "%02x", i);
        result += tmp;
    }
    return result;
}

struct MemoryStruct {
	char *memory;
	size_t size;
};

static size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp) {
	size_t realsize = size * nmemb;
	struct MemoryStruct *mem = (struct MemoryStruct *) userp;
	
	mem->memory = (char *) realloc(mem->memory, mem->size + realsize + 1);
	if (mem->memory == NULL) {
		return 0;
	}
	memcpy(&(mem->memory[mem->size]), contents, realsize);
	mem->size += realsize;
	mem->memory[mem->size] = 0;
	return realsize;
}

int ShowSoftKeyboardInput() {
	jint result;
	jint flags = 0;
	
	JNIEnv *env;
	VM->AttachCurrentThread(&env, NULL);
	
	jclass looperClass = env->FindClass(OBFUSCATE("android/os/Looper"));
	auto prepareMethod = env->GetStaticMethodID(looperClass, OBFUSCATE("prepare"), OBFUSCATE("()V"));
	env->CallStaticVoidMethod(looperClass, prepareMethod);
	
	jclass activityThreadClass = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
	jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, OBFUSCATE("sCurrentActivityThread"), OBFUSCATE("Landroid/app/ActivityThread;"));
	jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);
	
	jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, OBFUSCATE("mInitialApplication"), OBFUSCATE("Landroid/app/Application;"));
	jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);
	
	jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
	jfieldID fieldINPUT_METHOD_SERVICE = env->GetStaticFieldID(contextClass, OBFUSCATE("INPUT_METHOD_SERVICE"), OBFUSCATE("Ljava/lang/String;"));
	jobject INPUT_METHOD_SERVICE = env->GetStaticObjectField(contextClass, fieldINPUT_METHOD_SERVICE);
	jmethodID getSystemServiceMethod = env->GetMethodID(contextClass, OBFUSCATE("getSystemService"), OBFUSCATE("(Ljava/lang/String;)Ljava/lang/Object;"));
	jobject callObjectMethod = env->CallObjectMethod(mInitialApplication, getSystemServiceMethod, INPUT_METHOD_SERVICE);
	
	jclass classInputMethodManager = env->FindClass(OBFUSCATE("android/view/inputmethod/InputMethodManager"));
    jmethodID toggleSoftInputId = env->GetMethodID(classInputMethodManager, OBFUSCATE("toggleSoftInput"), OBFUSCATE("(II)V"));
	
	if (result) {
		env->CallVoidMethod(callObjectMethod, toggleSoftInputId, 2, flags);
	} else {
		env->CallVoidMethod(callObjectMethod, toggleSoftInputId, flags, flags);
	}
	
	env->DeleteLocalRef(classInputMethodManager);
	env->DeleteLocalRef(callObjectMethod);
	env->DeleteLocalRef(contextClass);
    env->DeleteLocalRef(mInitialApplication);
    env->DeleteLocalRef(activityThreadClass);
	VM->DetachCurrentThread();
	
	return result;
}

int PollUnicodeChars() {
	JNIEnv *env;
	VM->AttachCurrentThread(&env, NULL);
	
	jclass looperClass = env->FindClass(OBFUSCATE("android/os/Looper"));
	auto prepareMethod = env->GetStaticMethodID(looperClass, OBFUSCATE("prepare"), OBFUSCATE("()V"));
	env->CallStaticVoidMethod(looperClass, prepareMethod);
	
	jclass activityThreadClass = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
	jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, OBFUSCATE("sCurrentActivityThread"), OBFUSCATE("Landroid/app/ActivityThread;"));
	jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);
	
	jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, OBFUSCATE("mInitialApplication"), OBFUSCATE("Landroid/app/Application;"));
	jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);
	
	jclass keyEventClass = env->FindClass(OBFUSCATE("android/view/KeyEvent"));
	jmethodID getUnicodeCharMethod = env->GetMethodID(keyEventClass, OBFUSCATE("getUnicodeChar"), OBFUSCATE("(I)I"));
	
	ImGuiIO& io = ImGui::GetIO();
    
	int return_key = env->CallIntMethod(keyEventClass, getUnicodeCharMethod);
	
	env->DeleteLocalRef(keyEventClass);
	env->DeleteLocalRef(mInitialApplication);
    env->DeleteLocalRef(activityThreadClass);
	VM->DetachCurrentThread();
	
	return return_key;
}


std::string getClipboard() {
    if(!VM) return {};
    JNIEnv* env=nullptr;
    const auto state=VM->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6);
    const bool attached=state==JNI_EDETACHED;
    if(attached && VM->AttachCurrentThread(&env,nullptr)!=JNI_OK) return {};
    if(!env || (!attached && state!=JNI_OK)) return {};
    if(env->PushLocalFrame(24)<0) {
        if(env->ExceptionCheck()) env->ExceptionClear();
        if(attached) VM->DetachCurrentThread();return {};
    }
    auto value=[&]() -> std::string {
        auto type=env->FindClass("android/app/ActivityThread");if(!type) return {};
        auto current=env->GetStaticMethodID(type,"currentApplication","()Landroid/app/Application;");if(!current) return {};
        auto application=env->CallStaticObjectMethod(type,current);if(!application || env->ExceptionCheck()) return {};
        auto context=env->GetObjectClass(application);
        auto service=env->GetMethodID(context,"getSystemService","(Ljava/lang/String;)Ljava/lang/Object;");if(!service) return {};
        auto name=env->NewStringUTF("clipboard");
        auto clipboard=env->CallObjectMethod(application,service,name);if(!clipboard || env->ExceptionCheck()) return {};
        auto manager=env->GetObjectClass(clipboard);
        auto get=env->GetMethodID(manager,"getText","()Ljava/lang/CharSequence;");if(!get) return {};
        auto text=env->CallObjectMethod(clipboard,get);if(!text || env->ExceptionCheck()) return {};
        auto sequence=env->GetObjectClass(text);auto toString=env->GetMethodID(sequence,"toString","()Ljava/lang/String;");if(!toString) return {};
        auto string=static_cast<jstring>(env->CallObjectMethod(text,toString));if(!string || env->ExceptionCheck()) return {};
        const char* chars=env->GetStringUTFChars(string,nullptr);if(!chars) return {};
        std::string result(chars);env->ReleaseStringUTFChars(string,chars);return result;
    }();
    if(env->ExceptionCheck()) env->ExceptionClear();
    env->PopLocalFrame(nullptr);if(attached) VM->DetachCurrentThread();return value;
}

static bool BuildLicenseSerial(const char *userKey, std::string &serial) {
    if (!VM || !userKey) return false;
    JNIEnv *env = nullptr;
    const jint status = VM->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
    const bool attached = status == JNI_EDETACHED;
    if (attached && VM->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
    if (!attached && status != JNI_OK) return false;
    if (!env) return false;
    if (env->PushLocalFrame(32) < 0) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (attached) VM->DetachCurrentThread();
        return false;
    }
    const bool success = [&]() -> bool {
        const auto copyString = [&](jstring text, std::string &out) -> bool {
            if (!text || env->ExceptionCheck()) return false;
            const char *value = env->GetStringUTFChars(text, nullptr);
            if (!value) return false;
            out = value;
            env->ReleaseStringUTFChars(text, value);
            return !env->ExceptionCheck();
        };
        jclass threadClass = env->FindClass("android/app/ActivityThread");
        if (!threadClass) return false;
        jfieldID threadField = env->GetStaticFieldID(threadClass, "sCurrentActivityThread", "Landroid/app/ActivityThread;");
        if (!threadField) return false;
        jobject thread = env->GetStaticObjectField(threadClass, threadField);
        jfieldID appField = env->GetFieldID(threadClass, "mInitialApplication", "Landroid/app/Application;");
        if (!thread || !appField) return false;
        jobject application = env->GetObjectField(thread, appField);
        jclass contextClass = env->FindClass("android/content/Context");
        if (!application || !contextClass) return false;
        jmethodID resolverMethod = env->GetMethodID(contextClass, "getContentResolver", "()Landroid/content/ContentResolver;");
        if (!resolverMethod) return false;
        jobject resolver = env->CallObjectMethod(application, resolverMethod);
        jclass secureClass = env->FindClass("android/provider/Settings$Secure");
        if (!resolver || !secureClass || env->ExceptionCheck()) return false;
        jmethodID getString = env->GetStaticMethodID(secureClass, "getString", "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;");
        if (!getString) return false;
        jstring androidIdKey = env->NewStringUTF("android_id");
        if (!androidIdKey) return false;
        auto androidId = static_cast<jstring>(env->CallStaticObjectMethod(secureClass, getString, resolver, androidIdKey));
        jclass buildClass = env->FindClass("android/os/Build");
        if (!buildClass || env->ExceptionCheck()) return false;
        jfieldID modelField = env->GetStaticFieldID(buildClass, "MODEL", "Ljava/lang/String;");
        jfieldID brandField = env->GetStaticFieldID(buildClass, "BRAND", "Ljava/lang/String;");
        if (!modelField || !brandField) return false;
        auto model = static_cast<jstring>(env->GetStaticObjectField(buildClass, modelField));
        auto brand = static_cast<jstring>(env->GetStaticObjectField(buildClass, brandField));
        std::string androidIdValue, modelValue, brandValue;
        if (!copyString(androidId, androidIdValue) || androidIdValue.empty() ||
            !copyString(model, modelValue) || !copyString(brand, brandValue)) return false;
        const std::string seed = std::string(userKey) + androidIdValue + modelValue + brandValue;
        jclass uuidClass = env->FindClass("java/util/UUID");
        if (!uuidClass) return false;
        jmethodID fromBytes = env->GetStaticMethodID(uuidClass, "nameUUIDFromBytes", "([B)Ljava/util/UUID;");
        jmethodID toString = env->GetMethodID(uuidClass, "toString", "()Ljava/lang/String;");
        if (!fromBytes || !toString || seed.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) return false;
        jbyteArray bytes = env->NewByteArray(static_cast<jsize>(seed.size()));
        if (!bytes) return false;
        env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(seed.size()), reinterpret_cast<const jbyte *>(seed.data()));
        if (env->ExceptionCheck()) return false;
        jobject uuid = env->CallStaticObjectMethod(uuidClass, fromBytes, bytes);
        if (!uuid || env->ExceptionCheck()) return false;
        auto value = static_cast<jstring>(env->CallObjectMethod(uuid, toString));
        const bool valid=copyString(value, serial) && !serial.empty();
        if(valid) {DeviceID=androidIdValue;DeviceModel=modelValue;DeviceBrand=brandValue;}
        return valid;
    }();
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->PopLocalFrame(nullptr);
    if (attached) VM->DetachCurrentThread();
    return success;
}



std::string Login(const char* userKey) {
    if(!userKey || !*userKey) return "Enter a license key";
    const std::string input(userKey);
    const auto first=input.find_first_not_of(" \t\n\r\v\f");
    if(first==std::string::npos) return "Enter a license key";
    const auto last=input.find_last_not_of(" \t\n\r\v\f");
    const auto key=input.substr(first,last-first+1);
    if(key.size()>128) return "License key is too long";
    std::string serial;
    if(!BuildLicenseSerial(key.c_str(),serial)) return "Unable to identify this device";
    return license::Authenticate(key,serial,license::FetchPanel);
}

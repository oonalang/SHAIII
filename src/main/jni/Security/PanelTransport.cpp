#include "PanelTransport.h"
#include "../Runtime/CurlRuntime.h"
#include "../Noctivagous/json.hpp"
#include <curl/curl.h>
#include <openssl/ssl.h>
#include <openssl/pem.h>
#include <openssl/err.h>
#include <limits>
#if defined(__ANDROID__) && !defined(SHAI_PANEL_HOST_FIXTURE)
#include <android/log.h>
#endif
#ifdef __ANDROID__
#include "../UI/UiAssetCa.h"
#include <dirent.h>
#include <cstdio>
#endif
namespace license {
namespace {
constexpr std::size_t responseLimit=16384;
std::size_t Receive(char* bytes,std::size_t size,std::size_t count,void* context) {
    auto& body=*static_cast<std::string*>(context);
    if(size && count>std::numeric_limits<std::size_t>::max()/size) return 0;
    const auto length=size*count;
    if(length>responseLimit-body.size()) return 0;
    body.append(bytes,length);return length;
}
#ifdef __ANDROID__
CURLcode Trust(CURL*,void* ssl,void*) {
    auto* context=static_cast<SSL_CTX*>(ssl);
    auto* store=context?SSL_CTX_get_cert_store(context):nullptr;
    if(!store) return CURLE_SSL_CACERT;
    std::size_t loaded=0;
    if(auto* bio=BIO_new_mem_buf(uiAssetCa,sizeof(uiAssetCa)-1)) {
        while(auto* cert=PEM_read_bio_X509(bio,nullptr,nullptr,nullptr)) {
            if(X509_STORE_add_cert(store,cert)==1) ++loaded;
            X509_free(cert);
        }
        BIO_free(bio);
    }
    for(const auto* folder:{"/apex/com.android.conscrypt/cacerts","/system/etc/security/cacerts"}) {
        auto* directory=opendir(folder);if(!directory) continue;
        while(auto* entry=readdir(directory)) {
            if(entry->d_name[0]=='.') continue;
            const auto path=std::string(folder)+"/"+entry->d_name;
            auto* file=std::fopen(path.c_str(),"rb");if(!file) continue;
            auto* cert=PEM_read_X509(file,nullptr,nullptr,nullptr);std::fclose(file);
            if(cert) {if(X509_STORE_add_cert(store,cert)==1) ++loaded;X509_free(cert);}
        }
        closedir(directory);
    }
    ERR_clear_error();
    return loaded?CURLE_OK:CURLE_SSL_CACERT;
}
#endif
std::string Reason(const nlohmann::json& value,const char* fallback) {
    if(value.is_object() && value.contains("reason") && value["reason"].is_string()) {
        const auto text=value["reason"].get<std::string>();
        if(!text.empty() && text.size()<=256 && text.find_first_of("\r\n\x1b")==std::string::npos) return text;
    }
    return fallback;
}
void ReportFailure(CURL* curl,long status,CURLcode result) {
#if defined(__ANDROID__) && !defined(SHAI_PANEL_HOST_FIXTURE)
    char* type=nullptr;
    char* peer=nullptr;
    curl_easy_getinfo(curl,CURLINFO_CONTENT_TYPE,&type);
    curl_easy_getinfo(curl,CURLINFO_PRIMARY_IP,&peer);
    const auto safe=[](const char* value) {
        std::string text;
        if(value) for(std::size_t i=0;i<96 && value[i];++i) {
            const auto ch=static_cast<unsigned char>(value[i]);
            text.push_back(ch>=32 && ch<127?static_cast<char>(ch):'?');
        }
        return text.empty()?std::string("unknown"):text;
    };
    const auto media=safe(type),address=safe(peer);
    __android_log_print(ANDROID_LOG_WARN,"SHAI-Panel","url=%s http=%ld curl=%d type=%s peer=%s",
        panelEndpoint,status,static_cast<int>(result),media.c_str(),address.c_str());
#else
    (void)curl;(void)status;(void)result;
#endif
}
}
Response ParsePanelResponse(long status,const std::string& body) {
    if(status>=500 || status==429 || status==408) return {Failure::Transient,{}, {},"SHAI panel is temporarily unavailable. Try again."};
    if(body.size()>responseLimit) return {Failure::Rejected,{}, {},"SHAI panel response is too large."};
    const auto value=nlohmann::json::parse(body,nullptr,false);
    if(!value.is_object() || !value.contains("status") || !value["status"].is_boolean()) {
        if(status==404 || status==410)
            return {Failure::Transient,{}, {},"SHAI login endpoint was not found (HTTP "+std::to_string(status)+"). Retry or contact panel support."};
        if(status>=300 && status<400)
            return {Failure::Transient,{}, {},"SHAI login endpoint redirected (HTTP "+std::to_string(status)+"). Contact panel support."};
        return {Failure::Rejected,{}, {},"SHAI panel returned an invalid response (HTTP "+std::to_string(status)+")."};
    }
    if(status!=200 || !value["status"].get<bool>())
        return {Failure::Rejected,{}, {},Reason(value,"SHAI panel rejected this request.")};
    if(!value.contains("data") || !value["data"].is_object()) return {Failure::Rejected,{}, {},"SHAI panel returned an invalid session."};
    const auto& data=value["data"];
    if(!data.contains("payload") || !data["payload"].is_string() || !data.contains("sig") || !data["sig"].is_string())
        return {Failure::Rejected,{}, {},"SHAI panel must support signed session protocol v2."};
    const auto payload=data["payload"].get<std::string>(),signature=data["sig"].get<std::string>();
    if(payload.empty() || payload.size()>1024 || signature.empty() || signature.size()>1024)
        return {Failure::Rejected,{}, {},"SHAI panel returned an invalid session."};
    return {Failure::None,payload,signature,{}};
}
Response FetchPanel(const Request& request) {
    if(!Credentials(request.key,request.serial) || !Hex(request.nonce)) return {Failure::Rejected,{}, {},"Invalid license request."};
    if(curl_runtime::Initialize()!=CURLE_OK) return {Failure::Transient,{}, {},"Unable to initialize the SHAI connection."};
    auto* curl=curl_easy_init();if(!curl) return {Failure::Transient,{}, {},"Unable to initialize the SHAI connection."};
    auto* key=curl_easy_escape(curl,request.key.c_str(),0);
    auto* serial=curl_easy_escape(curl,request.serial.c_str(),0);
    curl_slist* headers=nullptr;
    bool headersReady=true;
    for(const auto* header:{"Content-Type: application/x-www-form-urlencoded","Accept: application/json","Cache-Control: no-cache"}) {
        auto* next=curl_slist_append(headers,header);
        if(!next) {headersReady=false;break;}
        headers=next;
    }
    if(!key || !serial || !headersReady) {
        curl_free(key);curl_free(serial);curl_slist_free_all(headers);curl_easy_cleanup(curl);
        return {Failure::Transient,{}, {},"Unable to prepare the SHAI connection."};
    }
    const auto fields=std::string("protocol=2&game=")+audience+"&build="+build+"&user_key="+key+"&serial="+serial+"&nonce="+request.nonce;
    curl_free(key);curl_free(serial);std::string body;
    curl_easy_setopt(curl,CURLOPT_URL,panelEndpoint);
#if LIBCURL_VERSION_NUM >= 0x075500
    curl_easy_setopt(curl,CURLOPT_PROTOCOLS_STR,"https");
#else
    curl_easy_setopt(curl,CURLOPT_PROTOCOLS,long(CURLPROTO_HTTPS));
#endif
    curl_easy_setopt(curl,CURLOPT_POST,1L);curl_easy_setopt(curl,CURLOPT_POSTFIELDS,fields.c_str());
    curl_easy_setopt(curl,CURLOPT_POSTFIELDSIZE,static_cast<long>(fields.size()));
    curl_easy_setopt(curl,CURLOPT_HTTPHEADER,headers);
    curl_easy_setopt(curl,CURLOPT_HTTP_VERSION,long(CURL_HTTP_VERSION_1_1));
    curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,Receive);curl_easy_setopt(curl,CURLOPT_WRITEDATA,&body);
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
#ifdef __ANDROID__
#ifndef SHAI_PANEL_HOST_FIXTURE
    curl_easy_setopt(curl,CURLOPT_CAINFO,static_cast<const char*>(nullptr));
    curl_easy_setopt(curl,CURLOPT_CAPATH,static_cast<const char*>(nullptr));
#endif
    curl_easy_setopt(curl,CURLOPT_SSL_CTX_FUNCTION,Trust);
#endif
    curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,0L);
    curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,8L);curl_easy_setopt(curl,CURLOPT_TIMEOUT,20L);
    curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);curl_easy_setopt(curl,CURLOPT_USERAGENT,"SHAI/1.1");
    const auto result=curl_easy_perform(curl);long status=0;curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);
    auto response=result==CURLE_OK?ParsePanelResponse(status,body):
        Response{Failure::Transient,{}, {},std::string("SHAI connection failed: ")+curl_easy_strerror(result)};
    if(response.failure!=Failure::None) ReportFailure(curl,status,result);
    curl_slist_free_all(headers);curl_easy_cleanup(curl);
    return response;
}
}

#pragma once
#include <curl/curl.h>

namespace curl_runtime {
inline CURLcode Initialize() noexcept {
    static const auto result=curl_global_init(CURL_GLOBAL_DEFAULT);
    return result;
}
}

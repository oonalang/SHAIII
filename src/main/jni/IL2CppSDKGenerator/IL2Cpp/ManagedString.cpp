#include "Il2Cpp.h"
#include "../../Runtime/ManagedRead.h"

const char* Il2CppString::CString() {
    thread_local std::string result;
    result=managed_read::String(reinterpret_cast<std::uintptr_t>(this));
    return result.c_str();
}

const wchar_t* Il2CppString::WCString() {
    thread_local std::wstring result;
    result.clear();
    const auto input=managed_read::String16(reinterpret_cast<std::uintptr_t>(this));
    if constexpr(sizeof(wchar_t)==2) result.assign(input.begin(),input.end());
    else managed_read::Codepoints(input,[&](std::uint32_t code) {result.push_back(static_cast<wchar_t>(code));});
    return result.c_str();
}

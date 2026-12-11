#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <link.h>

namespace native_profile {
struct CodeCheck {
    const char* failure;
    std::uintptr_t rva;
    std::array<unsigned char,16> expected;
};
enum class ValidationResult { Ready, ModuleUnavailable, InvalidProfile };
bool MatchesBuildIdNote(const unsigned char* data,std::size_t size) noexcept;
bool RequiresExactRuntimePrefix(std::uintptr_t rva) noexcept;
ValidationResult ValidateModule(std::uintptr_t base,const ElfW(Phdr)* segments,
    std::size_t segmentCount,const CodeCheck* checks,std::size_t count,const char*& failure) noexcept;
bool ValidateEntrypoints(std::uintptr_t base,const CodeCheck* checks,
    std::size_t count,const char*& failure) noexcept;
bool ReadSelf(std::uintptr_t address,void* output,std::size_t size) noexcept;
}

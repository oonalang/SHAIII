#include "NativeProfile.h"
#include <cstring>
#include <limits>
#include <link.h>

namespace native_profile {
bool MatchesBuildIdNote(const unsigned char* data, std::size_t size) noexcept {
    constexpr unsigned char expected[]{0x05,0x6d,0x63,0x90,0xcc,0x71,0x28,0x65};
    if (!data) return false;
    std::size_t offset = 0;
    while (size - offset >= 12) {
        std::uint32_t nameSize = 0, valueSize = 0, type = 0;
        std::memcpy(&nameSize, data + offset, 4);
        std::memcpy(&valueSize, data + offset + 4, 4);
        std::memcpy(&type, data + offset + 8, 4);
        offset += 12;
        const std::uint64_t paddedName = (std::uint64_t{nameSize} + 3) & ~std::uint64_t{3};
        const std::uint64_t paddedValue = (std::uint64_t{valueSize} + 3) & ~std::uint64_t{3};
        if (paddedName > size - offset || paddedValue > size - offset - paddedName)
            return false;
        if (nameSize == 4 && valueSize == sizeof(expected) && type == 3 &&
            std::memcmp(data + offset, "GNU\0", 4) == 0 &&
            std::memcmp(data + offset + paddedName, expected, sizeof(expected)) == 0)
            return true;
        offset += static_cast<std::size_t>(paddedName + paddedValue);
    }
    return false;
}

namespace {
bool Range(const ElfW(Phdr)* segments, std::size_t count, std::uintptr_t rva,
           std::size_t size, unsigned permissions) noexcept {
    if (!segments) return false;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& segment = segments[i];
        if (segment.p_type == PT_LOAD && (segment.p_flags & permissions) == permissions &&
            rva >= segment.p_vaddr && rva - segment.p_vaddr <= segment.p_memsz &&
            size <= segment.p_memsz - (rva - segment.p_vaddr)) return true;
    }
    return false;
}

#if defined(__ANDROID__) && defined(__aarch64__) && !defined(STUDIO_STANDALONE_PREVIEW)
struct Validation {
    std::uintptr_t base;
    const CodeCheck* requested;
    std::size_t count;
    ValidationResult result = ValidationResult::ModuleUnavailable;
    const char* failure = "Waiting for the game library loader";
};
int Validate(dl_phdr_info* info, std::size_t, void* argument) noexcept {
    auto& state = *static_cast<Validation*>(argument);
    if (!info || !info->dlpi_name || info->dlpi_addr != state.base) return 0;
    const auto slash = std::strrchr(info->dlpi_name, '/');
    if (std::strcmp(slash ? slash + 1 : info->dlpi_name, "libunity.so") != 0) return 0;
    state.result = ValidateModule(state.base, info->dlpi_phdr,
        info->dlpi_phnum, state.requested, state.count, state.failure);
    return 1;
}
#endif
}

ValidationResult ValidateModule(
        std::uintptr_t base, const ElfW(Phdr)* segments, std::size_t segmentCount,
        const CodeCheck* requested, std::size_t count, const char*& failure) noexcept {
    failure = "Invalid native profile inputs";
    if (!base || !segments || segmentCount == 0 || !requested || count == 0)
        return ValidationResult::InvalidProfile;
    bool identity = false;
    for (std::size_t i = 0; i < segmentCount; ++i) {
        const auto& note = segments[i];
        if (note.p_type != PT_NOTE || note.p_filesz < 12 || note.p_filesz > 4096 ||
            note.p_vaddr > std::numeric_limits<std::uintptr_t>::max() - base ||
            note.p_filesz > std::numeric_limits<std::uintptr_t>::max() - base - note.p_vaddr ||
            !Range(segments, segmentCount, note.p_vaddr, note.p_filesz, PF_R)) continue;
        const auto* bytes = reinterpret_cast<const unsigned char*>(base + note.p_vaddr);
        if (MatchesBuildIdNote(bytes, note.p_filesz)) identity = true;
    }
    if (!identity) {
        failure = "Unsupported game library build ID";
        return ValidationResult::InvalidProfile;
    }
    for (std::size_t i = 0; i < count; ++i) {
        const auto& check = requested[i];
        if (check.rva > std::numeric_limits<std::uintptr_t>::max() - base ||
            check.expected.size() > std::numeric_limits<std::uintptr_t>::max() - base - check.rva ||
            !Range(segments, segmentCount, check.rva, check.expected.size(), PF_R | PF_X)) {
            failure = "Native method is outside readable executable game segments";
            return ValidationResult::InvalidProfile;
        }
        const auto* actual = reinterpret_cast<const void*>(base + check.rva);
        if (std::memcmp(actual, check.expected.data(), check.expected.size()) != 0) {
            failure = check.failure;
            return ValidationResult::InvalidProfile;
        }
    }
    failure = nullptr;
    return ValidationResult::Ready;
}

bool ValidateEntrypoints(std::uintptr_t base,
        const CodeCheck* requested, std::size_t count, const char*& failure) noexcept {
    failure = "Native profile verification unavailable";
#if defined(__ANDROID__) && defined(__aarch64__) && !defined(STUDIO_STANDALONE_PREVIEW)
    if (!base || !requested || count == 0) return false;
    Validation validation{base,requested,count};
    dl_iterate_phdr(Validate, &validation);
    failure = validation.failure;
    return validation.result == ValidationResult::Ready;
#else
    (void)base; (void)requested; (void)count;
    return false;
#endif
}

}

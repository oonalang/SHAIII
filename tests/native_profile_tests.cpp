#include "../src/main/jni/System/NativeProfile.h"
#include <array>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <sys/mman.h>

using native_profile::CodeCheck;
using native_profile::ValidationResult;

namespace {
constexpr CodeCheck checks[]{{"Shared helper anchor mismatch",
                              0x2000,
                              {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}},
                             {"Launcher transform waiting",
                              0x532DF40,
                              {16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1}}};
int assertions = 0, blockedOpens = 0;
bool loaderReady = true;
dl_phdr_info loaded{};

void Require(bool condition, const char *message) {
    ++assertions;
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

struct Module {
    static constexpr std::size_t size = 0x8B5E000;
    unsigned char *bytes;
    std::array<ElfW(Phdr), 3> segments{};
    Module()
        : bytes(static_cast<unsigned char *>(
              mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0))) {
        Require(bytes != MAP_FAILED, "synthetic shared module mapping available");
        segments[0].p_type = PT_LOAD;
        segments[0].p_flags = PF_R;
        segments[0].p_memsz = segments[0].p_filesz = 0x1000;
        segments[1].p_type = PT_LOAD;
        segments[1].p_flags = PF_R | PF_X;
        segments[1].p_vaddr = 0x1000;
        segments[1].p_memsz = segments[1].p_filesz = size - 0x1000;
        segments[2].p_type = PT_NOTE;
        segments[2].p_vaddr = 0x100;
        segments[2].p_memsz = segments[2].p_filesz = 24;
        constexpr unsigned char note[]{4,    0,    0,    0,    8,    0,    0,    0,
                                       3,    0,    0,    0,    'G',  'N',  'U',  0,
                                       0x05, 0x6d, 0x63, 0x90, 0xcc, 0x71, 0x28, 0x65};
        std::memcpy(bytes + 0x100, note, sizeof(note));
        for (const auto &check : checks)
            std::memcpy(bytes + check.rva, check.expected.data(), check.expected.size());
        loaded.dlpi_addr = base();
        loaded.dlpi_name = "/data/app/game/lib/arm64/libunity.so";
        loaded.dlpi_phdr = segments.data();
        loaded.dlpi_phnum = segments.size();
    }
    ~Module() { munmap(bytes, size); }
    std::uintptr_t base() const { return reinterpret_cast<std::uintptr_t>(bytes); }
    ValidationResult Validate(const char *&failure) const {
        return native_profile::ValidateModule(base(), segments.data(), segments.size(), checks,
                                              std::size(checks), failure);
    }
};

void NoteParsing(Module &module) {
    const auto *note = module.bytes + 0x100;
    Require(native_profile::MatchesBuildIdNote(note, 24), "pinned GNU build ID matches");
    Require(!native_profile::MatchesBuildIdNote(note, 23), "truncated GNU note rejected");
    Require(!native_profile::MatchesBuildIdNote(nullptr, 24), "missing GNU note rejected");
    std::array<unsigned char, 40> combined{};
    combined[0] = 1;
    combined[8] = 1;
    combined[12] = 'X';
    std::memcpy(combined.data() + 16, note, 24);
    Require(native_profile::MatchesBuildIdNote(combined.data(), combined.size()),
            "GNU build ID can follow another aligned note");
    combined[0] = combined[1] = combined[2] = combined[3] = 255;
    Require(!native_profile::MatchesBuildIdNote(combined.data(), combined.size()),
            "oversized note lengths rejected without overflow");
}

void ValidationPolicy(Module &module) {
    const char *reason = nullptr;
    Require(module.Validate(reason) == ValidationResult::ModuleUnavailable && reason,
            "encoded shared launcher method remains pending");
    module.bytes[checks[0].rva] ^= 1;
    Require(module.Validate(reason) == ValidationResult::InvalidProfile && reason,
            "stable helper mismatch rejects a pending module");
    module.bytes[checks[0].rva] ^= 1;
    module.bytes[checks[1].rva] ^= 1;
    Require(module.Validate(reason) == ValidationResult::Ready && !reason,
            "decoded launcher method permits shared profile validation");
    Require(native_profile::RequiresExactRuntimePrefix(checks[0].rva),
            "unlisted helpers require exact runtime prefixes");
    Require(!native_profile::RequiresExactRuntimePrefix(checks[1].rva),
            "shared launcher method waits for loader decoding");
    module.bytes[0x110] ^= 1;
    Require(module.Validate(reason) == ValidationResult::InvalidProfile,
            "unknown build ID rejected");
    module.bytes[0x110] ^= 1;
    module.segments[1].p_flags = PF_X;
    Require(module.Validate(reason) == ValidationResult::InvalidProfile,
            "unreadable executable segment rejected");
    module.segments[1].p_flags = PF_R;
    Require(module.Validate(reason) == ValidationResult::InvalidProfile,
            "nonexecutable method range rejected");
    module.segments[1].p_flags = PF_R | PF_X;
    const auto length = module.segments[1].p_memsz;
    module.segments[1].p_memsz = 0x100;
    Require(module.Validate(reason) == ValidationResult::InvalidProfile,
            "truncated executable segment rejected");
    module.segments[1].p_memsz = length;
    Require(native_profile::ValidateModule(std::numeric_limits<std::uintptr_t>::max() - 8,
                                           module.segments.data(), module.segments.size(), checks,
                                           std::size(checks),
                                           reason) == ValidationResult::InvalidProfile,
            "overflowing module addresses rejected");
    Require(native_profile::ValidateModule(0, module.segments.data(), module.segments.size(),
                                           checks, std::size(checks),
                                           reason) == ValidationResult::InvalidProfile,
            "missing module base rejected");
}

void LauncherReadiness(Module &module) {
    constexpr CodeCheck launcher[]{{"Launcher velocity waiting", 0x8B5D5D4, {1}},
                                   {"Launcher lifetime waiting", 0x6EBFCD0, {2}},
                                   {"Target transform waiting", 0x532DF40, {3}},
                                   {"Vehicle center waiting", 0x6700AF4, {4}},
                                   {"Vehicle liveness waiting", 0x670D614, {5}}};
    const char *reason = nullptr;
    for (const auto &entry : launcher) {
        std::memcpy(module.bytes + entry.rva, entry.expected.data(), entry.expected.size());
        Require(!native_profile::RequiresExactRuntimePrefix(entry.rva),
                "shared launcher method permits deferred decoding");
    }
    Require(native_profile::ValidateModule(module.base(), module.segments.data(),
                                           module.segments.size(), launcher, std::size(launcher),
                                           reason) == ValidationResult::ModuleUnavailable,
            "launcher profile waits while its methods remain encoded");
    for (const auto &entry : launcher)
        module.bytes[entry.rva] ^= 1;
    Require(native_profile::ValidateModule(module.base(), module.segments.data(),
                                           module.segments.size(), launcher, std::size(launcher),
                                           reason) == ValidationResult::Ready,
            "launcher profile validates after loader decoding");
}

void EntrypointValidation(Module &module) {
    const char *reason = nullptr;
    loaderReady = false;
    Require(
        !native_profile::ValidateEntrypoints(module.base(), checks, std::size(checks), reason) &&
            reason,
        "unavailable loader leaves shared validation pending");
    loaderReady = true;
    Require(native_profile::ValidateEntrypoints(module.base(), checks, std::size(checks), reason) &&
                !reason,
            "loaded shared module entrypoints validate");
    const auto *name = loaded.dlpi_name;
    loaded.dlpi_name = "/data/app/game/lib/arm64/other.so";
    Require(!native_profile::ValidateEntrypoints(module.base(), checks, std::size(checks), reason),
            "unrelated library cannot satisfy shared module validation");
    loaded.dlpi_name = name;
    Require(
        !native_profile::ValidateEntrypoints(module.base() + 4, checks, std::size(checks), reason),
        "unmatched module base rejected");
    module.bytes[checks[0].rva] ^= 1;
    Require(!native_profile::ValidateEntrypoints(module.base(), checks, std::size(checks), reason),
            "changed live shared anchor rejected");
    module.bytes[checks[0].rva] ^= 1;
}

void ReadableMappings(Module &module) {
    std::array<unsigned char, 16> actual{};
    const auto address = module.base() + checks[0].rva;
    Require(native_profile::ReadSelf(address, actual.data(), actual.size()),
            "loaded module reads succeed without proc fallback");
    Require(std::memcmp(actual.data(), module.bytes + checks[0].rva, actual.size()) == 0,
            "shared read copies the requested bytes");
    Require(blockedOpens == 0, "mapped reads do not open proc memory");
    module.segments[1].p_flags = PF_X;
    Require(!native_profile::ReadSelf(address, actual.data(), actual.size()) && blockedOpens == 0,
            "unreadable mapped range cannot use proc fallback");
    module.segments[1].p_flags = PF_R | PF_X;
    Require(
        !native_profile::ReadSelf(module.base() + Module::size - 4, actual.data(), actual.size()) &&
            blockedOpens == 0,
        "mapped segment boundary crossing rejected");
    Require(!native_profile::ReadSelf(1, actual.data(), actual.size()) && blockedOpens == 1,
            "denied nonmodule fallback fails cleanly");
    Require(!native_profile::ReadSelf(address, nullptr, actual.size()),
            "missing read destination rejected");
    Require(!native_profile::ReadSelf(address, actual.data(), 0), "empty read rejected");
    Require(
        !native_profile::ReadSelf(std::numeric_limits<std::uintptr_t>::max() - 2, actual.data(), 4),
        "overflowing read rejected");
}
}

extern "C" int dl_iterate_phdr(int (*callback)(dl_phdr_info *, std::size_t, void *), void *data) {
    return loaderReady ? callback(&loaded, sizeof(loaded), data) : 0;
}
extern "C" int __wrap_open(const char *, int, ...) {
    ++blockedOpens;
    errno = EACCES;
    return -1;
}
int main() {
    Module module;
    NoteParsing(module);
    ValidationPolicy(module);
    LauncherReadiness(module);
    EntrypointValidation(module);
    ReadableMappings(module);
    std::cout << "Passed " << assertions << " shared native profile checks\n";
}

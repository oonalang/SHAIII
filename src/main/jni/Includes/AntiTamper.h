#pragma once

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include <string>
#include <sys/prctl.h>
#include <unistd.h>
#include <vector>

#include "IL2CppSDKGenerator/KittyMemory/MemoryPatch.h"
#include "Includes/Utils.h"

namespace AntiTamper {

using TamperCallback = void (*)(const char* lib, uintptr_t offset, uint32_t expectedCrc, uint32_t actualCrc);

struct ProtectedEntry {
    std::string lib;
    uintptr_t offset;
    std::vector<uint8_t> expectedBytes;
    uint32_t expectedCrc;
    bool restoreOnMismatch;
};

static std::mutex g_mutex;
static std::vector<ProtectedEntry> g_entries;
static std::atomic<bool> g_running{false};
static TamperCallback g_onTamper = nullptr;

static uint32_t ComputeCrc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            uint32_t mask = -(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

static std::vector<uint8_t> ParseHexBytes(const char* hex) {
    std::vector<uint8_t> out;
    if (!hex) return out;

    while (*hex) {
        while (*hex == ' ' || *hex == '\t' || *hex == '\n' || *hex == '\r') {
            hex++;
        }
        if (!*hex || !hex[1]) break;

        char buf[3] = {hex[0], hex[1], '\0'};
        char* endPtr = nullptr;
        unsigned long val = std::strtoul(buf, &endPtr, 16);
        if (endPtr == buf) break;

        out.push_back(static_cast<uint8_t>(val & 0xFFu));
        hex += 2;
    }
    return out;
}

static std::string FormatHexBytes(const std::vector<uint8_t>& bytes) {
    std::string out;
    out.reserve(bytes.size() * 3);
    char buf[4];
    for (uint8_t b : bytes) {
        std::snprintf(buf, sizeof(buf), "%02X ", b);
        out += buf;
    }
    return out;
}

static bool IsAddressRangeReadable(uintptr_t start, size_t size) {
    if (size == 0 || start > UINTPTR_MAX - size) return false;

    FILE* fp = std::fopen("/proc/self/maps", "r");
    if (!fp) return false;

    char line[512];
    uintptr_t end = start + size;
    bool readable = false;

    while (std::fgets(line, sizeof(line), fp) != nullptr) {
        unsigned long long mapStart = 0;
        unsigned long long mapEnd = 0;
        char perms[8] = {0};

        if (std::sscanf(line, "%llx-%llx %7s", &mapStart, &mapEnd, perms) == 3) {
            if (perms[0] == 'r' &&
                start >= static_cast<uintptr_t>(mapStart) &&
                end <= static_cast<uintptr_t>(mapEnd)) {
                readable = true;
                break;
            }
        }
    }

    std::fclose(fp);
    return readable;
}

static void RegisterRangeHex(const char* lib, uintptr_t offset, const char* hex, bool restoreOnMismatch = true) {
    if (!lib || !hex) return;
    std::vector<uint8_t> bytes = ParseHexBytes(hex);
    if (bytes.empty()) return;

    uint32_t crc = ComputeCrc32(bytes.data(), bytes.size());

    std::lock_guard<std::mutex> lock(g_mutex);
    for (auto& entry : g_entries) {
        if (entry.lib == lib && entry.offset == offset) {
            entry.expectedBytes = bytes;
            entry.expectedCrc = crc;
            entry.restoreOnMismatch = restoreOnMismatch;
            return;
        }
    }

    g_entries.push_back({lib, offset, bytes, crc, restoreOnMismatch});
}

static void ApplyAndProtectHex(const char* lib, uintptr_t offset, const char* hex) {
    if (!lib || !hex) return;
    MemoryPatch::createWithHex(lib, offset, hex).Modify();
    RegisterRangeHex(lib, offset, hex, true);
}

static void CheckOnce() {
    std::vector<ProtectedEntry> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        snapshot = g_entries;
    }

    for (const auto& entry : snapshot) {
        uintptr_t base = Tools::GetBaseAddress(entry.lib.c_str());
        if (!base) continue;

        uintptr_t targetAddr = base + entry.offset;
        size_t len = entry.expectedBytes.size();
        if (len == 0 || !IsAddressRangeReadable(targetAddr, len)) continue;

        std::vector<uint8_t> current(len, 0);
        std::memcpy(current.data(), reinterpret_cast<const void*>(targetAddr), len);

        uint32_t actualCrc = ComputeCrc32(current.data(), len);
        if (actualCrc != entry.expectedCrc ||
            std::memcmp(current.data(), entry.expectedBytes.data(), len) != 0) {
            if (g_onTamper) {
                g_onTamper(entry.lib.c_str(), entry.offset, entry.expectedCrc, actualCrc);
            }
            if (entry.restoreOnMismatch) {
                std::string hexStr = FormatHexBytes(entry.expectedBytes);
                MemoryPatch::createWithHex(entry.lib.c_str(), entry.offset, hexStr.c_str()).Modify();
            }
        }
    }
}

static void* WatchdogLoop(void*) {
    usleep(500 * 1000);
    while (g_running.load()) {
        CheckOnce();
        sleep(2);
    }
    return nullptr;
}

static void Init(TamperCallback callback = nullptr) {
    bool expected = false;
    if (!g_running.compare_exchange_strong(expected, true)) {
        return;
    }

    g_onTamper = callback;
    prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);

    pthread_t worker;
    if (pthread_create(&worker, nullptr, WatchdogLoop, nullptr) == 0) {
        pthread_detach(worker);
    } else {
        g_running.store(false);
    }
}

static void Stop() {
    g_running.store(false);
}

} // Humphrey kantutero enjoy c/pal

#pragma once
#include <string>
#include <atomic>
#include <thread>
#include <chrono>
#include <random>
#include <mutex>
#include <cstring>
#include <cstdio>

#ifdef __ANDROID__
#include <sys/ptrace.h>
#include <unistd.h>
#endif

namespace AntiCrack {
    
    // ============================================================
    // Anti-Debug & Anti-Tamper
    // ============================================================
    class AntiTamper {
    private:
        static std::atomic<bool> tampered;
        static std::atomic<int> tamperCount;
        static std::chrono::steady_clock::time_point lastCheck;
        
        static bool checkPtrace() {
#ifdef __ANDROID__
            FILE* fp = fopen("/proc/self/status", "r");
            if (fp) {
                char line[256];
                while (fgets(line, sizeof(line), fp)) {
                    if (strncmp(line, "TracerPid:", 10) == 0) {
                        int pid = atoi(line + 10);
                        fclose(fp);
                        if (pid != 0) return true;
                        break;
                    }
                }
                fclose(fp);
            }
#endif
            return false;
        }
        
        static bool checkTiming() {
            volatile int dummy = 0;
            auto start = std::chrono::high_resolution_clock::now();
            for (int i = 0; i < 50000; i++) dummy++;
            auto end = std::chrono::high_resolution_clock::now();
            
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
            return duration > 5000;
        }
        
    public:
        static bool isTampered() {
            auto now = std::chrono::steady_clock::now();
            if (std::chrono::duration_cast<std::chrono::seconds>(now - lastCheck).count() < 3) {
                return tampered.load();
            }
            
            lastCheck = now;
            bool detected = checkPtrace() || checkTiming();
            
            if (detected) {
                tamperCount++;
                if (tamperCount > 3) {
                    tampered = true;
                }
            }
            
            return tampered.load();
        }
        
        static void triggerTamper() {
            tampered = true;
        }
        
        static int getTamperCount() { return tamperCount.load(); }
    };
    
    // ============================================================
    // License Manager
    // ============================================================
    class LicenseManager {
    private:
        std::atomic<bool> masterValid{false};
        std::atomic<int> totalFailures{0};
        std::mutex validatorMutex;
        std::mt19937 rng;
        
        // Hidden validation flags
        volatile uint32_t* flag1;
        volatile uint32_t* flag2;
        volatile uint32_t* flag3;
        
        uint32_t calculateChecksum() {
            uint32_t sum = 0xDEADBEEF;
            sum ^= reinterpret_cast<uintptr_t>(this);
            return sum;
        }
        
    public:
        LicenseManager() : rng(std::random_device{}()) {
            flag1 = new volatile uint32_t(0);
            flag2 = new volatile uint32_t(0);
            flag3 = new volatile uint32_t(0);
        }
        
        ~LicenseManager() {
            delete flag1;
            delete flag2;
            delete flag3;
        }
        
        void setValid(bool valid, const std::string& token = "") {
            masterValid = valid;
            uint32_t checksum = calculateChecksum();
            *flag1 = valid ? checksum : 0;
            *flag2 = valid ? ~checksum : 0;
            *flag3 = valid ? (checksum ^ 0xFFFFFFFF) : 0;
        }
        
        bool isValid() {
            if (AntiTamper::isTampered()) return false;
            
            uint32_t checksum = calculateChecksum();
            bool flagsValid = (*flag1 == checksum) &&
                              (*flag2 == ~checksum) &&
                              (*flag3 == (checksum ^ 0xFFFFFFFF));
            
            if (!flagsValid) {
                return false;
            }
            
            // Random failure injection (5% chance)
            static thread_local std::mt19937 rng(std::random_device{}());
            std::uniform_int_distribution<> dis(0, 100);
            if (masterValid.load() && dis(rng) > 95) {
                return false;
            }
            
            return masterValid.load();
        }
        
        void corrupt() {
            masterValid = false;
            *flag1 = 0xDEADBEEF;
            *flag2 = 0xDEADBEEF;
            *flag3 = 0xDEADBEEF;
            totalFailures = 100;
        }
    };
    
    // ============================================================
    // Feature Degrader (WITH ALL REQUIRED METHODS)
    // ============================================================
    class FeatureDegrader {
    private:
        std::atomic<int> degradationLevel{0};
        std::mt19937 rng;
        std::uniform_int_distribution<> dist;
        
    public:
        FeatureDegrader() : rng(std::random_device{}()), dist(0, 100) {}
        
        void setLevel(int level) {
            degradationLevel = std::min(4, std::max(0, level));
        }
        
        int getLevel() const { return degradationLevel; }
        
        void incrementLevel() {
            if (degradationLevel < 4) {
                degradationLevel++;
            }
        }
        
        float getAimbotAccuracy() {
            const float accuracies[5] = {1.0f, 0.7f, 0.4f, 0.1f, 0.0f};
            return accuracies[degradationLevel];
        }
        
        float getESPDistance() {
            const float distances[5] = {1.0f, 0.8f, 0.5f, 0.2f, 0.0f};
            return distances[degradationLevel];
        }
        
        // ADDED: getWallhackOpacity - returns opacity multiplier
        float getWallhackOpacity() {
            const float opacities[5] = {1.0f, 0.9f, 0.7f, 0.3f, 0.0f};
            return opacities[degradationLevel];
        }
        
        // ADDED: addAimbotError - adds error to aimbot target
        struct Vector3 {
            float x, y, z;
        };
        
        Vector3 addAimbotError(const Vector3& target, float distance) {
            Vector3 result = target;
            
            if (degradationLevel == 0) return result;
            
            // Calculate error based on degradation level and distance
            float errorBase = degradationLevel * 0.15f;
            float error = errorBase * (distance / 500.0f);
            
            std::uniform_real_distribution<> errorDist(-error, error);
            
            result.x += errorDist(rng);
            result.y += errorDist(rng) * 0.5f;
            result.z += errorDist(rng);
            
            return result;
        }
        
        bool shouldFeatureWork() {
            const int failRates[5] = {0, 10, 25, 50, 100};
            int failRate = failRates[degradationLevel];
            if (failRate == 0) return true;
            if (failRate == 100) return false;
            return dist(rng) > failRate;
        }
    };
    
    // ============================================================
    // Global Instances
    // ============================================================
    static AntiTamper g_AntiTamper;
    static LicenseManager g_LicenseManager;
    static FeatureDegrader g_FeatureDegrader;
    
    // ============================================================
    // Initialization
    // ============================================================
    inline void Initialize() {
        static std::thread validationThread([]() {
            while (true) {
                std::this_thread::sleep_for(std::chrono::seconds(15));
                
                if (!g_LicenseManager.isValid()) {
                    g_FeatureDegrader.incrementLevel();
                }
                
                if (g_AntiTamper.isTampered()) {
                    g_LicenseManager.corrupt();
                    g_FeatureDegrader.setLevel(4);
                }
            }
        });
        validationThread.detach();
    }
    
} // namespace AntiCrack

// Global atomic for backward compatibility
extern std::atomic<bool> g_LicenseValid;

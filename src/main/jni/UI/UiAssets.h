#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ui_assets {
inline constexpr std::size_t videoLimit = 32u * 1024u * 1024u;
struct Settings {
    bool useLauncherVideo = true;
    std::string videoUrl, logoUrl, brandLogoUrl, brandLabel = "EXTREME";
};
struct Pixels {
    int width = 0, height = 0, frames = 1, columns = 1, frameSize = 64;
    double duration = 0;
    std::vector<unsigned char> rgba;
};
struct Snapshot {
    Settings settings;
    std::string resolvedVideo;
    std::shared_ptr<const Pixels> video, logo, brandLogo;
};
bool ValidUrl(const std::string& url, bool video);
bool Parse(const std::string& json, Settings& settings);
std::string LauncherVideo(const std::string& json, bool* valid = nullptr);
int FrameAt(const Pixels& image, double elapsed);
std::shared_ptr<const Snapshot> Read();
void Publish(std::shared_ptr<const Snapshot> snapshot);
void Poll(void* javaVm, bool visible);
}

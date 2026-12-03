#include "../src/main/jni/UI/UiAssets.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
int main() {
    using namespace ui_assets;
    assert(ValidUrl("https://i.imgur.com/mlqmE7H.mp4",true));
    assert(ValidUrl("https://cdn.example.com/logo.PNG?v=2",false));
    for(const auto* url:{"http://example.com/a.mp4","https://u:p@example.com/a.mp4","https://example.com:443/a.mp4",
        "https://example.com/a.mp4#x","https://example.com/a.mp4\n","https://example.com/a.html"}) assert(!ValidUrl(url,true));
    Settings settings;
    assert(Parse("{\"schema\":1,\"use_launcher_video\":true,\"brand_label\":\"EXTREME\"}",settings));
    assert(settings.useLauncherVideo && settings.brandLabel=="EXTREME");
    assert(!Parse("{\"schema\":2}",settings));
    assert(!Parse("{\"schema\":1,\"brand_label\":\"<script>\"}",settings));
    assert(!Parse("{\"schema\":1,\"logo_image_url\":\"javascript:alert(1)\"}",settings));
    assert(!Parse("{\"schema\":1,\"use_launcher_video\":\"yes\"}",settings));
    assert(LauncherVideo("{\"video\":{\"url\":\"https://i.imgur.com/mlqmE7H.mp4\"}}") == "https://i.imgur.com/mlqmE7H.mp4");
    assert(LauncherVideo("{\"video\":{\"url\":\"http://example.com/a.mp4\"}}").empty());
    assert(LauncherVideo(std::string(65537,'x')).empty());
    bool valid=false;
    assert(LauncherVideo("{\"video\":{\"url\":\"\"}}",&valid).empty() && valid);
    assert(LauncherVideo("{\"error\":\"unavailable\"}",&valid).empty() && !valid);
    Pixels clip;clip.frames=132;clip.duration=16.5;
    assert(FrameAt(clip,0)==0 && FrameAt(clip,8.25)==66 && FrameAt(clip,16.5)==0);
    assert(FrameAt(clip,-1)==0 && FrameAt(clip,std::numeric_limits<double>::infinity())==0);
    auto snapshot=std::make_shared<Snapshot>();snapshot->settings.brandLabel="NEW BRAND";
    Publish(snapshot);assert(Read()->settings.brandLabel=="NEW BRAND");
    std::puts("UI assets: HTTPS/type validation, manifest types, launcher inheritance, bounded metadata, full-duration looping and atomic snapshots passed");
}

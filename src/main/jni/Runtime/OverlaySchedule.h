#pragma once
#include <cmath>
#include <cstdint>

namespace overlay_runtime {
struct Schedule {
    double last=-1;
    int width=0,height=0;
    std::uintptr_t context=0,surface=0;
    bool low=false;
    bool Due(double now,int w,int h,std::uintptr_t ctx,std::uintptr_t target,bool urgent=false,bool reduced=false) {
        if(!std::isfinite(now) || w<=0 || h<=0) return false;
        const bool force=last<0 || now<last || width!=w || height!=h || context!=ctx || surface!=target || low!=reduced || urgent;
        if(!force && now-last+1.e-9<1./(reduced?240.:360.)) return false;
        last=now;width=w;height=h;context=ctx;surface=target;low=reduced;return true;
    }
};
struct Timing {
    double start=-1,last=-1;
    std::uint64_t frames=0;
    float fps=0;
    bool Observe(double now) {
        if(!std::isfinite(now)) return false;
        if(start<0 || now<last || (last>=0 && now-last>2.)) {
            const bool changed=fps!=0;
            start=last=now;frames=0;fps=0;return changed;
        }
        ++frames;last=now;
        const double elapsed=now-start;
        if(elapsed<.5) return false;
        fps=static_cast<float>(frames/elapsed);start=now;frames=0;return true;
    }
};
}

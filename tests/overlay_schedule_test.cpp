#include "../src/main/jni/Runtime/OverlaySchedule.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <initializer_list>

int main() {
    for(const int rate:{60,90,120,144,165,240,360,1000,99999}) {
        overlay_runtime::Schedule schedule;
        overlay_runtime::Timing timing;
        int builds=0;
        for(int frame=0;frame<=rate;++frame) {
            const double now=double(frame)/rate;
            timing.Observe(now);
            builds+=schedule.Due(now,2340,1080,1,2);
        }
        assert(std::fabs(timing.fps-rate)<rate*.01f+1);
        if(rate<=360) assert(builds==rate+1);
        else assert(builds<=361 && builds>=180);
    }
    overlay_runtime::Schedule schedule;
    assert(schedule.Due(0,1280,576,1,2));
    assert(!schedule.Due(.0001,1280,576,1,2));
    assert(schedule.Due(.0002,1280,576,1,2,true));
    assert(schedule.Due(.0003,576,1280,1,2));
    assert(schedule.Due(.0004,576,1280,2,2));
    assert(schedule.Due(.0005,576,1280,2,3));
    assert(schedule.Due(.0006,576,1280,2,3,false,true));
    assert(!schedule.Due(.004,576,1280,2,3,false,true));
    assert(schedule.Due(.006,576,1280,2,3,false,true));
    assert(schedule.Due(.001,576,1280,2,3,false,true));
    assert(!schedule.Due(std::numeric_limits<double>::quiet_NaN(),576,1280,2,3));
    assert(!schedule.Due(1,0,1280,2,3));
    overlay_runtime::Timing timing;
    for(int i=0;i<=1000;++i) timing.Observe(i*.001);
    assert(std::fabs(timing.fps-1000)<1);
    timing.Observe(.1);assert(timing.fps==0);
    timing.Observe(10);assert(timing.fps==0);
    std::puts("Overlay schedule: high refresh, bounded layout work, immediate input/rotation/context updates, reduced mode, clock reset and independent measured swap FPS passed");
}

#include "../src/main/jni/Runtime/CurlRuntime.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <thread>
#include <vector>

static std::atomic<int> calls{0};
static CURLcode expected=CURLE_OK;
CURLcode CurlWorkerInitialize();
extern "C" CURLcode __wrap_curl_global_init(long flags) {
    assert(flags==CURL_GLOBAL_DEFAULT);
    ++calls;
    std::this_thread::yield();
    return expected;
}
int main(int argc,char**) {
    if(argc>1) expected=CURLE_FAILED_INIT;
    std::atomic<bool> start{false};
    std::vector<std::thread> workers;
    for(int i=0;i<32;++i) workers.emplace_back([&,i] {
        while(!start.load(std::memory_order_acquire)) std::this_thread::yield();
        for(int repeat=0;repeat<100;++repeat)
            assert((i%2?CurlWorkerInitialize():curl_runtime::Initialize())==expected);
    });
    start.store(true,std::memory_order_release);
    for(auto& worker:workers) worker.join();
    assert(calls.load()==1);
    std::puts("Shared libcurl startup: concurrent callers in separate translation units initialize exactly once and share failure state");
}

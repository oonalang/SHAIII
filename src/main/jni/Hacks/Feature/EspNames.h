#pragma once
#include "EspSnapshot.h"
#include <unordered_map>

namespace esp_names {
struct Entry {
    esp_snapshot::Address info=0;
    std::string text;
    double read=-1,seen=0;
    const void* font=nullptr;
    float size=0,width=-1;
};
class Cache {
    std::unordered_map<esp_snapshot::Address,Entry> entries_;
    esp_snapshot::Address match_=0,local_=0;
    double time_=0,nextPrune_=0;
    bool low_=false;
    double interval_=.5;
    std::size_t limit_=192;
public:
    void Begin(esp_snapshot::Address match,esp_snapshot::Address local,double now,bool low=false) {
        if(match_!=match || local_!=local || !std::isfinite(now) || now<time_ || low_!=low) {entries_.clear();nextPrune_=0;}
        low_=low;interval_=low?1:.5;limit_=low?96:192;
        match_=match;local_=local;time_=std::isfinite(now)?now:0;
        if(entries_.bucket_count()<512) entries_.reserve(512);
        if(time_>=nextPrune_) {
            for(auto at=entries_.begin();at!=entries_.end();) {
                if(time_-at->second.seen>2) at=entries_.erase(at);else ++at;
            }
            nextPrune_=time_+1;
        }
    }
    template<class Read> const std::string& Get(esp_snapshot::Address pawn,const esp_snapshot::Pawn& state,Read read) {
        if(entries_.size()>=512 && entries_.find(pawn)==entries_.end()) entries_.clear();
        auto& entry=entries_[pawn];
        if(entry.info!=state.playerInfo || entry.read<0 || time_-entry.read>=interval_ || time_<entry.read) {
            auto next=read(state);
            if(next.empty()) next="UNKNOWN";
            if(next.size()>limit_) {
                auto end=limit_;
                while(end>0 && (static_cast<unsigned char>(next[end])&0xc0)==0x80) --end;
                next.resize(end);
            }
            if(next!=entry.text) {entry.text=std::move(next);entry.width=-1;}
            entry.info=state.playerInfo;entry.read=time_;
        }
        entry.seen=time_;return entry.text;
    }
    template<class Measure> float Width(esp_snapshot::Address pawn,const void* font,float size,Measure measure) {
        auto& entry=entries_.at(pawn);
        if(entry.font!=font || entry.size!=size || entry.width<0) {
            entry.font=font;entry.size=size;entry.width=measure(entry.text);
        }
        return entry.width;
    }
    void Clear() {if(!entries_.empty()) entries_.clear();match_=local_=0;time_=nextPrune_=0;}
    std::size_t Size() const {return entries_.size();}
};
}

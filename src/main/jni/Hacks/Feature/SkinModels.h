#pragma once
#include "../../Runtime/ManagedRead.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <mutex>
#include <unordered_map>
#include <vector>

namespace skin_models {
using Address=std::uintptr_t;
struct Resource {
    std::uint16_t UIMiniSpriteNameIndex,UISmallSpriteNameIndex,UISpriteNameIndex,UISquareSpriteNameIndex;
    int FxAssetID,ID,InventoryModelID,ModelAssetIDRaw;
    std::uint64_t AvatarModelID;
};
static_assert(sizeof(Resource)==0x20);
inline bool Apply(Address object,const Resource& source) {
    if(source.InventoryModelID<=0 && source.ModelAssetIDRaw<=0) return false;
    Resource before{};
    if(!managed_read::Read(object,0x10,before)) return false;
    auto next=source;next.ID=before.ID;
    if(next.FxAssetID<=0) next.FxAssetID=before.FxAssetID;
    if(next.InventoryModelID<=0) next.InventoryModelID=before.InventoryModelID;
    if(next.ModelAssetIDRaw<=0) next.ModelAssetIDRaw=before.ModelAssetIDRaw;
    if(!next.AvatarModelID) next.AvatarModelID=before.AvatarModelID;
    return object<=std::numeric_limits<Address>::max()-0x10 &&
        managed_read::Copy(reinterpret_cast<Address>(&next),reinterpret_cast<void*>(object+0x10),sizeof(next));
}
struct Link {Address object;int selected;};
inline std::mutex stateMutex,installationMutex;
inline std::unordered_map<int,Link> selected;
using Getter=int(*)(void*,const void*);
inline Getter original=nullptr;
inline bool installed=false;
inline Address verifiedBase=0;
inline void Register(const std::vector<int>& resources,Address object,int id) {
    Resource source{};
    if(!managed_read::Read(object,0x10,source) || source.ID!=id ||
        (source.InventoryModelID<=0 && source.ModelAssetIDRaw<=0)) return;
    std::lock_guard<std::mutex> lock(stateMutex);
    for(const auto key:resources) if(key>0) selected[key]={object,id};
}
inline int Model(void* object,const void* metadata) {
    if(!original) return 0;
    Link link{};
    Resource source{};
    if(object && license::Allows(license::Capability::Features) &&
        managed_read::Read(reinterpret_cast<Address>(object),0x10,source)) {
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            const auto found=selected.find(source.ID);
            if(found!=selected.end()) link=found->second;
        }
        Resource target{};
        if(link.object && link.object!=reinterpret_cast<Address>(object) &&
            managed_read::Read(link.object,0x10,target) && target.ID==link.selected) {
            const int model=original(reinterpret_cast<void*>(link.object),metadata);
            if(model>0) return model;
        }
    }
    return original(object,metadata);
}
inline bool Install(Address base) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(installed) return base==verifiedBase;
    const PhantomTrigger::NativeProfileDetail::CodeCheck check{
        "Item-resource model getter differs",0x8146024,{0xfe,0x0f,0x1d,0xf8,0xf6,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9,0x54,0x9b,0x03,0xb0}};
    const char* reason=nullptr;
    if(!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,&check,1,reason)) return false;
    installed=DobbyHook(reinterpret_cast<void*>(base+check.rva),reinterpret_cast<void*>(Model),reinterpret_cast<void**>(&original))==0 && original;
    if(installed) verifiedBase=base;
    return installed;
}
}

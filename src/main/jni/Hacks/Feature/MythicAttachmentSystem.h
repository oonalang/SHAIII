#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>


std::unordered_map<int, int> activeWeaponSkins;
std::unordered_map<int, std::array<int, 31>> activeMythicAttachments;
inline std::recursive_mutex mythicStateMutex;
inline std::unordered_map<std::uintptr_t,uint> attachmentOwners;
inline std::unordered_map<int,int> mythicWeaponOwners,activeNativeSkins;
std::unordered_map<uint64_t, int> runtimeAttachResolveCache;
std::unordered_map<uint64_t, bool> loadoutPreviewTiles;
std::unordered_map<uint, int> attachmentTypeCache;
std::unordered_map<uint64_t, void*> weaponPartConfCache;
size_t attachTypeIndexed = 0;
size_t partConfIndexed = 0;

std::vector<void*> weaponPartAssetInstance;
std::vector<void*> weaponSkinConfigInstance;
std::vector<void*> attachmentConfInstance;
inline std::mutex mythicCollectorMutex;

inline void CollectWeaponSkinConfig(void* instance) {
    if (!instance) return;
    std::lock_guard<std::mutex> lock(mythicCollectorMutex);
    if (std::find(weaponSkinConfigInstance.begin(), weaponSkinConfigInstance.end(), instance) == weaponSkinConfigInstance.end())
        weaponSkinConfigInstance.push_back(instance);
}

inline std::vector<void*> SnapshotWeaponSkinConfigs() {
    std::lock_guard<std::mutex> lock(mythicCollectorMutex);
    return weaponSkinConfigInstance;
}
inline std::size_t WeaponSkinConfigCount() {
    std::lock_guard<std::mutex> lock(mythicCollectorMutex);
    return weaponSkinConfigInstance.size();
}

inline std::vector<void*> SnapshotWeaponPartAssets() {
    std::lock_guard<std::mutex> lock(mythicCollectorMutex);
    return weaponPartAssetInstance;
}


uintptr_t WeaponPartAssetAddress = 0x85DC834;


uintptr_t WeaponSkinAddress = 0x85E3010;
uintptr_t AttachmentConfAddress = 0x80E0580;
uintptr_t AttachmentGroupNewCtorAddress = 0xA37BF64;
uintptr_t AttachmentGroupNewItemCtorAddress = 0xA37C3A0;
uintptr_t AttachmentGroupNewGetColorIdAddress = 0xA37C720;
uintptr_t BRWeaponAttachItemDataCtorAddress = 0x941B648;
uintptr_t AttachItemCtorAddress = 0xACA2378;
uintptr_t AttachItemSetDataAddress = 0xACA23BC;
uintptr_t AttachItemSetMythicSkinIdAddress = 0xACA2704;
uintptr_t AttachItemCopyEquippedAddress = 0xACA2768;
uintptr_t AttachItemGetModelAttachIdAddress = 0xACA3004;
uintptr_t AttachSkinDataCtorAddress = 0xA37CABC;
uintptr_t LoadoutAttachItemSetDataAddress = 0xC49E9C4;
uintptr_t WeaponInitPartAddress = 0x550B9E4;


inline void (*orig_AttachmentGroupNew_Ctor)(
    void* instance,
    uint attachId,
    int attachSkinId,
    uint mythicSkinId,
    uint weaponId,
    int ownState,
    bool enableReddot,
    bool isAttachTypeTrans,
    bool isPreConditionSatisfied) = nullptr;

inline void (*orig_AttachmentGroupNew_ItemCtor)(
    void* instance,
    void* attachItem,
    uint weaponId,
    int ownState,
    bool enableReddot,
    bool isAttachTypeTrans,
    bool isPreConditionSatisfied) = nullptr;

inline int (*orig_AttachmentGroupNew_GetColorId)(void* instance) = nullptr;

inline void (*orig_BRWeaponAttachItemData_Ctor)(
    void* instance,
    uint weaponActorId,
    uint attachId,
    int index,
    uint mythicId,
    int attachSkinId,
    bool disable,
    uint dmzItemId) = nullptr;

inline void (*orig_AttachItem_Ctor)(
    void* instance,
    uint itemId,
    int skinId,
    uint mythicSkinId) = nullptr;

inline void (*orig_AttachItem_SetData)(
    void* instance,
    uint itemId,
    int skinId,
    uint mythicSkinId) = nullptr;

inline void (*orig_AttachItem_SetMythicSkinID)(
    void* instance,
    int skinId,
    uint mythicSkinId) = nullptr;

inline void (*orig_AttachItem_CopyEquipped)(
    void* instance,
    void* item) = nullptr;

inline uint (*orig_AttachItem_GetModelAttachId)(void* instance) = nullptr;

inline void (*orig_AttachSkinData_Ctor)(
    void* instance,
    uint blueprintWeaponId,
    int skinId,
    uint mythicSkinId) = nullptr;

inline void (*orig_LoadoutAttachItem_SetData)(
    void* instance,
    void* attachInfo,
    void* panel) = nullptr;

inline void* (*orig_Weapon_InitPart)(
    void* instance,
    void* partInfo,
    bool autoActivate,
    bool independent) = nullptr;


inline bool AttachPtr(const void* ptr)
{

    return (uintptr_t)ptr >= 0x10000;
}

inline void IndexAttachmentTypes()
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    std::lock_guard<std::mutex> lock(mythicCollectorMutex);
    if (attachmentConfInstance.size() < attachTypeIndexed) {
        attachmentTypeCache.clear();
        attachTypeIndexed = 0;
    }

    for (; attachTypeIndexed < attachmentConfInstance.size(); ++attachTypeIndexed) {
        void* conf = attachmentConfInstance[attachTypeIndexed];
        if (!AttachPtr(conf))
            continue;

        const uint id = *(uint*)((uintptr_t)conf + 0x68);
        if (id > 0)
            attachmentTypeCache[id] = *(uint8_t*)((uintptr_t)conf + 0x40);
    }
}

inline int GetAttachmentType(uint attachId)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    IndexAttachmentTypes();

    auto found = attachmentTypeCache.find(attachId);
    return found != attachmentTypeCache.end() ? found->second : 0;
}

inline const std::array<int, 9>& MythicAttachTypes()
{

    static const std::array<int, 9> types = {1, 2, 3, 4, 5, 6, 7, 8, 10};
    return types;
}

inline int AttachSlotForType(int attachType)
{
    const auto& types = MythicAttachTypes();
    for (int i = 0; i < (int)types.size(); ++i) {
        if (types[i] == attachType)
            return i;
    }

    return -1;
}

inline bool IsRealMythicAttachSkin(uint mythicId)
{
    return mythicId >= 600000000 && mythicId < 700000000;
}

inline int RealMythicFromArray(Array<int>* ids, int slot)
{
    const int len = AttachPtr(ids) ? ids->getLength() : 0;
    if (slot < 0 || len <= slot+1 || len > 64)
        return 0;


    const int mythicId = ids->m_Items[slot + 1];
    return IsRealMythicAttachSkin((uint)mythicId) ? mythicId : 0;
}

inline int RealMythicForType(Array<int>* ids, int attachType)
{
    if (!AttachPtr(ids) || attachType <= 0)
        return 0;

    return RealMythicFromArray(ids, AttachSlotForType(attachType));
}

inline int RealMythicForType(WeaponSkinFields* fields, int attachType)
{
    if (!AttachPtr(fields))
        return 0;

    const int skin1P = RealMythicForType(fields->SkinID1P, attachType);
    if (skin1P > 0)
        return skin1P;

    return RealMythicForType(fields->SkinID3P, attachType);
}

inline int ResolveRealMythicAttach(uint weaponId, int attachType)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    if (weaponId == 0 || attachType <= 0)
        return 0;

    for (void* weaponSkin : SnapshotWeaponSkinConfigs()) {
        if (!AttachPtr(weaponSkin))
            continue;

        auto* fields = (WeaponSkinFields*)((uintptr_t)weaponSkin + 0x10);
        if (!AttachPtr(fields))
            continue;

        const auto selected=activeWeaponSkins.find(static_cast<int>(weaponId));
        const auto native=activeNativeSkins.find(static_cast<int>(weaponId));
        const bool match=(selected!=activeWeaponSkins.end() && fields->ID==static_cast<uint>(selected->second)) ||
            (native!=activeNativeSkins.end() && fields->ID==static_cast<uint>(native->second));
        if (!match)
            continue;

        const int mythicId = RealMythicForType(fields, attachType);
        if (mythicId > 0)
            return mythicId;
    }

    const auto selected=activeWeaponSkins.find(static_cast<int>(weaponId));
    const uint weaponIds[] = {selected==activeWeaponSkins.end()?0u:static_cast<uint>(selected->second), weaponId};
    for (uint id : weaponIds) {
        if (id == 0)
            continue;

        for (void* part : SnapshotWeaponPartAssets()) {
            if (!AttachPtr(part))
                continue;

            const int partType = *(int*)((uintptr_t)part + 0x14);
            const uint partItemId = *(uint*)((uintptr_t)part + 0x58);
            const uint partWeaponId = *(uint*)((uintptr_t)part + 0x7C);
            if (partWeaponId == id &&
                partType == attachType &&
                IsRealMythicAttachSkin(partItemId)) {
                return (int)partItemId;
            }
        }
    }

    return 0;
}

inline int ActiveMythicAttachFor(uint weaponId, int attachType)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    if(attachType<=0 || attachType>=31) return 0;
    const auto active=activeMythicAttachments.find(static_cast<int>(weaponId));
    if(active==activeMythicAttachments.end() || active->second[attachType]<=0) return 0;
    const int selected=active->second[attachType];
    if(IsRealMythicAttachSkin(static_cast<uint>(selected))) return selected;
    const auto key=(static_cast<std::uint64_t>(weaponId)<<8)|static_cast<std::uint64_t>(attachType);
    const auto cached=runtimeAttachResolveCache.find(key);
    if(cached!=runtimeAttachResolveCache.end()) return cached->second;
    const int resolved=ResolveRealMythicAttach(weaponId,attachType);
    return runtimeAttachResolveCache[key]=resolved>0?resolved:selected;
}

inline bool IsWeaponItemId(uint itemId)
{
    return itemId >= 10000000 && itemId < 20000000;
}

inline int ActiveAttachForContext(uint weaponId, int attachType)
{
    return ActiveMythicAttachFor(weaponId,attachType);
}

inline uint AttachmentOwner(const void* item) {
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    const auto found=attachmentOwners.find(reinterpret_cast<std::uintptr_t>(item));
    return found==attachmentOwners.end()?0:found->second;
}
inline void SetAttachmentOwner(const void* item,uint weapon) {
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    if(!item) return;
    const auto key=reinterpret_cast<std::uintptr_t>(item);
    if(!weapon) {attachmentOwners.erase(key);return;}
    if(attachmentOwners.size()>=4096 && !attachmentOwners.count(key)) attachmentOwners.clear();
    attachmentOwners[key]=weapon;
}
inline bool HasLoadoutPreview(uint weapon,uint attach) {
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    return loadoutPreviewTiles.count((static_cast<std::uint64_t>(weapon)<<32)|attach)!=0;
}
inline void SetLoadoutPreview(uint weapon,uint attach,bool enabled) {
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    const auto key=(static_cast<std::uint64_t>(weapon)<<32)|attach;
    if(enabled) loadoutPreviewTiles[key]=true;else loadoutPreviewTiles.erase(key);
}

inline uint PatchAttachMythic(void* attachItem, uint weaponId)
{
    SetAttachmentOwner(attachItem,weaponId);
    if (!AttachPtr(attachItem))
        return 0;

    const uint attachId = *(uint*)((uintptr_t)attachItem + 0x10);
    const int attachType = GetAttachmentType(attachId);
    const int selected = ActiveAttachForContext(weaponId, attachType);
    const uint current = *(uint*)((uintptr_t)attachItem + 0x18);
    const uint next = selected > 0 ? (uint)selected : current;

    if (selected > 0 && current != next)
        *(uint*)((uintptr_t)attachItem + 0x18) = next;
    return next;
}

inline uint64_t LoadoutTileKey(uint weaponId, uint attachId)
{
    return ((uint64_t)weaponId << 32) | attachId;
}

inline uint ActiveWeaponSkinId(int weaponId)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    auto found = activeWeaponSkins.find(weaponId);
    return found != activeWeaponSkins.end() && found->second > 0
        ? (uint)found->second
        : 0;
}

inline void IndexWeaponParts()
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    std::lock_guard<std::mutex> lock(mythicCollectorMutex);
    if (weaponPartAssetInstance.size() < partConfIndexed) {
        weaponPartConfCache.clear();
        partConfIndexed = 0;
    }

    for (; partConfIndexed < weaponPartAssetInstance.size(); ++partConfIndexed) {
        void* conf = weaponPartAssetInstance[partConfIndexed];
        if (!AttachPtr(conf))
            continue;

        const int partId = *(int*)((uintptr_t)conf + 0x58);
        const uint weaponId = *(uint*)((uintptr_t)conf + 0x7C);
        if (weaponId > 0 && partId > 0) {
            const uint64_t key =
                ((uint64_t)weaponId << 32) | (uint32_t)partId;
            weaponPartConfCache[key] = conf;
        }
    }
}

inline void* FindWeaponPartConf(uint weaponId, int partId)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    if (weaponId == 0 || partId <= 0)
        return nullptr;

    IndexWeaponParts();

    const uint64_t key =
        ((uint64_t)weaponId << 32) | (uint32_t)partId;
    auto found = weaponPartConfCache.find(key);
    return found != weaponPartConfCache.end() ? found->second : nullptr;
}

inline uint ActiveWeaponPartSkinId(int weaponId, int partId)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    if(partId<=0) return 0;
    const auto skin=ActiveWeaponSkinId(weaponId);
    return skin && FindWeaponPartConf(skin,partId)?skin:0;
}


inline void* hook_Weapon_InitPart(
    void* instance,
    void* partInfo,
    bool autoActivate,
    bool independent)
{


    const int rawWeaponId = AttachPtr(instance)
        ? *(int*)((uintptr_t)instance + 0x1030)
        : 0;

    int getterWeaponId = 0;
    if (AttachPtr(instance) && Weapon_GetWeaponId) {
        using GetWeaponIdFn = int (*)(void*);
        getterWeaponId = ((GetWeaponIdFn)Weapon_GetWeaponId)(instance);
    }

    uint oldSkin = 0;
    int partId = 0;
    uint selectedSkin = 0;
    if (AttachPtr(partInfo)) {
        partId = *(int*)((uintptr_t)partInfo + 0x20);
        oldSkin = *(uint*)((uintptr_t)partInfo + 0x28);

        SetAttachmentOwner(partInfo,rawWeaponId?static_cast<uint>(rawWeaponId):static_cast<uint>(getterWeaponId));
        selectedSkin = ActiveWeaponPartSkinId(rawWeaponId, partId);
        if (selectedSkin == 0 && getterWeaponId != rawWeaponId)
            selectedSkin = ActiveWeaponPartSkinId(getterWeaponId, partId);

        if (selectedSkin > 0)
            *(uint*)((uintptr_t)partInfo + 0x28) = selectedSkin;
    }

    void* part = orig_Weapon_InitPart != nullptr
        ? orig_Weapon_InitPart(
            instance,
            partInfo,
            autoActivate,
            independent)
        : nullptr;

    if (selectedSkin > 0 && AttachPtr(partInfo))
        *(uint*)((uintptr_t)partInfo + 0x28) = oldSkin;

    if (selectedSkin > 0 && AttachPtr(part)) {
        const uintptr_t addr = (uintptr_t)part;
        if (*(uint*)(addr + 0x44) != selectedSkin)
            *(uint*)(addr + 0x44) = selectedSkin;
    }

    return part;
}

inline void hook_AttachmentGroupNew_Ctor(
    void* instance,
    uint attachId,
    int attachSkinId,
    uint mythicSkinId,
    uint weaponId,
    int ownState,
    bool enableReddot,
    bool isAttachTypeTrans,
    bool isPreConditionSatisfied)
{
    const int attachType = GetAttachmentType(attachId);

    const int selected = ActiveAttachForContext(weaponId, attachType);
    const uint next = selected > 0 ? (uint)selected : mythicSkinId;

    if (orig_AttachmentGroupNew_Ctor != nullptr) {
        orig_AttachmentGroupNew_Ctor(
            instance,
            attachId,
            attachSkinId,
            next,
            weaponId,
            ownState,
            enableReddot,
            isAttachTypeTrans,
            isPreConditionSatisfied);
    }

    if (selected > 0 && AttachPtr(instance)) {
        void* item = *(void**)((uintptr_t)instance + 0x10);
        if (AttachPtr(item) &&
            *(uint*)((uintptr_t)item + 0x18) != (uint)selected) {
            *(uint*)((uintptr_t)item + 0x18) = (uint)selected;
        }
    }
}

inline void hook_AttachmentGroupNew_ItemCtor(
    void* instance,
    void* attachItem,
    uint weaponId,
    int ownState,
    bool enableReddot,
    bool isAttachTypeTrans,
    bool isPreConditionSatisfied)
{

    PatchAttachMythic(attachItem, weaponId);

    if (orig_AttachmentGroupNew_ItemCtor != nullptr) {
        orig_AttachmentGroupNew_ItemCtor(
            instance,
            attachItem,
            weaponId,
            ownState,
            enableReddot,
            isAttachTypeTrans,
            isPreConditionSatisfied);
    }

    if (AttachPtr(instance)) {
        void* item = *(void**)((uintptr_t)instance + 0x10);
        PatchAttachMythic(item, weaponId);
    }
}

inline int hook_AttachmentGroupNew_GetColorId(void* instance)
{
    const int colorId = orig_AttachmentGroupNew_GetColorId != nullptr
        ? orig_AttachmentGroupNew_GetColorId(instance)
        : 0;
    if (!AttachPtr(instance))
        return colorId;

    void* item = *(void**)((uintptr_t)instance + 0x10);
    if (!AttachPtr(item))
        return colorId;

    const uint attachId = *(uint*)((uintptr_t)item + 0x10);
    const uint weaponId = *(uint*)((uintptr_t)instance + 0x1C);
    const bool hasPreview=HasLoadoutPreview(weaponId,attachId);

    if (hasPreview)
        return 5;

    return colorId;
}

inline void hook_LoadoutAttachItem_SetData(
    void* instance,
    void* attachInfo,
    void* panel)
{
    uint weaponId = 0;
    uint attachId = 0;
    uint uiMythic = 0;
    uint previewSkin = 0;
    int attachType = 0;
    void* item = nullptr;
    void* previewConf = nullptr;

    if (AttachPtr(attachInfo)) {
        weaponId = *(uint*)((uintptr_t)attachInfo + 0x1C);
        if(!ActiveWeaponSkinId(static_cast<int>(weaponId))) {
            if(orig_LoadoutAttachItem_SetData) orig_LoadoutAttachItem_SetData(instance,attachInfo,panel);
            return;
        }
        item = *(void**)((uintptr_t)attachInfo + 0x10);
        if (AttachPtr(item)) {
            SetAttachmentOwner(item,weaponId);
            attachId = *(uint*)((uintptr_t)item + 0x10);
            attachType = GetAttachmentType(attachId);
        }

        const uint activeSkin = ActiveWeaponSkinId((int)weaponId);
        previewConf = FindWeaponPartConf(activeSkin, (int)attachId);
        previewSkin = AttachPtr(previewConf) ? activeSkin : 0;
        if (previewSkin > 0) {
            const int selected =
                ActiveAttachForContext(weaponId, attachType);
            uiMythic = IsRealMythicAttachSkin((uint)selected)
                ? (uint)selected
                : previewSkin;
            SetLoadoutPreview(weaponId,attachId,true);
        } else {
            SetLoadoutPreview(weaponId,attachId,false);
        }

        if (AttachPtr(item) &&
            *(uint*)((uintptr_t)item + 0x18) != uiMythic) {
            *(uint*)((uintptr_t)item + 0x18) = uiMythic;
        }

        if (AttachPtr(previewConf) &&
            *(void**)((uintptr_t)attachInfo + 0x28) != previewConf) {
            *(void**)((uintptr_t)attachInfo + 0x28) = previewConf;
        }
    }

    if (orig_LoadoutAttachItem_SetData != nullptr)
        orig_LoadoutAttachItem_SetData(instance, attachInfo, panel);

    if (AttachPtr(attachInfo) &&
        AttachPtr(previewConf) &&
        *(void**)((uintptr_t)attachInfo + 0x28) != previewConf) {
        *(void**)((uintptr_t)attachInfo + 0x28) = previewConf;
    }

    if (AttachPtr(instance) &&
        *(uint*)((uintptr_t)instance + 0xA0) != uiMythic) {
        *(uint*)((uintptr_t)instance + 0xA0) = uiMythic;
    }

    if (!AttachPtr(attachInfo) || uiMythic == 0)
        return;

    void* part = *(void**)((uintptr_t)attachInfo + 0x28);
    if (!AttachPtr(item) || !AttachPtr(part))
        return;

    const uint partItemId = *(uint*)((uintptr_t)part + 0x58);
    if (attachType <= 0 ||
        attachType >= 31 ||
        !IsRealMythicAttachSkin(partItemId)) {
        return;
    }

    {
        std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
        activeMythicAttachments[static_cast<int>(weaponId)][attachType]=static_cast<int>(partItemId);
    }


    if (*(uint*)((uintptr_t)item + 0x18) != partItemId)
        *(uint*)((uintptr_t)item + 0x18) = partItemId;

    if (AttachPtr(instance) &&
        *(uint*)((uintptr_t)instance + 0xA0) != partItemId) {
        *(uint*)((uintptr_t)instance + 0xA0) = partItemId;
    }
}

inline void hook_BRWeaponAttachItemData_Ctor(
    void* instance,
    uint weaponActorId,
    uint attachId,
    int index,
    uint mythicId,
    int attachSkinId,
    bool disable,
    uint dmzItemId)
{
    const int attachType = GetAttachmentType(attachId);

    const int selected =
        ActiveAttachForContext(weaponActorId, attachType);
    const uint next = selected > 0 ? (uint)selected : mythicId;

    if (orig_BRWeaponAttachItemData_Ctor != nullptr) {
        orig_BRWeaponAttachItemData_Ctor(
            instance,
            weaponActorId,
            attachId,
            index,
            next,
            attachSkinId,
            disable,
            dmzItemId);
    }

    if (selected > 0 && AttachPtr(instance))
        *(uint*)((uintptr_t)instance + 0x14) = (uint)selected;
}

inline void hook_AttachItem_Ctor(
    void* instance,
    uint itemId,
    int skinId,
    uint mythicSkinId)
{
    SetAttachmentOwner(instance,0);
    const int attachType = GetAttachmentType(itemId);

    const int selected =
        ActiveAttachForContext(AttachmentOwner(instance), attachType);
    const uint next = selected > 0 ? static_cast<uint>(selected) : mythicSkinId;

    if (orig_AttachItem_Ctor != nullptr)
        orig_AttachItem_Ctor(instance, itemId, skinId, next);

    if (next > 0) {

        if (AttachPtr(instance) && *(uint*)((uintptr_t)instance + 0x18) != next)
            *(uint*)((uintptr_t)instance + 0x18) = next;
    }
}

inline void hook_AttachItem_SetData(
    void* instance,
    uint itemId,
    int skinId,
    uint mythicSkinId)
{
    const int attachType = GetAttachmentType(itemId);

    const int selected =
        ActiveAttachForContext(AttachmentOwner(instance), attachType);
    const uint next = selected > 0 ? static_cast<uint>(selected) : mythicSkinId;

    if (orig_AttachItem_SetData != nullptr)
        orig_AttachItem_SetData(instance, itemId, skinId, next);

    if (next > 0) {

        if (AttachPtr(instance) && *(uint*)((uintptr_t)instance + 0x18) != next)
            *(uint*)((uintptr_t)instance + 0x18) = next;
    }
}

inline void hook_AttachItem_SetMythicSkinID(
    void* instance,
    int skinId,
    uint mythicSkinId)
{
    uint itemId = 0;
    if (AttachPtr(instance))
        itemId = *(uint*)((uintptr_t)instance + 0x10);

    const int attachType = GetAttachmentType(itemId);

    const int selected =
        ActiveAttachForContext(AttachmentOwner(instance), attachType);
    const uint next = selected > 0 ? static_cast<uint>(selected) : mythicSkinId;

    if (orig_AttachItem_SetMythicSkinID != nullptr)
        orig_AttachItem_SetMythicSkinID(instance, skinId, next);

    if (next > 0) {

        if (AttachPtr(instance) && *(uint*)((uintptr_t)instance + 0x18) != next)
            *(uint*)((uintptr_t)instance + 0x18) = next;
    }
}

inline void hook_AttachItem_CopyEquipped(void* instance, void* item)
{
    uint attachId = 0;
    if (AttachPtr(item))
        attachId = *(uint*)((uintptr_t)item + 0x3C);

    const int attachType = GetAttachmentType(attachId);
    const auto owner=AttachmentOwner(item);
    SetAttachmentOwner(instance,owner);
    const int selected=ActiveAttachForContext(owner,attachType);

    if (orig_AttachItem_CopyEquipped != nullptr)
        orig_AttachItem_CopyEquipped(instance, item);

    if (AttachPtr(instance) &&
        IsRealMythicAttachSkin((uint)selected)) {
        *(uint*)((uintptr_t)instance + 0x18) = (uint)selected;
    }
}

inline uint hook_AttachItem_GetModelAttachId(void* instance)
{
    if (AttachPtr(instance)) {
        const uint attachId =
            *(uint*)((uintptr_t)instance + 0x10);
        const int attachType = GetAttachmentType(attachId);
        const int selected =
            ActiveAttachForContext(AttachmentOwner(instance), attachType);
        if (IsRealMythicAttachSkin((uint)selected))
            return (uint)selected;
    }

    return orig_AttachItem_GetModelAttachId != nullptr
        ? orig_AttachItem_GetModelAttachId(instance)
        : 0;
}

inline void hook_AttachSkinData_Ctor(
    void* instance,
    uint blueprintWeaponId,
    int skinId,
    uint mythicSkinId)
{
    const int attachType = GetAttachmentType((uint)skinId);

    const int selected =
        ActiveAttachForContext(blueprintWeaponId, attachType);
    const uint next = selected > 0
        ? (uint)selected
        : mythicSkinId;

    if (orig_AttachSkinData_Ctor != nullptr) {
        orig_AttachSkinData_Ctor(
            instance,
            blueprintWeaponId,
            skinId,
            next);
    }
}


inline std::array<int, 31> BuildMythicAttach(
    int confId,
    int nativeSkinId,
    bool isMythic)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    std::array<int, 31> result{};

    for (void* weaponSkin : SnapshotWeaponSkinConfigs()) {
        if (!AttachPtr(weaponSkin))
            continue;

        auto* fields =
            (WeaponSkinFields*)((uintptr_t)weaponSkin + 0x10);
        if (!AttachPtr(fields))
            continue;

        const bool match=static_cast<int>(fields->ID)==confId ||
            (nativeSkinId>0 && static_cast<int>(fields->ID)==nativeSkinId);
        if (!match)
            continue;

        for (int attachType : MythicAttachTypes()) {
            if (attachType <= 0 ||
                attachType >= (int)result.size()) {
                continue;
            }

            const int mythicId =
                RealMythicForType(fields, attachType);
            if (mythicId > 0)
                result[attachType] = mythicId;
        }
    }


    if (isMythic && confId > 0) {
        static const std::array<int, 8> previewTypes = {
            1, 4, 5, 6, 8, 9, 10, 12
        };

        for (int attachType : previewTypes) {
            if (attachType > 0 &&
                attachType < (int)result.size() &&
                result[attachType] <= 0) {
                result[attachType] = confId;
            }
        }
    }

    return result;
}


struct AttachWeaponIds {
    int baseId;
    int extraId;
    int skinId;
    int itemId;
    int lootId;
    int nativeSkinId=0;
};

inline void RemoveMythicWeapon(int base) {
    for(auto at=mythicWeaponOwners.begin();at!=mythicWeaponOwners.end();) {
        if(at->second==base) {
            activeWeaponSkins.erase(at->first);activeMythicAttachments.erase(at->first);activeNativeSkins.erase(at->first);
            at=mythicWeaponOwners.erase(at);
        } else ++at;
    }
}

inline void ApplyMythicAttachments(
    const AttachWeaponIds& ids,
    const std::array<int, 31>& mythicAttach)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);

    RemoveMythicWeapon(ids.baseId);
    runtimeAttachResolveCache.clear();
    loadoutPreviewTiles.clear();

    const std::array<int, 5> keys = {
        ids.baseId,
        ids.extraId,
        ids.skinId,
        ids.itemId,
        ids.lootId
    };

    for (int key : keys) {
        if (key <= 0)
            continue;

        mythicWeaponOwners[key]=ids.baseId;activeNativeSkins[key]=ids.nativeSkinId;
        activeMythicAttachments[key] = mythicAttach;
        if (ids.skinId > 0)
            activeWeaponSkins[key] = ids.skinId;
    }


    for (void* weaponSkin : SnapshotWeaponSkinConfigs()) {
        if (!AttachPtr(weaponSkin)) continue;
        auto* fields = (WeaponSkinFields*)((uintptr_t)weaponSkin + 0x10);
        if (!AttachPtr(fields)) continue;
        const bool selected =
            (ids.skinId > 0 && (int)fields->ID == ids.skinId) ||
            (ids.nativeSkinId > 0 && static_cast<int>(fields->ID)==ids.nativeSkinId);
        if (!selected) continue;
        const int aliases[] = {(int)fields->WeaponID,(int)fields->BRWeaponID,fields->BrSkinWeaponID};
        for (int alias : aliases) {
            if (alias <= 0) continue;
            mythicWeaponOwners[alias]=ids.baseId;activeNativeSkins[alias]=ids.nativeSkinId;
            activeMythicAttachments[alias] = mythicAttach;
            if (ids.skinId > 0) activeWeaponSkins[alias] = ids.skinId;
        }
    }

}

inline void ClearMythicAttachments(const AttachWeaponIds& ids)
{
    std::lock_guard<std::recursive_mutex> state(mythicStateMutex);
    RemoveMythicWeapon(ids.baseId);

    runtimeAttachResolveCache.clear();
    loadoutPreviewTiles.clear();

}


inline void (*orig_WeaponPartAsset_Ctor)(void*) = nullptr;
inline void (*orig_AttachmentConf_Ctor)(void*) = nullptr;

inline void hook_WeaponPartAsset_Ctor(void* instance) {
    if (orig_WeaponPartAsset_Ctor) orig_WeaponPartAsset_Ctor(instance);
    if (AttachPtr(instance)) {
        std::lock_guard<std::mutex> lock(mythicCollectorMutex);
        if (std::find(weaponPartAssetInstance.begin(), weaponPartAssetInstance.end(), instance) == weaponPartAssetInstance.end())
            weaponPartAssetInstance.push_back(instance);
    }
}

inline void hook_AttachmentConf_Ctor(void* instance) {
    if (orig_AttachmentConf_Ctor) orig_AttachmentConf_Ctor(instance);
    if (AttachPtr(instance)) {
        std::lock_guard<std::mutex> lock(mythicCollectorMutex);
        if (std::find(attachmentConfInstance.begin(), attachmentConfInstance.end(), instance) == attachmentConfInstance.end())
            attachmentConfInstance.push_back(instance);
    }
}

inline std::atomic<bool> mythicCollectorsInstalled{false};
inline std::atomic<bool> mythicRuntimeInstalled{false};

inline bool InstallMythicAttachmentCollectorsFresh(uintptr_t unityBase) {
    if (mythicCollectorsInstalled.load(std::memory_order_acquire)) return true;
    if (!unityBase) return false;

    auto hookRva = [unityBase](uintptr_t rva, void* hook, void** orig) {
        void* target = (void*)(unityBase + rva);
        if (!target || !Tools::IsPtrValid(target)) return false;
        Tools::Hook(target, hook, orig);
        return true;
    };


    hookRva(WeaponPartAssetAddress, (void*)hook_WeaponPartAsset_Ctor,
            (void**)&orig_WeaponPartAsset_Ctor);
    hookRva(AttachmentConfAddress, (void*)hook_AttachmentConf_Ctor,
            (void**)&orig_AttachmentConf_Ctor);

    mythicCollectorsInstalled.store(true, std::memory_order_release);
    return true;
}

inline bool InstallMythicAttachmentRuntimeFresh(uintptr_t unityBase) {
    if (mythicRuntimeInstalled.load(std::memory_order_acquire)) return true;
    if (!unityBase) return false;

    auto hookRva = [unityBase](uintptr_t rva, void* hook, void** orig) {
        void* target = (void*)(unityBase + rva);
        if (!target || !Tools::IsPtrValid(target)) return false;
        Tools::Hook(target, hook, orig);
        return true;
    };


    hookRva(AttachmentGroupNewCtorAddress, (void*)hook_AttachmentGroupNew_Ctor,
            (void**)&orig_AttachmentGroupNew_Ctor);
    hookRva(AttachmentGroupNewItemCtorAddress, (void*)hook_AttachmentGroupNew_ItemCtor,
            (void**)&orig_AttachmentGroupNew_ItemCtor);
    hookRva(AttachmentGroupNewGetColorIdAddress, (void*)hook_AttachmentGroupNew_GetColorId,
            (void**)&orig_AttachmentGroupNew_GetColorId);
    hookRva(BRWeaponAttachItemDataCtorAddress, (void*)hook_BRWeaponAttachItemData_Ctor,
            (void**)&orig_BRWeaponAttachItemData_Ctor);
    hookRva(AttachItemCtorAddress, (void*)hook_AttachItem_Ctor,
            (void**)&orig_AttachItem_Ctor);
    hookRva(AttachItemSetDataAddress, (void*)hook_AttachItem_SetData,
            (void**)&orig_AttachItem_SetData);
    hookRva(AttachItemSetMythicSkinIdAddress, (void*)hook_AttachItem_SetMythicSkinID,
            (void**)&orig_AttachItem_SetMythicSkinID);
    hookRva(AttachItemCopyEquippedAddress, (void*)hook_AttachItem_CopyEquipped,
            (void**)&orig_AttachItem_CopyEquipped);
    hookRva(AttachItemGetModelAttachIdAddress, (void*)hook_AttachItem_GetModelAttachId,
            (void**)&orig_AttachItem_GetModelAttachId);
    hookRva(AttachSkinDataCtorAddress, (void*)hook_AttachSkinData_Ctor,
            (void**)&orig_AttachSkinData_Ctor);
    hookRva(LoadoutAttachItemSetDataAddress, (void*)hook_LoadoutAttachItem_SetData,
            (void**)&orig_LoadoutAttachItem_SetData);
    hookRva(WeaponInitPartAddress, (void*)hook_Weapon_InitPart,
            (void**)&orig_Weapon_InitPart);

    mythicRuntimeInstalled.store(true, std::memory_order_release);
    return true;
}

inline bool InstallMythicAttachmentHooksFresh(uintptr_t unityBase) {
    return InstallMythicAttachmentCollectorsFresh(unityBase) &&
           InstallMythicAttachmentRuntimeFresh(unityBase);
}

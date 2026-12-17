#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>
using uint=unsigned int;
template<class T> struct Array {T m_Items[32]{};int length=0;int getLength() const {return length;}};
struct WeaponSkinFields {
    std::uint8_t ColorID=0,GoGetPos=0;bool IsCleanCamo=false;std::uint8_t SkinType=0;
    uint BRWeaponID=0;int BrSkinWeaponID=0,CamoID=0,ColorSubID=0;uint ID=0,WeaponID=0;
    void* describe=nullptr;void* how=nullptr;void* name=nullptr;
    Array<int>* SkinID1P=nullptr;Array<int>* SkinID3P=nullptr;
};
std::uintptr_t Weapon_GetWeaponId=0;
namespace Tools {bool IsPtrValid(void* value) {return value!=nullptr;}void Hook(void*,void*,void**) {}}
#include "../src/main/jni/Hacks/Feature/MythicAttachmentSystem.h"
static std::uint32_t SeenMythic=0;
static void Original(void*,uint,int,uint mythic) {SeenMythic=mythic;}
template<class T,std::size_t N> void Put(std::array<unsigned char,N>& block,std::size_t offset,T value) {
    std::memcpy(block.data()+offset,&value,sizeof(value));
}
int main() {
    Array<int> ids;ids.length=1;ids.m_Items[1]=600000101;assert(!RealMythicFromArray(&ids,0));
    ids.length=2;assert(RealMythicFromArray(&ids,0)==600000101);
    std::array<int,31> first{},second{};first[1]=600000101;second[1]=600000202;
    ApplyMythicAttachments({11,11,111,11,0},first);
    ApplyMythicAttachments({22,22,222,22,0},second);
    assert(ActiveMythicAttachFor(11,1)==first[1]);
    assert(ActiveMythicAttachFor(22,1)==second[1]);
    assert(ActiveAttachForContext(999,1)==0 && ActiveWeaponPartSkinId(999,1)==0);
    std::array<unsigned char,0x70> config{};Put(config,0x68,uint{101});Put(config,0x40,std::uint8_t{1});
    attachmentConfInstance.push_back(config.data());
    std::array<unsigned char,0x30> item{};Put(item,0x10,uint{101});
    orig_AttachItem_Ctor=Original;
    SetAttachmentOwner(item.data(),11);
    hook_AttachItem_Ctor(item.data(),101,0,0);
    assert(SeenMythic==0 && AttachmentOwner(item.data())==0);
    assert(PatchAttachMythic(item.data(),11)==static_cast<uint>(first[1]));
    assert(AttachmentOwner(item.data())==11);
    assert(hook_AttachItem_GetModelAttachId(item.data())==static_cast<uint>(first[1]));
    SetAttachmentOwner(item.data(),999);
    assert(hook_AttachItem_GetModelAttachId(item.data())==0);
    SetAttachmentOwner(item.data(),22);
    assert(hook_AttachItem_GetModelAttachId(item.data())==static_cast<uint>(second[1]));
    std::thread writer([&] {for(int i=0;i<1000;++i) ApplyMythicAttachments({11,11,111,11,0},first);});
    std::thread reader([&] {for(int i=0;i<1000;++i) assert(ActiveAttachForContext(22,1)==second[1] && !ActiveAttachForContext(999,1));});
    writer.join();reader.join();
    ApplyMythicAttachments({11,11,112,11,0},first);
    assert(!ActiveWeaponSkinId(111) && ActiveWeaponSkinId(112)==112);
    ClearMythicAttachments({11,11,112,11,0});
    assert(!ActiveMythicAttachFor(11,1) && ActiveMythicAttachFor(22,1)==second[1]);
    std::puts("Mythic attachments: multiple injected guns, unknown/knife passthrough, owner binding, reused constructors and concurrent updates passed");
}

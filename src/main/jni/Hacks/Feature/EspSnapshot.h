#pragma once
#include "../../Runtime/ManagedRead.h"
#include <algorithm>
#include <cmath>

namespace esp_snapshot {
using Address=managed_read::Address;
struct Pawn {
    Address head=0,mesh=0,playerInfo=0;
    float health=0,maxHealth=0,armor=0,maxArmor=0;
    bool alive=false,bot=false;
};
inline bool Capture(Address object,Pawn& result,bool includeArmor=false) noexcept {
    result={};
    std::array<unsigned char,0x638> bytes{};
    if(!managed_read::Copy(object,bytes.data(),bytes.size())) return false;
    const auto field=[&](std::size_t offset,auto& value) {std::memcpy(&value,bytes.data()+offset,sizeof(value));};
    Address info=0;
    unsigned char alive=0,bot=0;
    field(0x78,info);field(0x310,result.head);field(0x630,result.mesh);field(0x5c8,result.playerInfo);
    field(0x550,alive);field(0x5c1,bot);
    if(alive>1 || bot>1 || !info) return false;
    struct Health {float current,maximum;} health{};
    if(!managed_read::Read(info,0x34,health) || !std::isfinite(health.current) ||
        !std::isfinite(health.maximum) || health.maximum<=0) return false;
    result.health=std::clamp(health.current,0.f,health.maximum);result.maxHealth=health.maximum;
    result.alive=alive && result.health>0;result.bot=bot!=0;
    if(includeArmor) {
        std::array<std::int32_t,2> armor{};
        if(managed_read::Read(result.playerInfo,0x608,armor) && armor[0]>=0 && armor[1]>0) {
            result.armor=static_cast<float>(std::min(armor[0],armor[1]));
            result.maxArmor=static_cast<float>(armor[1]);
        }
    }
    return true;
}
inline bool UnityObject(Address object) noexcept {
    Address native=0;
    return managed_read::Read(object,0x10,native) && native;
}
inline std::string Name(const Pawn& pawn) {
    Address name=0;
    if(!managed_read::Read(pawn.playerInfo,0x170,name)) return {};
    return managed_read::String(name);
}
}

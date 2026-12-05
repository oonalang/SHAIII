#include "../../Trigger/NativeDriver.h"
#include "EspSnapshot.h"
#include "EspHealthBars.h"
#pragma once
#include "FTools/Iconcpp.h"
#include "FTools/Font.h"
#include "FTools/Icon.h"
#include <cmath>
#include <iostream>
#include <malloc.h>
#include <errno.h>
#include <stdarg.h>
#include <cstdio>   // for print

class ESP;                        
static ESP* m_Canvas = nullptr;

char extra[230];
int atas, bawah, kiri, kanan;

int32_t ToColor(float* col) {
    if(!col) return IM_COL32_WHITE;
    ImVec4 value;
    for(int i=0;i<4;++i) (&value.x)[i]=std::isfinite(col[i])?std::clamp(col[i],0.f,1.f):1.f;
    return ImGui::ColorConvertFloat4ToU32(value);
}

// ✅ Global color defines (macros, no syntax issues ever)
#define RED   0xFF0000FF
#define GREEN 0xFF00FF00
#define BLUE  0xFFFF0000

int totalBots, totalEnemies;
bool isEspReady;



Vector2 pushToScreenBorder(Vector2 Pos, Vector2 screen, int borders, int offset) {
    int x = (int)Pos.x;
    int y = (int)Pos.y;
    if ((borders & 1) == 1) {
        y = 0 - offset;
    }
    if ((borders & 2) == 2) {
        x = (int)screen.x + offset;
    }
    if ((borders & 4) == 4) {
        y = (int)screen.y + offset;
    }
    if ((borders & 8) == 8) {
        x = 0 - offset;
    }
    return Vector2(x, y);
}
int isOutsideSafezone(Vector2 pos, Vector2 screen) {
    Vector2 mSafezoneTopLeft(screen.x * 0.04f, screen.y * 0.04f);
    Vector2 mSafezoneBottomRight(screen.x * 0.96f, screen.y * 0.96f);

    int result = 0;
    if (pos.y < mSafezoneTopLeft.y) {
        result |= 1;
    }
    if (pos.x > mSafezoneBottomRight.x) {
        result |= 2;
    }
    if (pos.y > mSafezoneBottomRight.y) {
        result |= 4;
    }
    if (pos.x < mSafezoneTopLeft.x) {
        result |= 8;
    }
    return result;
}

static inline void ApplySpeedhack() {
    if(!m_unity) return;
    static float lastAppliedScale = 1.0f;
    const float targetScale = (speedHackMultiplier <= 0.0f) ? 1.0f : speedHackMultiplier;
    if (fabsf(targetScale - lastAppliedScale) <= 0.001f) return;

    auto Time_set_timeScale = reinterpret_cast<void (*)(float)>(Class_Time_set_timeScale);
    if (!Time_set_timeScale) return;

    Time_set_timeScale(targetScale);
    lastAppliedScale = targetScale;
}

static bool EspFinite(Vector3 value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
static bool EspPosition(uintptr_t transform,Vector3& position) {
    if(!esp_snapshot::UnityObject(transform)) return false;
    position=reinterpret_cast<Transform*>(transform)->get_position();
    return EspFinite(position);
}
static bool EspProject(Camera* camera,Vector3 position,Vector3& screen) {
    if(!camera || !EspFinite(position)) return false;
    screen=reinterpret_cast<Vector3(*)(Camera*,Vector3)>(Class_Camera__WorldToScreenPoint)(camera,position);
    return EspFinite(screen) && screen.z>0 && std::fabs(screen.x)<1.e6f && std::fabs(screen.y)<1.e6f;
}
static bool EspContext(uintptr_t& match,uintptr_t& local,Camera*& camera,Vector3& position,
                       managed_read::ListSnapshot<>& enemies) {
    if(!m_unity) return false;
    match=reinterpret_cast<uintptr_t(*)()>(Class_Gameplay__get_MatchGame)();
    local=reinterpret_cast<uintptr_t(*)()>(Class_Gameplay__get_LocalPawn)();
    camera=Camera::get_main();
    uintptr_t mesh=0,list=0;
    return match && local && esp_snapshot::UnityObject(reinterpret_cast<uintptr_t>(camera)) &&
        managed_read::Read(local,Class_Pawn__m_Mesh,mesh) && EspPosition(mesh,position) &&
        managed_read::Read(match,Class_BaseGame__EnemyPawns,list) && enemies.Capture(list);
}

uintptr_t GetClosestTarget() {
    uintptr_t match=0,local=0,result=0;
    Camera* camera=nullptr;
    Vector3 position{};
    managed_read::ListSnapshot<> enemies;
    if(!EspContext(match,local,camera,position,enemies)) return 0;
    float nearest=20.f;
    for(std::size_t i=0;i<enemies.count;++i) {
        esp_snapshot::Pawn pawn;
        Vector3 target{};
        if(enemies.entries[i]==local || !esp_snapshot::Capture(enemies.entries[i],pawn) || !pawn.alive ||
            !EspPosition(pawn.mesh,target)) continue;
        const float distance=Vector3::Distance(position,target);
        if(std::isfinite(distance) && distance<nearest) {nearest=distance;result=enemies.entries[i];}
    }
    return result;
}

bool isInsideFOV(float x,float y) {
    if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(Config.Aim.size) || Config.Aim.size<0) return false;
    if(Config.Aim.size==0) return true;
    const double dx=static_cast<double>(x)-get_width()*.5,dy=static_cast<double>(y)-get_height()*.5;
    return dx*dx+dy*dy<=static_cast<double>(Config.Aim.size)*Config.Aim.size;
}

uintptr_t GetInsideFOVTarget() {
    uintptr_t match=0,local=0,result=0;
    Camera* camera=nullptr;
    Vector3 position{};
    managed_read::ListSnapshot<> enemies;
    if(!EspContext(match,local,camera,position,enemies)) return 0;
    float nearest=std::numeric_limits<float>::infinity();
    const Vector2 center(get_width()*.5f,get_height()*.5f);
    for(std::size_t i=0;i<enemies.count;++i) {
        esp_snapshot::Pawn pawn;
        Vector3 head{},screen{};
        if(enemies.entries[i]==local || !esp_snapshot::Capture(enemies.entries[i],pawn) || !pawn.alive ||
            !EspPosition(pawn.head,head) || !EspProject(camera,head,screen) || !isInsideFOV(screen.x,screen.y)) continue;
        const float distance=Vector2::Distance(center,Vector2(screen.x,screen.y));
        if(distance<nearest) {nearest=distance;result=enemies.entries[i];}
    }
    return result;
}
static bool AimPosition(uintptr_t target,Vector3& position) {
    esp_snapshot::Pawn pawn;
    if(!esp_snapshot::Capture(target,pawn) || !pawn.alive || !EspPosition(pawn.head,position)) return false;
    if(Config.Aim.Target==EAimTarget::Chests) position.y-=.2f;
    else if(Config.Aim.Target==EAimTarget::Body) position.y-=.4f;
    else if(Config.Aim.Target!=EAimTarget::Heads) return false;
    return EspFinite(position);
}
static bool AimDirection(uintptr_t& local,Vector3& direction) {
    if(!m_unity || !license::Allows(license::Capability::Features)) return false;
    local=reinterpret_cast<uintptr_t(*)()>(Class_Gameplay__get_LocalPawn)();
    esp_snapshot::Pawn pawn;
    if(!esp_snapshot::Capture(local,pawn) || !pawn.alive) return false;
    if(Config.Aim.Trigger==EAimTrigger::Shooting && !reinterpret_cast<bool(*)(uintptr_t)>(Class_Pawn_get_IsFiring)(local)) return false;
    if(Config.Aim.Trigger==EAimTrigger::Scoping && !reinterpret_cast<bool(*)(uintptr_t)>(Class_Pawn_IsAiming)(local)) return false;
    const auto target=Config.Aim.By==EAim::Distance?GetClosestTarget():GetInsideFOVTarget();
    Vector3 position{},origin{};
    if(!AimPosition(target,position)) return false;
    auto* camera=Camera::get_main();
    if(!esp_snapshot::UnityObject(reinterpret_cast<uintptr_t>(camera))) return false;
    auto* transform=reinterpret_cast<Component*>(camera)->get_transform();
    if(!EspPosition(reinterpret_cast<uintptr_t>(transform),origin)) return false;
    direction=position-origin;
    return EspFinite(direction) && Vector3::Distance(position,origin)>.001f;
}

void ( * oWeaponFireComponent_Instant_CreateBulletLine)(uintptr_t thiz, Vector3 startPos, Vector3 dir, bool isDualFire);
void WeaponFireComponent_Instant_CreateBulletLine(uintptr_t thiz,Vector3 startPos,Vector3 dir,bool isDualFire) {
    uintptr_t local=0;
    Vector3 direction{};
    if(Config.Aim.AimSilent && AimDirection(local,direction)) dir=direction;
    if(oWeaponFireComponent_Instant_CreateBulletLine) {
        oWeaponFireComponent_Instant_CreateBulletLine(thiz,startPos,dir,isDualFire);
        PhantomTrigger::NotifyNativeShot(thiz);
    }
}

void ( * oCreateBulletProjectile)(void * thiz, Vector3 startPos, Vector3 dir, void * weaponImpact, int itemID, int flySmokeAssetID, bool enableVirtualStartPos, Vector3 virtualStartPos);
void CreateBulletProjectile(void* thiz,Vector3 startPos,Vector3 dir,void* weaponImpact,int itemID,int flySmokeAssetID,bool enableVirtualStartPos,Vector3 virtualStartPos) {
    uintptr_t local=0;
    Vector3 direction{};
    if(Config.Aim.AimSilent && AimDirection(local,direction)) dir=direction;
    if(oCreateBulletProjectile) {
        oCreateBulletProjectile(thiz,startPos,dir,weaponImpact,itemID,flySmokeAssetID,enableVirtualStartPos,virtualStartPos);
        PhantomTrigger::NotifyNativeShot(reinterpret_cast<uintptr_t>(thiz));
    }
}

bool isOutsideScreen(ImVec2 pos, ImVec2 screen) {
    if (pos.y < 0) {
        return true;
    }
    if (pos.x > screen.x) {
        return true;
    }
    if (pos.y > screen.y) {
        return true;
    }
    return pos.x < 0;
}

ImVec2 pushToScreenBorder(ImVec2 Pos, ImVec2 screen, int offset) {
    int x = (int)Pos.x;
    int y = (int)Pos.y;
    if (Pos.y < 0) {
        // top
        y = -offset;
    }
    if (Pos.x > screen.x) {
        // right
        x = (int)screen.x + offset;
    }
    if (Pos.y > screen.y) {
        // bottom
        y = (int)screen.y + offset;
    }
    if (Pos.x < 0) {
        // left
        x = -offset;
    }
    return ImVec2(x, y);
}

void drawLine(long color, float thickness, Vector3 start, Vector3 end) {
    ImGui::GetBackgroundDrawList()->PathLineTo(ImVec2(start.x, start.y));
    ImGui::GetBackgroundDrawList()->PathLineTo(ImVec2(end.x, end.y));
    ImGui::GetBackgroundDrawList()->PathStroke(color, 0, thickness);
}

void Box4Line(ImDrawList * draw, float thicc, int x, int y, int w, int h, int color) {
        int iw = w / 4;
        int ih = h / 4;
        draw->AddRect(ImVec2(x, y), ImVec2(x + iw, y), color, thicc);
        draw->AddRect(ImVec2(x + w - iw, y), ImVec2(x + w, y), color, thicc);
        draw->AddRect(ImVec2(x, y), ImVec2(x, y + ih), color, thicc);
        draw->AddRect(ImVec2(x + w - 1, y), ImVec2(x + w - 1, y + ih), color, thicc);
    ;
        draw->AddRect(ImVec2(x, y + h), ImVec2(x + iw, y + h), color, thicc);
        draw->AddRect(ImVec2(x + w - iw, y + h), ImVec2(x + w, y + h), color, thicc);
        draw->AddRect(ImVec2(x, y + h - ih), ImVec2(x, y + h), color, thicc);
        draw->AddRect(ImVec2(x + w - 1, y + h - ih), ImVec2(x + w - 1, y + h), color, thicc);
}

void DrawAimLine(ImDrawList* draw,int sWidth,int sHeight) {
    const auto target=Config.Aim.By==EAim::Distance?GetClosestTarget():GetInsideFOVTarget();
    Vector3 position{},screen{};
    auto* camera=Camera::get_main();
    if(draw && esp_snapshot::UnityObject(reinterpret_cast<uintptr_t>(camera)) &&
        AimPosition(target,position) && EspProject(camera,position,screen))
        draw->AddLine(ImVec2(sWidth*.5f,sHeight*.5f),ImVec2(screen.x,sHeight-screen.y),
            ToColor(Config.sColorsESPPLAYER.LinePLAYER),std::isfinite(Config.sESPMenuLineScale.lineSize)?std::clamp(Config.sESPMenuLineScale.lineSize,1.f,8.f):1.f);
}

// ===============================
// Vector & Matrix Definitions
// ===============================
struct Vector4 {
    float x, y, z, w;
};

struct Matrix4x4 {
    float _11, _12, _13, _14;
    float _21, _22, _23, _24;
    float _31, _32, _33, _34;
    float _41, _42, _43, _44;
};

struct Player {
    Vector3 HeadPos;
    Vector3 RootPos;
    int health;
    bool isEnemy;
};

// ===============================
// Mock drawLine (replace with ImGui / renderer call)
// ===============================
inline void DrawLine(float x1, float y1, float x2, float y2, unsigned int color) {
    ImGui::GetBackgroundDrawList()->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), color, 1.5f);
}


// ===============================
// WorldToScreen conversion
// ===============================
inline Vector2 WorldToScreen(Vector3 pos, const Matrix4x4& matrix, int width, int height) {
    float x = pos.x * matrix._11 + pos.y * matrix._21 + pos.z * matrix._31 + matrix._41;
    float y = pos.x * matrix._12 + pos.y * matrix._22 + pos.z * matrix._32 + matrix._42;
    float w = pos.x * matrix._14 + pos.y * matrix._24 + pos.z * matrix._34 + matrix._44;

    if (w < 0.1f)
        return { -1, -1 };

    float invW = 1.0f / w;
    x *= invW;
    y *= invW;

    Vector2 screen;
    screen.x = (width / 2.0f * x) + (width / 2.0f);
    screen.y = (height / 2.0f * -y) + (height / 2.0f);
    return screen;
}


// ===============================
// ESP Box Drawer
// ===============================
inline void DrawESPBox(Vector2 screenPos, float height, float width) {
    DrawLine(screenPos.x - width / 2, screenPos.y, screenPos.x + width / 2, screenPos.y, RED);
    DrawLine(screenPos.x - width / 2, screenPos.y + height, screenPos.x + width / 2, screenPos.y + height, RED);
    DrawLine(screenPos.x - width / 2, screenPos.y, screenPos.x - width / 2, screenPos.y + height, RED);
    DrawLine(screenPos.x + width / 2, screenPos.y, screenPos.x + width / 2, screenPos.y + height, RED);
}

void DrawESP(ImDrawList* draw,int sWidth,int sHeight,float density) {
    ApplySpeedhack();
    totalBots=totalEnemies=0;
    if(!draw || !Config.ESPMenu.Esp || !m_unity || sWidth<=0 || sHeight<=0 ||
        !license::Allows(license::Capability::Features)) return;
    uintptr_t match=0,local=0;
    Camera* camera=nullptr;
    Vector3 position{};
    managed_read::ListSnapshot<> enemies;
    if(!EspContext(match,local,camera,position,enemies)) return;
    const bool battleRoyale=Config.ESPMenu.Health &&
        reinterpret_cast<uintptr_t(*)(void*,const void*)>(m_unity+0x8016060)(nullptr,nullptr)==local;
    if(!std::isfinite(density) || density<=0) density=160;
    const float barWidth=std::clamp(density/3.2f,32.f,180.f);
    const float barHeight=barWidth*.07f,fontSize=std::clamp(density/30.f,10.f,24.f);
    const float lineWidth=std::isfinite(Config.sESPMenuLineScale.lineSize)?std::clamp(Config.sESPMenuLineScale.lineSize,1.f,8.f):1.f;
    for(std::size_t i=0;i<enemies.count;++i) {
        esp_snapshot::Pawn pawn;
        const auto address=enemies.entries[i];
        if(address==local || !esp_snapshot::Capture(address,pawn,battleRoyale) || !pawn.alive) continue;
        pawn.bot?++totalBots:++totalEnemies;
        if(sizeof(ImDrawIdx)==2 && !(draw->Flags&ImDrawListFlags_AllowVtxOffset) && draw->VtxBuffer.Size>48000) continue;
        Vector3 head{},root{},headScreen{},rootScreen{};
        if(!EspPosition(pawn.head,head) || !EspPosition(pawn.mesh,root)) continue;
        const float distance=Vector3::Distance(position,head);
        if(!std::isfinite(distance) || distance>500 || !EspProject(camera,head,headScreen) || !EspProject(camera,root,rootScreen)) continue;
        const ImVec2 headPoint(headScreen.x,sHeight-headScreen.y),rootPoint(rootScreen.x,sHeight-rootScreen.y);
        if(Config.ESPMenu.Alert && isOutsideScreen(headPoint,ImVec2(sWidth,sHeight))) {
            const auto dot=pushToScreenBorder(headPoint,ImVec2(sWidth,sHeight),static_cast<int>(sHeight/32.4f));
            const auto text=pushToScreenBorder(headPoint,ImVec2(sWidth,sHeight),-static_cast<int>(sHeight/30.f));
            const auto label=std::to_string(static_cast<int>(distance))+"M";
            draw->AddCircleFilled(dot,sHeight/10.8f,IM_COL32(255,128,0,128),32);
            draw->AddText(nullptr,25,ImVec2(text.x-20,text.y-15),IM_COL32_WHITE,label.c_str());
        }
        if(Config.ESPMenu.isPlayerLine) {
            const ImVec2 start(sWidth*.5f,Config.ESPMenu.Target==LineTarget::Top?80.f:
                Config.ESPMenu.Target==LineTarget::Center?sHeight*.5f:static_cast<float>(sHeight));
            draw->AddLine(start,Config.ESPMenu.Target==LineTarget::Bottom?rootPoint:headPoint,
                ToColor(pawn.bot?Config.sColorsESPBOT.LineBOT:Config.sColorsESPPLAYER.LinePLAYER),lineWidth);
        }
        if(Config.ESPMenu.Box) {
            const float height=std::fabs(rootPoint.y-headPoint.y),width=height*.65f;
            draw->AddRect(ImVec2(headPoint.x-width*.5f,headPoint.y),ImVec2(headPoint.x+width*.5f,headPoint.y+height),
                ToColor(pawn.bot?Config.sColorsESPBOT.BoxBOT:Config.sColorsESPPLAYER.BoxPLAYER),0,0,2);
        }
        if(Config.ESPMenu.Health) {
            esp_health::Draw(draw,headPoint,rootPoint,pawn,battleRoyale,density);
        }
        if(Config.ESPMenu.Name) {
            auto name=pawn.bot?std::string("BOT"):esp_snapshot::Name(pawn);
            if(name.empty()) name="UNKNOWN";
            draw->AddText(nullptr,fontSize,ImVec2(headPoint.x-barWidth/3,headPoint.y-barHeight*5),
                ToColor(pawn.bot?Config.sColorsESPBOT.NameBOT:Config.sColorsESPPLAYER.NamePLAYER),name.c_str());
        }
        if(Config.ESPMenu.Distance) {
            const auto label=std::to_string(static_cast<int>(distance))+"M";
            draw->AddText(nullptr,fontSize,ImVec2(headPoint.x+barWidth/3,headPoint.y-barHeight*5),
                ToColor(pawn.bot?Config.sColorsESPBOT.DistanceBOT:Config.sColorsESPPLAYER.DistancePLAYER),label.c_str());
        }
    }
    if((Config.ESPMenu.Crosshair || Config.Aim.By==EAim::Crosshair) && std::isfinite(Config.Aim.size) && Config.Aim.size>0) {
        const ImVec2 center(sWidth*.5f,sHeight*.5f);
        const float radius=std::min(Config.Aim.size,static_cast<float>(std::max(sWidth,sHeight)));
        const auto color=ToColor(Config.sColorsESPOTHERS.PovOTHERS);
        if(Config.ESPMenu.CrosshairType==CrosshairTarget::Circle) draw->AddCircle(center,radius,color,60,1.5f);
        else if(Config.ESPMenu.CrosshairType==CrosshairTarget::Plus) {
            draw->AddLine(ImVec2(center.x-radius,center.y),ImVec2(center.x+radius,center.y),color,1.5f);
            draw->AddLine(ImVec2(center.x,center.y-radius),ImVec2(center.x,center.y+radius),color,1.5f);
        } else if(Config.ESPMenu.CrosshairType==CrosshairTarget::Ekis) {
            draw->AddLine(ImVec2(center.x-radius,center.y-radius),ImVec2(center.x+radius,center.y+radius),color,1.5f);
            draw->AddLine(ImVec2(center.x+radius,center.y-radius),ImVec2(center.x-radius,center.y+radius),color,1.5f);
        }
    }
    if(Config.ESPMenu.Count && totalBots+totalEnemies>0) {
        auto* foreground=ImGui::GetForegroundDrawList();
        const float center=sWidth*.5f;
        foreground->AddRect(ImVec2(center-120,40),ImVec2(center-20,80),IM_COL32_WHITE,10,0,2);
        foreground->AddRect(ImVec2(center+20,40),ImVec2(center+120,80),IM_COL32_WHITE,10,0,2);
        foreground->AddText(nullptr,22,ImVec2(center-110,48),IM_COL32_WHITE,ICON_FA_DESKTOP);
        foreground->AddText(ImVec2(center-60,48),IM_COL32_WHITE,std::to_string(totalBots).c_str());
        foreground->AddText(nullptr,22,ImVec2(center+30,48),IM_COL32_WHITE,ICON_FA_USER);
        foreground->AddText(ImVec2(center+80,48),IM_COL32_WHITE,std::to_string(totalEnemies).c_str());
    }
    if(Config.ESPMenu.Aimline) DrawAimLine(draw,sWidth,sHeight);
}





void* AimBot_Func() {
    uintptr_t local=0;
    Vector3 direction{};
    if(Config.Aim.Aimbot360 && AimDirection(local,direction))
        reinterpret_cast<void(*)(uintptr_t,Quaternion)>(Class_Pawn_set_AimRotation)(local,Quaternion::LookRotation(direction,Vector3::Up()));
    return nullptr;
}




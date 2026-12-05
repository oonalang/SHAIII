#pragma once

#define m_UNITYLIB OBFUSCATE("libunity.so")
#define m_ANOGSLIB OBFUSCATE("libanogs.so")
#define m_UNITYLIB "libunity.so"

#define SLEEP_TIME 1000LL / 60LL

uintptr_t Class_Time_set_timeScale;
uintptr_t Class_Time_get_timeScale;


uintptr_t m_unity;
void UpdateAllOffset(){
#define Class_Input__get_touchCount (m_unity + 0x5307FDC )
#define Class_Input__GetTouch (m_unity + 0x5307FEC )
#define Class_Input__get_mousePosition (m_unity + 0x5307994 )

#define Class_Screen__get_width (m_unity + 0x530005C )
#define Class_Screen__get_height (m_unity + 0x53000C0 )
#define Class_Screen__get_density (m_unity + 0x5339A00 )

#define Class_Camera__get_main (m_unity + 0x52D5CDC )
#define Class_Camera__WorldToScreenPoint (m_unity + 0x52D5820 )

#define Class_Component__get_transform (m_unity + 0xA37B3A0 )
#define Class_Transform__get_position (m_unity + 0x532DF40 )

#define Class_Gameplay__get_MatchGame (m_unity + 0x801191C )
#define Class_Gameplay__get_LocalPawn (m_unity + 0x8012814 )
#define Class_Pawn_get_IsFiring (m_unity + 0x97B86B4 )

#define Class_BaseGame__m_AllVehicles = 0x1A0;

#define Pawn_get_CurrentWeapon (m_unity + 0x535BE4C)
#define Weapon_GetWeaponId (m_unity + 0xC5CB5C0)

#define Class_Pawn_set_AimRotation (m_unity + 0x5386048 )
#define Class_Pawn_IsAiming (m_unity + 0x536BAE0 )
#define Pawn_m_IsAlive (0x550 )

#define Class_Pawn__m_Mesh (0x630 )
#define Class_Pawn__m_HeadBone (0x310 )
#define Class_Pawn__m_PlayerInfo (0x5C8 )
#define Class_Pawn__m_IsBot (0x5C1 )

#define Class_BaseGame__EnemyPawns (0x178 )
#define Class_PlayerInfo__m_NickName (0x170 )

#define Class_AttackableTarget__m_AttackableInfo (0x78 )
#define Class_AttackableTarget__m_Health (0x34 )
#define Class_AttackableTarget__m_MaxHealth (0x38 )

#define m_IsInEM3Eye (0x170)
#define Class_Camera_get_aspect (m_unity + 0x52D4404)
#define Class_Camera_set_aspect (m_unity + 0x52D4420)
#define Class_Time_set_timeScale (m_unity + 0x534D984)
#define Class_Time_get_timeScale (m_unity + 0x52D2370)
}

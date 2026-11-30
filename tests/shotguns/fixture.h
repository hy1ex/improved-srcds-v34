#pragma once
#include <algorithm>
#include <cstdio>
#include <cstring>
using std::min;

// Registration macros expose no runtime behavior to this offline fixture.
#define DECLARE_CLASS(name, base) typedef base BaseClass
#define DECLARE_NETWORKCLASS()
#define DECLARE_PREDICTABLE()
#define CNetworkVar(type, name) type name = 0
#define IMPLEMENT_NETWORKCLASS_ALIASED(a,b)
#define BEGIN_NETWORK_TABLE(a,b)
#define END_NETWORK_TABLE()
#define RecvPropInt(...)
#define SendPropInt(...)
#define BEGIN_PREDICTION_DATA(a) static const int a##PredictionFields[] = {0,
#define DEFINE_PRED_FIELD(name,type,flags) 0
#define END_PREDICTION_DATA() };
#define LINK_ENTITY_TO_CLASS(a,b)
#define PRECACHE_WEAPON_REGISTER(a)
#define STRING(s) s
#define TRUE true
#define FALSE false

enum { WEAPON_NOCLIP = -1, STATE_ACTIVE, WEAPON_M3, WEAPON_XM1014, WEAPONTYPE_GRENADE,
       PLAYER_RELOAD, PLAYER_ATTACK1, PLAYERANIMEVENT_RELOAD_START, PLAYERANIMEVENT_RELOAD_LOOP,
       PLAYERANIMEVENT_RELOAD_END, ACT_SHOTGUN_RELOAD_START, ACT_SHOTGUN_RELOAD_FINISH,
       ACT_VM_RELOAD, ACT_VM_IDLE, ACT_VM_PRIMARYATTACK, Primary_Mode };
enum { IN_ATTACK = 1, IN_RELOAD = 2, IN_ATTACK2 = 4, FL_ONGROUND = 1, ITEM_FLAG_NOAUTORELOAD = 1 };
typedef int CSWeaponID;
struct Globals { float curtime; } globals, *gpGlobals = &globals;
struct Rules { bool IsFreezePeriod() const { return false; } } rules;
static Rules *CSGameRules() { return &rules; }
struct IGameEvent { void SetInt(const char *, int) {} void SetString(const char *, const char *) {} };
struct Events {
    IGameEvent *CreateEvent(const char *) { return 0; }
    void FireEvent(IGameEvent *) {}
} events, *gameeventmanager = &events;
struct QAngle { float x; };
static float operator*(float scale, QAngle angle) { return scale * angle.x; }
struct CBaseEntity { static int GetPredictionRandomSeed() { return 0; } };
static int SharedRandomInt(const char *, int lo, int) { return lo; }
static int shots;
static void FX_FireBullets(int, int, float, int, int, int, double) { ++shots; }
struct CCSPlayer {
    int reserve = 0, m_nButtons = 0, m_iShotsFired = 0, lastEvent = -1;
    bool m_bIsDefusing = false;
    float m_flNextAttack = 0;
    int GetAmmoCount(int) const { return reserve; }
    void RemoveAmmo(int count, int) { reserve -= count; }
    void DoAnimationEvent(int event) { lastEvent = event; }
    void SetAnimation(int) {}
    void DoMuzzleFlash() {}
    void SetSuitUpdate(const char *, bool, int) {}
    int Weapon_ShootPosition() const { return 0; }
    int EyeAngles() const { return 0; }
    QAngle GetPunchAngle() const { return QAngle{0}; }
    void SetPunchAngle(QAngle) {}
    int GetFlags() const { return FL_ONGROUND; }
    int GetWaterLevel() const { return 0; }
    int entindex() const { return 1; }
    int GetUserID() const { return 1; }
    int State_Get() const { return STATE_ACTIVE; }
    bool IsShieldDrawn() const { return false; }
    bool HasShield() const { return false; }
};
struct CWeaponCSBase {
    CCSPlayer owner;
    int capacity = 0, m_iClip1 = 0, m_iClip2 = -1, m_iPrimaryAmmoType = 0;
    int lastAnim = -1, finishes = 0;
    float m_flNextPrimaryAttack = 0, m_flNextSecondaryAttack = 0, m_flTimeWeaponIdle = 0;
    float m_flDecreaseShotsFired = 0;
    bool m_bInReload = false, m_bInReloadAnimation = false, m_bDelayFire = false, m_bFireOnEmpty = false;
    const char *m_iClassname = "weapon_shotgun";
    struct Data { int m_WeaponType = 0; } data;
    const Data &GetCSWpnData() const { return data; }
    CCSPlayer *GetPlayerOwner() { return &owner; }
    int GetMaxClip1() const { return capacity; }
    int GetPrimaryAmmoType() const { return 0; }
    int GetSecondaryAmmoType() const { return 1; }
    int GetWeaponFlags() const { return 0; }
    bool HasAmmo() const { return m_iClip1 || owner.reserve; }
    bool IsUseable() const { return HasAmmo(); }
    bool IsPistol() const { return false; }
    void SetWeaponIdleTime(float t) { m_flTimeWeaponIdle = t; }
    void SendWeaponAnim(int act) { lastAnim = act; finishes += act == ACT_SHOTGUN_RELOAD_FINISH; }
    void UpdateShieldState() {}
    void SendReloadEvents() {}
    void PlayEmptySound() {}
    virtual void Spawn() {}
    virtual bool Deploy() { return true; }
    virtual void SecondaryAttack() {}
    virtual bool Reload() = 0;
    virtual void WeaponIdle() = 0;
    virtual void PrimaryAttack() = 0;
    void ItemPostFrame();
};

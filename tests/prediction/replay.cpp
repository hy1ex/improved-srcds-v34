#include <cstdio>
#include <cstring>

struct Field { const char *name; int type, flags; float tolerance; };
enum { FIELD_INTEGER, FIELD_BOOLEAN, FIELD_FLOAT, FTYPEDESC_INSENDTABLE = 1,
       FTYPEDESC_PRIVATE = 2, FTYPEDESC_OVERRIDE = 4, FTYPEDESC_NOERRORCHECK = 8 };
#define BEGIN_PREDICTION_DATA(cls) static const Field cls##Fields[] = {{0, 0, 0, 0},
#define DEFINE_PRED_FIELD(name,type,flags) {#name, type, flags, 0}
#define DEFINE_PRED_FIELD_TOL(name,type,flags,tolerance) {#name, type, flags, tolerance}
#define END_PREDICTION_DATA() };
#define CLIENT_DLL 1

template<size_t N>
const Field *networkField(const Field (&table)[N], const char *name, int type)
{
    for (const Field &field : table)
        if (field.name && !std::strcmp(field.name, name) && field.type == type &&
            (field.flags & FTYPEDESC_INSENDTABLE) && !(field.flags & FTYPEDESC_PRIVATE))
            return &field;
    return 0;
}

struct Globals { float curtime, frametime; } globals, *gpGlobals = &globals;
enum { PLAYER_RELOAD, ACT_SHOTGUN_RELOAD_START, ACT_VM_RELOAD, ACT_SHOTGUN_RELOAD_FINISH };
struct CCSPlayer {
    int reserve = 5;
    float m_flNextAttack = 0;
    int GetAmmoCount(int) const { return reserve; }
    void RemoveAmmo(int amount, int) { reserve -= amount; }
    void SetAnimation(int) {}
};
struct Shotgun {
    CCSPlayer player;
    int m_iClip1 = 1, m_iPrimaryAmmoType = 0, m_fInSpecialReload = 0;
    float m_flNextPrimaryAttack = 0, m_flNextSecondaryAttack = 0, m_flTimeWeaponIdle = 0;
    CCSPlayer *GetPlayerOwner() { return &player; }
    void SendWeaponAnim(int) {}
    void SetWeaponIdleTime(float t) { m_flTimeWeaponIdle = t; }
};
struct CWeaponM3 : Shotgun { bool Reload(); int GetMaxClip1() const { return 8; } };
struct CWeaponXM1014 : Shotgun { bool Reload(); int GetMaxClip1() const { return 7; } };

#include "production.inc"

template<class Gun, size_t N>
static bool replayReload(const char *name, const Field (&table)[N])
{
    Gun server;
    gpGlobals->curtime = 1.0f;
    server.Reload();
    gpGlobals->curtime = 1.5f;
    server.Reload(); // checkpoint after starting the first shell insertion
    const Gun checkpoint = server;
    gpGlobals->curtime = 2.0f;
    server.Reload(); // uninterrupted reference command
    Gun client = server;
    for (int replay = 0; replay < 3; ++replay) {
        // Base weapon timers, clip and player reserve come from the same saved frame.
        // Only registered derived fields participate in the prediction copy.
        int previousStage = client.m_fInSpecialReload;
        client = checkpoint;
        if (!networkField(table, "m_fInSpecialReload", FIELD_INTEGER))
            client.m_fInSpecialReload = previousStage;
        client.Reload();
        if (client.m_iClip1 != server.m_iClip1 || client.player.reserve != server.player.reserve ||
            client.m_fInSpecialReload != server.m_fInSpecialReload ||
            client.m_flTimeWeaponIdle != server.m_flTimeWeaponIdle) {
            std::fprintf(stderr, "%s replay: clip/reserve %d/%d, expected %d/%d\n",
                         name, client.m_iClip1, client.player.reserve, server.m_iClip1, server.player.reserve);
            return false;
        }
    }
    return server.m_iClip1 == 2 && server.player.reserve == 4;
}

int main()
{
    bool m3 = replayReload<CWeaponM3>("M3", CWeaponM3Fields);
    bool xm = replayReload<CWeaponXM1014>("XM1014", CWeaponXM1014Fields);
    return !(m3 && xm);
}

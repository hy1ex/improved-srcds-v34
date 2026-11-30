#include "fixture.h"
#include "frame.inc"
#include "weapon_m3.cpp"
#include "weapon_xm1014.cpp"

static int failures;
static void check(bool ok, const char *weapon, const char *scenario)
{
    if (!ok) { ++failures; std::fprintf(stderr, "%s: %s\n", weapon, scenario); }
}

static void frame(CWeaponCSBase &gun, int tick, int buttons)
{
    gpGlobals->curtime = 1.0f + tick / 32.0f;
    gun.owner.m_nButtons = buttons;
    if (gun.owner.m_flNextAttack <= gpGlobals->curtime)
        gun.ItemPostFrame();
}

template<class Gun>
static void run(const char *name, int stock)
{
    // Exercise both ways the real input handler enters Reload() on successive ticks.
    for (int automatic = 0; automatic <= 1; ++automatic) {
        Gun gun;
        gun.capacity = stock;
        gun.m_iClip1 = automatic ? 0 : 1;
        int initial = gun.m_iClip1;
        gun.owner.reserve = 3;
        int buttons = automatic ? 0 : IN_RELOAD;
        for (int tick = 0; tick <= 19; ++tick) frame(gun, tick, buttons);
        check(gun.m_iClip1 == initial && gun.owner.reserve == 3, name,
              automatic ? "automatic reload credited shell before insertion" : "held reload credited shell before insertion");
        for (int tick = 20; tick <= 120; ++tick) frame(gun, tick, buttons);
        check(gun.m_iClip1 == initial + 3 && gun.owner.reserve == 0, name, "reserve transferred exactly once");
        check(gun.finishes == 1, name, "reload finishes once when reserve runs out");
#ifdef GAME_DLL
        check(gun.owner.lastEvent == PLAYERANIMEVENT_RELOAD_END, name, "last reserve shell ends third-person sequence");
#endif
    }

    for (int capacity : {stock - 2, stock, stock + 2}) {
        Gun gun;
        gun.capacity = capacity;
        gun.m_iClip1 = 1;
        gun.owner.reserve = capacity + 1;
        frame(gun, 0, IN_RELOAD);
        for (int tick = 1; tick <= 260; ++tick) frame(gun, tick, 0);
        check(gun.m_iClip1 == capacity && gun.owner.reserve == 2 && gun.finishes == 1,
              name, "idle continuation respects configured capacity and completes");
    }

    // Alternate between held reload and released input across several command rates.
    for (int hz : {30, 64, 128}) {
        for (int initial : {0, 1, stock - 1}) {
            for (int reserve : {1, stock + 2}) {
                Gun gun;
                gun.capacity = stock;
                gun.m_iClip1 = initial;
                gun.owner.reserve = reserve;
                bool valid = true;
                float insertDue = -1.0f;
                for (int i = 0; i < 10 * hz; ++i) {
                    gpGlobals->curtime = 1.0f + float(i) / hz;
                    gun.owner.m_nButtons = (i % 9 < 4) ? IN_RELOAD : 0;
                    int previous = gun.m_iClip1;
                    gun.lastAnim = -1;
                    if (gun.owner.m_flNextAttack <= gpGlobals->curtime)
                        gun.ItemPostFrame();
                    if (gun.lastAnim == ACT_VM_RELOAD)
                        insertDue = gun.m_flTimeWeaponIdle;
                    if (gun.m_iClip1 != previous) {
                        valid = valid && gun.m_iClip1 == previous + 1 &&
                                insertDue >= 0 && gpGlobals->curtime >= insertDue;
                        insertDue = -1.0f;
                    }
                    valid = valid && gun.m_iClip1 <= stock && gun.owner.reserve >= 0 &&
                            gun.m_iClip1 + gun.owner.reserve == initial + reserve;
                }
                check(valid && gun.m_iClip1 == min(stock, initial + reserve) && gun.finishes == 1,
                      name, "mixed input preserves insertion deadlines, ammo and completion");
            }
        }
    }

    Gun switched;
    switched.capacity = stock;
    switched.m_iClip1 = 1;
    switched.owner.reserve = 2;
    frame(switched, 0, IN_RELOAD);
    frame(switched, 17, IN_RELOAD);
    switched.Deploy(); // re-equip after leaving during the insert animation
    frame(switched, 80, 0);
    check(switched.m_iClip1 == 1 && switched.owner.reserve == 2, name, "re-equip discarded unfinished insert");

    Gun interrupted;
    interrupted.capacity = stock;
    interrupted.m_iClip1 = 1;
    interrupted.owner.reserve = 2;
    frame(interrupted, 0, IN_RELOAD);
    frame(interrupted, 17, IN_RELOAD);
    int before = shots;
    frame(interrupted, 18, IN_ATTACK);
    check(shots == before + 1 && interrupted.m_iClip1 == 0 && interrupted.owner.reserve == 2,
          name, "fire interrupts insertion and uses only the loaded shell");
}

int main()
{
    run<CWeaponM3>("M3", 8);
    run<CWeaponXM1014>("XM1014", 7);
    return failures != 0;
}

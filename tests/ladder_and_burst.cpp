#include <cstdio>
#include <cstdlib>

struct Vector
{
	float x, y, z;
	const Vector &AsVector2D() const { return *this; }
	float DistToSqr(Vector v) const { return (x-v.x)*(x-v.x) + (y-v.y)*(y-v.y); }
	bool operator!=(Vector v) const { return x != v.x || y != v.y || z != v.z; }
};

struct Timer
{
	float remaining;
	float GetRemainingTime() const { return remaining; }
};

struct CCSPlayer
{
	Timer m_ladderSurpressionTimer;
	Vector m_lastLadderPos, m_lastLadderNormal;
	bool CanGrabLadder(const Vector &, const Vector &);
	int entindex() const { return 1; }
	int Weapon_ShootPosition() const { return 0; }
	int EyeAngles() const { return 0; }
	int GetPunchAngle() const { return 0; }
	void SetAnimation(int) {}
};

static CCSPlayer player = {{1}, {0,0,0}, {1,0,0}};
struct Globals { float curtime; };
static Globals clockState;
static Globals *gpGlobals = &clockState;
enum { Secondary_Mode, PLAYER_ATTACK1 };
struct CBaseEntity { static int GetPredictionRandomSeed() { return 0; } };
static int shots;
static void FX_FireBullets(int, int, float, int, int, int, double) { ++shots; }
static void Error(const char *) { std::abort(); }

struct BaseWeapon
{
	int frames = 0;
	void ItemPostFrame() { ++frames; }
};
struct CWeaponGlock : BaseWeapon
{
	typedef BaseWeapon BaseClass;
	int m_iClip1 = 2, m_iGlock18ShotsFired = 1;
	float m_flGlock18Shoot = 1.0f;
	CCSPlayer *GetPlayerOwner() { return &player; }
	int GetWeaponID() const { return 0; }
	void FireRemaining(int &, float &);
	void ItemPostFrame();
};

#include "gameplay_methods.inc"

static int failures;
static void Check(bool ok, const char *name)
{
	if (!ok) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}

int main()
{
	const Vector same = {1,0,0}, other = {0,1,0};
	Check(!player.CanGrabLadder({0,0,128}, same), "same face, height change only");
	Check(player.CanGrabLadder({1,0,0}, other), "nearby perpendicular ladder");
	Check(!player.CanGrabLadder({63,0,0}, same), "same face inside radius");
	Check(player.CanGrabLadder({0,64,0}, same), "parallel ladder at radius");
	Check(player.CanGrabLadder({65,0,0}, same), "parallel ladder outside radius");
	player.m_ladderSurpressionTimer.remaining = 0;
	Check(player.CanGrabLadder({0,0,0}, same), "same ladder after cooldown");

	CWeaponGlock gun;
	clockState.curtime = 0.99f;
	gun.ItemPostFrame();
	Check(shots == 0 && gun.m_iClip1 == 2, "hold second round until due");
	clockState.curtime = 1.0f;
	gun.ItemPostFrame();
	Check(shots == 1 && gun.m_iClip1 == 1, "second round at its deadline");
	clockState.curtime = 1.05f;
	gun.ItemPostFrame();
	Check(shots == 1, "hold third round until due");
	clockState.curtime = 1.12f;
	gun.ItemPostFrame();
	Check(shots == 2 && gun.m_iClip1 == 0 && gun.m_flGlock18Shoot == 0, "overdue third round ends burst");
	gun.ItemPostFrame();
	Check(shots == 2 && gun.frames == 5, "idle burst and regular frame processing");
	return failures != 0;
}

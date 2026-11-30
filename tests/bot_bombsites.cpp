#include <cstdio>

struct Vector
{
	float x;
	Vector operator-(Vector other) const { return Vector{x - other.x}; }
	float LengthSqr() const { return x * x; }
};

struct Extent
{
	float lo, hi;
	bool Contains(Vector p) const { return lo <= p.x && p.x <= hi; }
};

struct CCSBotManager
{
	struct Zone { int m_index; Vector m_center; Extent m_extent; bool m_isBlocked; };
	Zone m_zone[2];
	int m_zoneCount;
	const Zone *GetZone(const Vector &pos) const;
	const Zone *GetClosestZone(const Vector &pos) const;
};

static CCSBotManager manager = {{{0, {100}, {0, 200}, false},
                                 {1, {220}, {210, 230}, false}}, 2};
static CCSBotManager *TheCSBots() { return &manager; }
static Vector GetCentroid(const Vector *owner) { return *owner; }
#define CONSOLE_ECHO(...) ((void)0)

struct CSGameState
{
	enum { UNKNOWN = -1, MOVING, PLANTED };
	const Vector *m_owner;
	int m_bombState, m_plantedBombsite;
	Vector m_plantedBombPos;
	bool m_isPlantedBombPosKnown;
	void SetBombState(int state) { m_bombState = state; }
	bool IsAtPlantedBombsite() const;
	void UpdatePlantedBomb(const Vector &pos);
};

#include "bombsite_methods.inc"

static int Check(bool ok, const char *name)
{
	if (!ok) std::fprintf(stderr, "FAIL: %s\n", name);
	return ok ? 0 : 1;
}

int main()
{
	Vector bot = {-500};
	CSGameState state = {&bot, CSGameState::PLANTED, 0, {}, false};
	int failures = Check(!state.IsAtPlantedBombsite(), "outside both sites");
	bot.x = 195;
	failures += Check(state.IsAtPlantedBombsite(), "inside A, closer to B center");
	bot.x = 220;
	failures += Check(!state.IsAtPlantedBombsite(), "inside the other site");
	bot.x = 100;
	state.m_bombState = CSGameState::MOVING;
	failures += Check(!state.IsAtPlantedBombsite(), "bomb has not been planted");

	state.UpdatePlantedBomb(Vector{195});
	failures += Check(state.m_plantedBombsite == 0, "plant inside A near B");
	failures += Check(state.m_bombState == CSGameState::PLANTED &&
	                  state.m_isPlantedBombPosKnown && state.m_plantedBombPos.x == 195,
	                  "preserve plant state and exact position");
	state.UpdatePlantedBomb(Vector{240});
	failures += Check(state.m_plantedBombsite == 1, "nearest-site fallback outside bounds");
	manager.m_zoneCount = 0;
	state.UpdatePlantedBomb(Vector{240});
	failures += Check(state.m_plantedBombsite == CSGameState::UNKNOWN, "no known sites");
	return failures != 0;
}

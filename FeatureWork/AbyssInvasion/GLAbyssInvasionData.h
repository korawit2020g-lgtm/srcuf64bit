#pragma once

#include <vector>
#include "GLAbyssInvasionDefine.h"
#include "GLDefine.h"

struct ABYSS_INVASION_SPAWN
{
	SNATIVEID sCrowID;
	WORD wCount;
	D3DXVECTOR3 vPosition;
	BOOL bBoss;

	ABYSS_INVASION_SPAWN()
		: sCrowID(false), wCount(0), vPosition(0,0,0), bBoss(FALSE) {}
};

typedef std::vector<ABYSS_INVASION_SPAWN> ABYSS_INVASION_SPAWN_VEC;

struct ABYSS_INVASION_WAVE
{
	WORD wWave;
	DWORD dwStartAfter;
	DWORD dwTimeLimit;
	float fSpreadRadius;
	ABYSS_INVASION_SPAWN_VEC vecSpawn;

	ABYSS_INVASION_WAVE() : wWave(0), dwStartAfter(0), dwTimeLimit(300), fSpreadRadius(0.0f) {}
};

typedef std::vector<ABYSS_INVASION_WAVE> ABYSS_INVASION_WAVE_VEC;

struct ABYSS_INVASION_ROOM_RUNTIME
{
	DWORD dwRoomKey;
	SNATIVEID sRoomMap;
	ABYSS_INVASION_STATE emState;
	WORD wWaveIndex;
	float fRoomElapsed;
	float fWaveElapsed;
	float fRemain;
	DWORD dwAliveCrow;
	BOOL bActive;

	ABYSS_INVASION_ROOM_RUNTIME()
		: dwRoomKey(0), sRoomMap(false), emState(ABYSS_INVASION_STATE_READY)
		, wWaveIndex(0), fRoomElapsed(0), fWaveElapsed(0), fRemain(0)
		, dwAliveCrow(0), bActive(FALSE) {}
};

#pragma once

#include <vector>
#include <map>
#include "GLAbyssInvasion.h"
#include "Global260WaveQuest.h"

class GLLandMan;

enum ABYSS_INVASION_FRAME_RESULT
{
	ABYSS_FRAME_NONE = 0,
	ABYSS_FRAME_WAVE_STARTED,
	ABYSS_FRAME_WAVE_CLEARED,
	ABYSS_FRAME_BOSS_CLEARED,
	ABYSS_FRAME_ROOM_TIMEOUT,
	ABYSS_FRAME_ROOM_FINISHED,
};

class GLAbyssInvasionField : public GLAbyssInvasion
{
private:
	GLLandMan* m_pLand;
	ABYSS_INVASION_ROOM_RUNTIME m_sRuntime;
	std::vector<DWORD> m_vecWaveCrow;
	BOOL m_bWaveSpawned;
	BOOL m_bWaveHadBoss;
	float m_fExitRemain;
	Global260WaveQuest::Run m_questRun;
	BOOL m_bQuestSpawnComplete;

private:
	DWORD CountAliveCrow() const;
	BOOL SpawnCurrentWave();
	void CreditQuestVictory();

public:
	GLAbyssInvasionField();
	BOOL BeginRoom( GLLandMan* pLand, DWORD dwRoomKey, SNATIVEID sRoomMap, const Global260WaveQuest::Start* pStart=NULL );
	ABYSS_INVASION_FRAME_RESULT FrameMoveRoom( float fElapsed );
	void AbortRoom();
	bool MatchesRun(DWORD key,const Global260WaveQuest::Start* start) const
	{ return m_sRuntime.dwRoomKey==key && m_questRun.Matches(start); }
	const ABYSS_INVASION_ROOM_RUNTIME& GetRuntime() const { return m_sRuntime; }
	bool HasAdmittedMember(DWORD account, DWORD character) const
	{
		const Global260WaveQuest::Start& start=m_questRun.GetStart();
		if (!Global260WaveQuest::Valid(start) || start.dwRoomKey!=m_sRuntime.dwRoomKey ||
			start.sRoomMap!=m_sRuntime.sRoomMap) return false;
		for (DWORD i=0; i<start.count; ++i)
			if (start.members[i].account==account && start.members[i].character==character) return true;
		return false;
	}
	DWORD GetWaveRemain() const;
};

typedef std::map<DWORD,GLAbyssInvasionField*> ABYSS_FIELD_ROOM_MAP;

class GLAbyssInvasionFieldMan
{
private:
	BOOL m_bLoaded;
	ABYSS_FIELD_ROOM_MAP m_mapRoom;
	GLAbyssInvasionFieldMan();
	DWORD MakeKey( SNATIVEID sMap ) const { return ((DWORD)sMap.wMainID<<16)|sMap.wSubID; }
public:
	static GLAbyssInvasionFieldMan& GetInstance();
	BOOL LoadEvent( const char* szFile="AbyssInvasion.ini" );
	BOOL BeginRoom( DWORD dwRoomKey, SNATIVEID sRoomMap, const Global260WaveQuest::Start* pStart=NULL );
	void FrameMove( float fElapsed );
	void RemoveRoom( SNATIVEID sRoomMap );
	const GLAbyssInvasionField* FindRoom( SNATIVEID sRoomMap ) const;
	BOOL IsLoaded() const { return m_bLoaded && RANPARAM::bFeatureDungeon && RANPARAM::bFeatureAbyssInvasion; }
};

#include "StdAfx.h"
#include "GLAbyssInvasionField.h"
#include "GLLandMan.h"
#include "GLCrow.h"
#include "GLGaeaServer.h"
#include "GLChar.h"
#include "Global260WaveQuestCredit.h"

GLAbyssInvasionField::GLAbyssInvasionField()
	: m_pLand(NULL), m_bWaveSpawned(FALSE), m_bWaveHadBoss(FALSE), m_fExitRemain(0), m_bQuestSpawnComplete(TRUE) {}

BOOL GLAbyssInvasionField::BeginRoom( GLLandMan* pLand, DWORD dwRoomKey, SNATIVEID sRoomMap, const Global260WaveQuest::Start* pStart )
{
	if ( !IsEnabled() || !pLand || m_vecWave.empty() || !sRoomMap.IsValidNativeID() || pLand->GetMapID()!=sRoomMap ) return FALSE;
	if ( pStart && (pStart->dwRoomKey!=dwRoomKey || pStart->sRoomMap!=sRoomMap) ) return FALSE;
	if ( !m_questRun.Configure(pStart) ) return FALSE;
	m_bQuestSpawnComplete=TRUE;
	m_pLand=pLand;
	m_sRuntime=ABYSS_INVASION_ROOM_RUNTIME();
	m_sRuntime.dwRoomKey=dwRoomKey;
	m_sRuntime.sRoomMap=sRoomMap;
	m_sRuntime.emState=ABYSS_INVASION_STATE_RUNNING;
	m_sRuntime.fRemain=(float)m_dwBattleTime;
	m_sRuntime.bActive=TRUE;
	m_vecWaveCrow.clear();
	m_bWaveSpawned=FALSE;
	m_bWaveHadBoss=FALSE;
	m_fExitRemain=0;
	return TRUE;
}

DWORD GLAbyssInvasionField::CountAliveCrow() const
{
	if ( !m_pLand ) return 0;
	DWORD alive=0;
	for ( size_t i=0; i<m_vecWaveCrow.size(); ++i )
	{
		PGLCROW pCrow=m_pLand->GetCrow(m_vecWaveCrow[i]);
		if ( pCrow && pCrow->GetNowHP()>0 ) ++alive;
	}
	return alive;
}

BOOL GLAbyssInvasionField::SpawnCurrentWave()
{
	if ( !IsEnabled() ) return FALSE;
	const ABYSS_INVASION_WAVE* pWave=GetWave(m_sRuntime.wWaveIndex);
	if ( !m_pLand || !pWave ) return FALSE;
	m_vecWaveCrow.clear();
	m_bWaveHadBoss=FALSE;
	for ( size_t i=0; i<pWave->vecSpawn.size(); ++i )
	{
		const ABYSS_INVASION_SPAWN& spawn=pWave->vecSpawn[i];
		if ( spawn.bBoss ) m_bWaveHadBoss=TRUE;
		for ( WORD n=0; n<spawn.wCount; ++n )
		{
			float fX=spawn.vPosition.x;
			float fZ=spawn.vPosition.z;
			if ( pWave->fSpreadRadius>0.0f && spawn.wCount>1 )
			{
				/* Uniform random position inside the configured Map-cell radius.
				   sqrt keeps the distribution even across the whole circle. */
				float fAngle=((float)rand()/(float)RAND_MAX)*(D3DX_PI*2.0f);
				float fRadius=sqrtf((float)rand()/(float)RAND_MAX)*pWave->fSpreadRadius;
				fX+=cosf(fAngle)*fRadius;
				fZ+=sinf(fAngle)*fRadius;
			}
			/* Abyss INI positions use the same Map X/Y cells displayed by the
			   minimap and EditorLevel.  The WORD overload converts those cells
			   through GLMapAxisInfo into world X/Z.  Calling the float overload
			   here would incorrectly treat values such as 15,13 as world units
			   and place the wave near a side of the level. */
			int nMapX=(int)(fX+0.5f);
			int nMapY=(int)(fZ+0.5f);
			if ( nMapX<0 ) nMapX=0; else if ( nMapX>65535 ) nMapX=65535;
			if ( nMapY<0 ) nMapY=0; else if ( nMapY>65535 ) nMapY=65535;
			DWORD id=m_pLand->DropCrow(spawn.sCrowID,(WORD)nMapX,(WORD)nMapY);
			if ( id!=UINT_MAX ) m_vecWaveCrow.push_back(id);
			else m_bQuestSpawnComplete=FALSE; // Preserve wave behavior, deny credit after a spawn failure.
		}
	}
	m_sRuntime.dwAliveCrow=(DWORD)m_vecWaveCrow.size();
	m_sRuntime.fWaveElapsed=0;
	m_bWaveSpawned=!m_vecWaveCrow.empty();
	return m_bWaveSpawned;
}

ABYSS_INVASION_FRAME_RESULT GLAbyssInvasionField::FrameMoveRoom( float fElapsed )
{
	if ( !m_sRuntime.bActive ) return ABYSS_FRAME_NONE;
	if ( !IsEnabled() ) { m_sRuntime.bActive=FALSE; return ABYSS_FRAME_ROOM_FINISHED; }
	if ( m_sRuntime.emState==ABYSS_INVASION_STATE_REWARD )
	{
		m_fExitRemain-=fElapsed;
		if ( m_fExitRemain<=0 )
		{
			m_sRuntime.emState=ABYSS_INVASION_STATE_ENDED;
			m_sRuntime.bActive=FALSE;
			return ABYSS_FRAME_ROOM_FINISHED;
		}
		return ABYSS_FRAME_NONE;
	}

	m_sRuntime.fRoomElapsed+=fElapsed;
	m_sRuntime.fWaveElapsed+=fElapsed;
	m_sRuntime.fRemain-=fElapsed;
	if ( m_sRuntime.fRemain<=0 )
	{
		m_sRuntime.emState=ABYSS_INVASION_STATE_REWARD;
		m_fExitRemain=(float)m_dwExitDelay;
		return ABYSS_FRAME_ROOM_TIMEOUT;
	}

	const ABYSS_INVASION_WAVE* pWave=GetWave(m_sRuntime.wWaveIndex);
	if ( !pWave )
	{
		m_sRuntime.emState=ABYSS_INVASION_STATE_REWARD;
		m_fExitRemain=(float)m_dwExitDelay;
		return ABYSS_FRAME_ROOM_FINISHED;
	}

	if ( !m_bWaveSpawned )
	{
		BOOL ready=FALSE;
		if ( m_emWaveMode==ABYSS_INVASION_WAVE_BY_ROOM_TIME )
			ready=m_sRuntime.fRoomElapsed>=(float)pWave->dwStartAfter;
		else
			ready=(m_sRuntime.wWaveIndex==0) ?
				(m_sRuntime.fRoomElapsed>=(float)pWave->dwStartAfter) :
				(m_sRuntime.fWaveElapsed>=(float)pWave->dwStartAfter);
		if ( ready && SpawnCurrentWave() ) return ABYSS_FRAME_WAVE_STARTED;
		return ABYSS_FRAME_NONE;
	}

	m_sRuntime.dwAliveCrow=CountAliveCrow();
	if ( m_sRuntime.dwAliveCrow==0 )
	{
		BOOL bossCleared=m_bWaveHadBoss;
		++m_sRuntime.wWaveIndex;
		m_sRuntime.fWaveElapsed=0;
		m_bWaveSpawned=FALSE;
		m_bWaveHadBoss=FALSE;
		if ( m_sRuntime.wWaveIndex>=m_vecWave.size() || (bossCleared && m_bEndOnBossKill) )
		{
			m_sRuntime.emState=ABYSS_INVASION_STATE_REWARD;
			m_fExitRemain=(float)m_dwExitDelay;
			CreditQuestVictory();
		}
		return bossCleared?ABYSS_FRAME_BOSS_CLEARED:ABYSS_FRAME_WAVE_CLEARED;
	}
	if ( pWave->dwTimeLimit>0 && m_sRuntime.fWaveElapsed>=(float)pWave->dwTimeLimit )
	{
		m_sRuntime.emState=ABYSS_INVASION_STATE_REWARD;
		m_fExitRemain=(float)m_dwExitDelay;
		return ABYSS_FRAME_ROOM_TIMEOUT;
	}
	return ABYSS_FRAME_NONE;
}

void GLAbyssInvasionField::CreditQuestVictory()
{
	if ( !m_questRun.ResolveVictory() || !m_bQuestSpawnComplete || !m_pLand ) return;
	const Global260WaveQuest::Start& start=m_questRun.GetStart();
	GLGaeaServer& server=GLGaeaServer::GetInstance();
	DWORD credited=0;
	for ( DWORD i=0; i<start.count; ++i )
	{
		PGLCHAR character=server.GetCharID(start.members[i].character);
		if ( !character || character->GetCharID()!=start.members[i].character ||
			character->GetUserID()!=start.members[i].account || character->m_pLandMan!=m_pLand ||
			character->m_sMapID!=m_sRuntime.sRoomMap ) continue;
		if ( Global260WaveQuest::CreditActiveQuest(*character,server) ) ++credited;
	}
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Quest9005 terminal-clear room:%u eligible:%u credited:%u rewards:disabled",
		m_sRuntime.dwRoomKey,start.count,credited);
}

void GLAbyssInvasionField::AbortRoom()
{
	m_sRuntime.emState=ABYSS_INVASION_STATE_ENDED;
	m_sRuntime.bActive=FALSE;
	m_pLand=NULL;
	m_questRun.Reset();
	m_bQuestSpawnComplete=FALSE;
	m_vecWaveCrow.clear();
	m_bWaveSpawned=FALSE;
	m_bWaveHadBoss=FALSE;
	m_fExitRemain=0;
}

DWORD GLAbyssInvasionField::GetWaveRemain() const
{
	const ABYSS_INVASION_WAVE* pWave=GetWave(m_sRuntime.wWaveIndex);
	if ( !pWave || pWave->dwTimeLimit==0 ) return 0;
	if ( m_sRuntime.fWaveElapsed>=(float)pWave->dwTimeLimit ) return 0;
	return (DWORD)((float)pWave->dwTimeLimit-m_sRuntime.fWaveElapsed+0.999f);
}

GLAbyssInvasionFieldMan::GLAbyssInvasionFieldMan() : m_bLoaded(FALSE) {}

GLAbyssInvasionFieldMan& GLAbyssInvasionFieldMan::GetInstance()
{
	static GLAbyssInvasionFieldMan instance;
	return instance;
}

BOOL GLAbyssInvasionFieldMan::LoadEvent( const char* szFile )
{
	GLAbyssInvasion probe;
	m_bLoaded=probe.Load(szFile?szFile:"AbyssInvasion.ini") && probe.IsEnabled();
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Field config loaded:%d file:%s",
		m_bLoaded,szFile?szFile:"AbyssInvasion.ini");
	return m_bLoaded;
}

BOOL GLAbyssInvasionFieldMan::BeginRoom( DWORD dwRoomKey, SNATIVEID sRoomMap, const Global260WaveQuest::Start* pStart )
{
	if ( !m_bLoaded || !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion ) return FALSE;
	GLLandMan* pLand=GLGaeaServer::GetInstance().GetByMapID(sRoomMap);
	if ( !pLand ) return FALSE;
	DWORD key=MakeKey(sRoomMap);
	ABYSS_FIELD_ROOM_MAP::iterator old=m_mapRoom.find(key);
	// Duplicate starts cannot restart waves or reset the per-run credit latch.
	if ( old!=m_mapRoom.end() ) return old->second->MatchesRun(dwRoomKey,pStart)?TRUE:FALSE;
	GLAbyssInvasionField* pRoom=new GLAbyssInvasionField;
	if ( !pRoom->Load("AbyssInvasion.ini") || !pRoom->BeginRoom(pLand,dwRoomKey,sRoomMap,pStart) )
	{ SAFE_DELETE(pRoom); return FALSE; }
	pLand->m_bAbyssInvasionMap=TRUE;
	m_mapRoom[key]=pRoom;
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Field room started key:%u map:%u,%u waves:%u",
		dwRoomKey,sRoomMap.wMainID,sRoomMap.wSubID,(DWORD)pRoom->m_vecWave.size());
	return TRUE;
}

void GLAbyssInvasionFieldMan::FrameMove( float fElapsed )
{
	if ( !m_bLoaded || !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion )
	{
		// Agent owns map release and safe player exits; stop all spawning here.
		while ( !m_mapRoom.empty() ) RemoveRoom(m_mapRoom.begin()->second->GetRuntime().sRoomMap);
		return;
	}
	for ( ABYSS_FIELD_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); )
	{
		GLAbyssInvasionField* pRoom=it->second;
		ABYSS_INVASION_FRAME_RESULT result=pRoom->FrameMoveRoom(fElapsed);
		if ( result!=ABYSS_FRAME_NONE )
		{
			const ABYSS_INVASION_ROOM_RUNTIME& state=pRoom->GetRuntime();
			GLMSG::SNETPC_ABYSS_WAVE_STATE waveState;
			waveState.sRoomMap=state.sRoomMap;
			waveState.wWave=(WORD)(state.wWaveIndex<pRoom->m_vecWave.size()?state.wWaveIndex+1:pRoom->m_vecWave.size());
			waveState.wWaveCount=(WORD)pRoom->m_vecWave.size();
			/* The HUD timer belongs to the current wave.  Clearing early resets it
			   immediately to the next wave's TIME_LIMIT instead of continuing the
			   room-wide DURATION_BATTLE countdown. */
			waveState.dwRemain=pRoom->GetWaveRemain();
			GLGaeaServer::GetInstance().SENDTOAGENT(&waveState);
			CDebugSet::ToFileWithTime("_abyssinvasion.txt","Field wave event room:%u map:%u,%u result:%d wave:%u alive:%u remain:%.0f",
				state.dwRoomKey,state.sRoomMap.wMainID,state.sRoomMap.wSubID,(int)result,
				(WORD)(state.wWaveIndex+1),state.dwAliveCrow,state.fRemain);
		}
		if ( result==ABYSS_FRAME_ROOM_FINISHED )
		{
			const ABYSS_INVASION_ROOM_RUNTIME state=pRoom->GetRuntime();
			GLMSG::SNETPC_ABYSS_ROOM_END end;
			end.dwRoomKey=state.dwRoomKey; end.sRoomMap=state.sRoomMap;
			GLGaeaServer::GetInstance().SENDTOAGENT(&end);
			CDebugSet::ToFileWithTime("_abyssinvasion.txt","Field room end sent key:%u map:%u,%u",
				state.dwRoomKey,state.sRoomMap.wMainID,state.sRoomMap.wSubID);
			pRoom->AbortRoom(); SAFE_DELETE(pRoom);
			ABYSS_FIELD_ROOM_MAP::iterator dead=it++; m_mapRoom.erase(dead);
		}
		else ++it;
	}
}

void GLAbyssInvasionFieldMan::RemoveRoom( SNATIVEID sRoomMap )
{
	ABYSS_FIELD_ROOM_MAP::iterator it=m_mapRoom.find(MakeKey(sRoomMap));
	if ( it==m_mapRoom.end() ) return;
	it->second->AbortRoom(); SAFE_DELETE(it->second); m_mapRoom.erase(it);
}

const GLAbyssInvasionField* GLAbyssInvasionFieldMan::FindRoom( SNATIVEID sRoomMap ) const
{
	if (!IsLoaded()) return NULL;
	ABYSS_FIELD_ROOM_MAP::const_iterator it=m_mapRoom.find(MakeKey(sRoomMap));
	return it==m_mapRoom.end()?NULL:it->second;
}

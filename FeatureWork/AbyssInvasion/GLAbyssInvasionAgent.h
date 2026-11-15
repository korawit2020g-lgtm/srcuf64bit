#pragma once

#include <map>
#include <vector>
#include <set>
#include "GLAbyssInvasion.h"
#include "GLContrlAbyssInvasionMsg.h"

struct ABYSS_AGENT_ROOM
{
	DWORD dwRoomKey;
	SNATIVEID sRoomMap;
	float fRemain;
	float fLifetimeRemain;	// Whole-room watchdog; independent from the wave HUD.
	float fCreateWait;
	std::vector<DWORD> vecChar;
	std::vector<DWORD> vecUser;
	GUID entryReceipt;
	std::set<DWORD> setAck;
	BOOL bActive;
	BOOL bDailyConsumed;
	WORD wWave;
	ABYSS_AGENT_ROOM() : dwRoomKey(UINT_MAX), sRoomMap(false), fRemain(0), fLifetimeRemain(0), fCreateWait(0), bActive(FALSE), bDailyConsumed(FALSE), wWave(0) { ZeroMemory(&entryReceipt,sizeof(entryReceipt)); }
};
typedef std::map<DWORD,ABYSS_AGENT_ROOM> ABYSS_AGENT_ROOM_MAP;

class GLAbyssInvasionAgent : public GLAbyssInvasion
{
private:
	BOOL m_bLoaded;
	ABYSS_AGENT_ROOM_MAP m_mapRoom;
	GLAbyssInvasionAgent();
	void HandleRoomAck( const GLMSG::SNETPC_ABYSS_ROOM_ACK& ack );
	void HandleRoomEnd( const GLMSG::SNETPC_ABYSS_ROOM_END& end );
	void HandleWaveState( const GLMSG::SNETPC_ABYSS_WAVE_STATE& state );
	BOOL StartRoom( DWORD dwGaeaID, BOOL bConsumeDaily, BYTE* pResult );
	ABYSS_AGENT_ROOM* FindRoomByChar( DWORD dwCharID );
	void SendInfo( DWORD dwGaeaID );
	BOOL MoveCharacter( DWORD dwCharID, SNATIVEID sMapID, WORD wGateID );
	void RollbackRoom( DWORD dwRoomKey, const char* szReason );
public:
	static GLAbyssInvasionAgent& GetInstance();
	BOOL LoadEvent( const char* szFile="AbyssInvasion.ini" );
	void FrameMove( float fElapsed );
	HRESULT MsgProcess( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );
	BOOL StartTestRoom( DWORD dwGaeaID );
	BOOL IsRoomMember( DWORD dwCharID ) const;
};

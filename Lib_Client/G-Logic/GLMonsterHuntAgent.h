#pragma once

#include <map>
#include <vector>
#include <set>
#include "GLMonsterHunt.h"
#include "GLContrlMonsterHuntMsg.h"

struct GLPARTY;

typedef std::map<DWORD,MONSTER_HUNT_REGISTER_DATA> MONSTER_HUNT_REGISTER_MAP;
typedef std::vector<DWORD> MONSTER_HUNT_MOVE_VEC;

struct MONSTER_HUNT_PARTY_ROOM
{
	DWORD dwPartyID;
	SNATIVEID sRoomMap;
	float fRemain;
	MONSTER_HUNT_MOVE_VEC vecMember;
	std::vector<DWORD> vecUser;
	GUID entryReceipt;
	std::set<DWORD> setAck;
	DWORD dwLeaderCharID;
	float fCreateWait;
	BOOL bActive;
	MONSTER_HUNT_PARTY_ROOM() : dwPartyID(PARTY_NULL), sRoomMap(false), fRemain(0), dwLeaderCharID(MONSTER_HUNT_PLAYER_NULL), fCreateWait(0), bActive(FALSE) { ZeroMemory(&entryReceipt,sizeof(entryReceipt)); }
};
typedef std::map<DWORD,MONSTER_HUNT_PARTY_ROOM> MONSTER_HUNT_ROOM_MAP;

class GLMonsterHuntAgent : public GLMonsterHunt
{
private:
	float m_fTimer;
	float m_fRemain;
	float m_fMoveTimer;
	BOOL m_bMoveIn;
	BOOL m_bMoveOut;
	MONSTER_HUNT_REGISTER_MAP m_mapPlayer;
	MONSTER_HUNT_MOVE_VEC m_vecMove;
	MONSTER_HUNT_ROOM_MAP m_mapRoom;

public:
	static GLMonsterHuntAgent& GetInstance();
	void LoadEvent( std::string strFile );
	bool SetMapState();
	bool FrameMove( float fElapsed );
	HRESULT MsgProcess( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );
	void ControlEvent();
	void RequestPlayerCancelRegister( DWORD dwCharID );
	void RequestDuplicateLogin( DWORD dwCharID );
	BOOL IsRoomMember( DWORD dwCharID ) const;

private:
	void SetEventState( MONSTER_HUNT_STATE emState );
	void DoStateRegister();
	void DoStateBattle();
	void DoStateEnd();
	void RequestRegister( DWORD dwCharID, WORD wLevel, BOOL bRegister );
	void RequestRejoin( DWORD dwCharID );
	void RequestInfo( DWORD dwCharID, BOOL bMonsterHuntMap );
	void QueueMove( BOOL bIntoEvent );
	void MoveOne( BOOL bIntoEvent );
	BOOL MoveCharacter( DWORD dwCharID, SNATIVEID sMapID, WORD wGateID );
	BOOL IsRegistered( DWORD dwCharID ) const;
	BOOL StartPartyRoom( DWORD dwLeaderGaeaID, GLPARTY* pParty, MONSTER_HUNT_REGISTER_FB& emFB );
	BOOL StartSoloRoom( DWORD dwGaeaID, MONSTER_HUNT_REGISTER_FB& emFB );
	MONSTER_HUNT_PARTY_ROOM* FindRoomByChar( DWORD dwCharID );
	void HandleRoomAck( const GLMSG::SNETPC_MONSTER_HUNT_ROOM_ACK& ack );
	void RollbackRoom( DWORD dwPartyID, const char* szReason );

private:
	GLMonsterHuntAgent();
};

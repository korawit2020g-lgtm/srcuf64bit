#pragma once

#include "GLContrlBaseMsg.h"
#include "GLMonsterHuntData.h"

class GLMonsterHuntClient
{
public:
	MONSTER_HUNT_STATE m_emState;
	MONSTER_HUNT_SCHED_NEXT m_sScheduleNext;
	float m_fRemain;
	WORD m_wLevelReq;
	WORD m_wPlayerLimit;
	BOOL m_bRegistered;
	BOOL m_bDailyPartyMode;
	BYTE m_byEntryRemain;
	BYTE m_byEntryLimit;
	BYTE m_byResetRemain;
	BYTE m_byResetLimit;
	BOOL m_bResetUnlimited;
	float m_fInfoRequest;

	GLMonsterHuntClient();
	static GLMonsterHuntClient& GetInstance();
	bool FrameMove( float fElapsed );
	HRESULT MsgProcess( NET_MSG_GENERIC* nmg );
	void RequestRegister( BOOL bRegister );
	void RequestRejoin();
	void RequestMapExit();
	void RequestInfo();
	bool IsRegister() const { return m_emState == MONSTER_HUNT_STATE_REGISTER; }
	bool IsBattle() const { return m_emState == MONSTER_HUNT_STATE_BATTLE; }
};

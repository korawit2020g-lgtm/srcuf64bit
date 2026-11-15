#pragma once

#include "GLContrlBaseMsg.h"

class GLAbyssInvasionClient
{
public:
	BOOL m_bEnabled;
	BOOL m_bInRoom;
	BOOL m_bRoomActive;
	WORD m_wLevelReq;
	BYTE m_byEntryRemain, m_byEntryLimit;
	BYTE m_byResetRemain, m_byResetLimit;
	BOOL m_bResetUnlimited;
	WORD m_wWave, m_wWaveCount;
	DWORD m_dwRemain;
	float m_fRequest;

	GLAbyssInvasionClient();
	static GLAbyssInvasionClient& GetInstance();
	void FrameMove( float fElapsed );
	void RequestInfo();
	void RequestEnter();
	void RequestRejoin();
	HRESULT MsgProcess( NET_MSG_GENERIC* nmg );
};

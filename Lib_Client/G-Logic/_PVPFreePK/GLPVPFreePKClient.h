/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKClient.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "GLPVPFreePK.h"

#include "../GLGaeaClient.h"

class GLPVPFreePKClient
{
private:
	FREEPK_VEC m_vecFreePK;

public:
	GLPVPFreePKClient();
	~GLPVPFreePKClient();

private:
	void SetEventState(DWORD dwID, FREE_PK_STATE emState);
	void DoStateEnd(DWORD dwID);
	void DoStateRegister(DWORD dwID);
	void DoStateBattle(DWORD dwID);
	void DoStateReward(DWORD dwID);
	void NotifyTimeToStart(DWORD dwID, WORD wTime);

public:
	void DoParticipate(DWORD dwID);

public:
	HRESULT MsgProcess(NET_MSG_GENERIC* nmg);

public:
	bool FrameMove(float fTime, float fElapsedTime);

public:
	FREEPK_VEC& GetVecFreePK() { return m_vecFreePK; }

public:
	GLPVPFreePK* Find(DWORD dwID);
	GLPVPFreePK* FindbyMapID(SNATIVEID sMapID);

public:
	static GLPVPFreePKClient& GetInstance();
};
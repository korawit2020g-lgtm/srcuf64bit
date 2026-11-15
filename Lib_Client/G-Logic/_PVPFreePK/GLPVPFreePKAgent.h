/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKAgent.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "GLPVPFreePK.h"

#include "../GLAgentServer.h"

class GLPVPFreePKAgent : public GLPVPFreePK
{
private:
	FREEPK_VEC m_vecFreePK;

public:
	GLPVPFreePKAgent();
	~GLPVPFreePKAgent();

private:
	void DoStateEnd(DWORD dwID);
	void DoStateRegister(DWORD dwID);
	void DoStateBattle(DWORD dwID);
	void DoStateReward(DWORD dwID);
	void NotifyTimeToStart(DWORD dwID, float fTime);

public:
	bool LoadEvent(std::vector<std::string>& vecFiles);
	bool FrameMove(float fElaps);
	void SetEventState(DWORD dwID, FREE_PK_STATE emState);

public:
	void RequestInfoPC(DWORD dwCharID);
	void RequestPlayerRegister(DWORD dwID, DWORD dwCharID, WORD wLevel);

	HRESULT MsgProcess(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID);

public:
	GLPVPFreePK* Find(DWORD dwID);

public:
	static GLPVPFreePKAgent& GetInstance();
};
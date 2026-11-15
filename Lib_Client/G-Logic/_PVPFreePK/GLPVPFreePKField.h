/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKField.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "GLPVPFreePK.h"

#include "../GLGaeaServer.h"

class GLPVPFreePKField : public GLPVPFreePK
{
private:
	FREEPK_VEC m_vecFreePK;

public:
	GLPVPFreePKField();
	~GLPVPFreePKField();

private:
	void DoStateRegister(DWORD dwID);
	void DoStateBattle(DWORD dwID);
	void DoStateReward(DWORD dwID);
	void DoStateEnd(DWORD dwID);

public:
	bool LoadEvent(std::vector<std::string>& vecFiles);
	bool FrameMove(float fElaps);

public:
	void RequestInfoPC(DWORD dwCharID);

public:
	HRESULT MsgProcess(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID);

public:
	GLPVPFreePK* Find(DWORD dwID);
	GLPVPFreePK* FindbyMapID(SNATIVEID sMapID);

public:
	static GLPVPFreePKField& GetInstance();
};
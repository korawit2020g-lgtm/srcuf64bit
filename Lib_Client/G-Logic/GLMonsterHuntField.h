#pragma once

#include "GLContrlBaseMsg.h"
#include "GLMonsterHunt.h"

class GLMonsterHuntField : public GLMonsterHunt
{
public:
	GLMonsterHuntField();
	static GLMonsterHuntField& GetInstance();

	void LoadEvent( std::string strFile );
	bool SetMapState();
	bool FrameMove( float fElapsed );
	void RequestInfoPC( DWORD dwCharID, BOOL bMonsterHuntMap );
	HRESULT MsgProcess( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );

private:
	BOOL m_bValidInstance;
};

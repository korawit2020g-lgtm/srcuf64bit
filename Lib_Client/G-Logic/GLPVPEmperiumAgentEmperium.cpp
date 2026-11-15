#include "StdAfx.h"
#include "./GLPVPEmperiumAgent.h"
#include "./GLAgentServer.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

void GLPVPEmperiumAgent::RequestEmperiumInfo( DWORD dwCharID )
{
	PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pchar )	return;


	GLMSG::SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO netmsgclient;
	netmsgclient.dwGuiIDLastWinner = m_dwGuiIDLastWinner;
	netmsgclient.dwGuiIDMarkVerLastWinner = m_dwGuiIDMarkVerLastWiner;
	StringCchCopy( netmsgclient.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );

	netmsgclient.dwEmperiumGuiID = m_sEmperiumData.dwGuiID;
	netmsgclient.dwEmperiumGuiIDMarkVer = m_sEmperiumData.dwGuiIDMarkVer;
	StringCchCopy( netmsgclient.strEmperiumGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, m_sEmperiumData.strGuiIDName.c_str() );

	GLAgentServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsgclient );
}

void GLPVPEmperiumAgent::EmperiumCapture( SNATIVEID sidMob, DWORD dwGuiID, DWORD dwGuiIDMarkVer, std::string strGuiIDName )
{
	if ( dwGuiID == CLUB_NULL )			return;
	if ( m_emState != EMPERIUM_STATE_BATTLE )	return;

	//if ( sidMob == m_sEmperiumData.sidCrow /*&& m_sEmperiumData.dwGuiID != dwGuiID*/ )
	{
		m_sEmperiumData.dwGuiID			= dwGuiID;
		m_sEmperiumData.dwGuiIDMarkVer	= dwGuiIDMarkVer;
		m_sEmperiumData.strGuiIDName	= strGuiIDName;

		GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE netmsgfield;
		netmsgfield.dwEmperiumGuiID			= dwGuiID;
		netmsgfield.dwEmperiumGuiIDMarkVer	= dwGuiIDMarkVer;
		StringCchCopy( netmsgfield.strEmperiumGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, strGuiIDName.c_str() );
		GLAgentServer::GetInstance().SENDTOCHANNEL( &netmsgfield, 0 );

		m_dwGuiIDLastWinner			= m_sEmperiumData.dwGuiID;
		m_dwGuiIDMarkVerLastWiner	= m_sEmperiumData.dwGuiIDMarkVer;
		m_strGuiIDNameLastWinner	= m_sEmperiumData.strGuiIDName;

		//destroy emperium = end
		//SetEventState( EMPERIUM_STATE_REWARD );
	}
}

void GLPVPEmperiumAgent::CheckWinner()
{
	//no winner
	if ( m_dwGuiIDLastWinner == CLUB_NULL )
	{
		GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER netmsgwinner;
		netmsgwinner.dwGuiIDLastWinner = CLUB_NULL;
		netmsgwinner.dwGuiIDMarkVerLastWinner = 0;
		netmsgwinner.strGuiIDNameLastWinner[0] = '\0';
		GLAgentServer::GetInstance().SENDTOCHANNEL( &netmsgwinner, 0 );
		return;
	}

	GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER netmsgwinner;
	netmsgwinner.dwGuiIDLastWinner			= m_dwGuiIDLastWinner;
	netmsgwinner.dwGuiIDMarkVerLastWinner	= m_dwGuiIDMarkVerLastWiner;
	StringCchCopy( netmsgwinner.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );
	GLAgentServer::GetInstance().SENDTOCHANNEL( &netmsgwinner, 0 );
}
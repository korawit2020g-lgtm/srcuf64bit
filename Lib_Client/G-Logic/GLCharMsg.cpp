#include "stdafx.h"
#include <time.h>
#include "GLBotSystem/BotPremiumClock.h"
#include "GLBotSystem/BotCardPolicy.h"
#include "GLBotSystem/OfflinePlayerRuntime.h"
#include <map>
#include "./GLChar.h"
#include "F6PotionRules.h"
#include "RanLife/RanLifeHunterProgression.h"
#include "RanLife/RanLifeHunterBuildField.h"
#include "RanLife/RanLifeGMEvent.h"
#include "GLItemMan.h"
#include "./GLGaeaServer.h"
#include "./GLSchoolFreePK.h"

#include "../NpcTalk/NpcTalk.h"
#include "GLClubDeathMatch.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "GLPVPTyrannyField.h" 

/*school wars, Juver, 2018/01/19 */
#include "GLPVPSchoolWarsField.h" 

/*pvp capture the flag, Juver, 2018/01/31 */
#include "GLPVPCaptureTheFlagField.h"

#include "RANPARAM.h"
#include "GLAutoSystem/GLAutoSystemMsg.h"

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
#include "_PVPFreePK/GLPVPFreePKField.h"
/////////////////////////////////////////////////////////////////////////////

/*ufdev emperium 22-07-69*/
#include "./GLPVPEmperiumField.h"
/*ufdev afk zone*/
#include "./GLAFKData.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

void GLChar::MsgSendPeriod ()
{
	m_fPERIOD_TIMER = 0.0f;

	//	Note : Period Sync
	//
	GLMSG::SNET_PERIOD NetMsgPeriod;
	NetMsgPeriod.sPRERIODTIME = GLPeriod::GetInstance().GetPeriod();

	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, (LPVOID) &NetMsgPeriod );
}

void GLChar::MsgSendUpdateState ( bool bparty, bool bconfront, bool bview )
{
	//	[??????] ??????? ????.
	GLMSG::SNETPC_UPDATE_STATE NetMsg;
	NetMsg.sHP = GLCHARLOGIC::m_sHP;
	NetMsg.sMP = GLCHARLOGIC::m_sMP;
	NetMsg.sSP = GLCHARLOGIC::m_sSP;
	NetMsg.sCP = GLCHARLOGIC::m_sCombatPoint; /*combatpoint logic, Juver, 2017/05/28 */

	NetMsg.dwCharGaeaID = m_dwGaeaID;
	NetMsg.dwCharID	= m_dwCharID;
	/*10-27-23, Scale Range AntiCheat - ufdev*/
	NetMsg.fScaleRange = m_fScaleRange;
	StringCchCopy( NetMsg.szCharName, CHAR_SZNAME+1, m_szName );

	//NetMsg.ENCODE ( m_dwGaeaID );
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

	//	[?????????]
	if ( m_dwPartyID!=PARTY_NULL && bparty )
	{
		GLMSG::SNET_PARTY_MBR_POINT NetMsg;
		NetMsg.dwGaeaID = m_dwGaeaID;
		NetMsg.sHP = m_sHP;
		NetMsg.sMP = m_sMP;
		NetMsg.m_wLevel = m_wLevel; //partysearch
		GLGaeaServer::GetInstance().SENDTOPARTYCLIENT ( m_dwPartyID, (NET_MSG_GENERIC*) &NetMsg );
	}

	//	???????? ??? ??? ???.
	GLMSG::SNETPC_UPDATE_STATE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.sHP = GLCHARLOGIC::m_sHP;

	if ( m_sCONFTING.IsCONFRONTING() && bconfront )
	{
		switch ( m_sCONFTING.emTYPE )
		{
		case EMCONFT_ONE:
			{
				PGLCHAR pCHAR = GLGaeaServer::GetInstance().GetChar ( m_sCONFTING.dwTAR_ID );
				if ( pCHAR )
				{
					GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, (NET_MSG_GENERIC*) &NetMsgBrd );
				}
			}
			break;
		case EMCONFT_PARTY:
			{
				GLPARTY_FIELD *pConftParty = GLGaeaServer::GetInstance().GetParty(m_sCONFTING.dwTAR_ID);
				if ( pConftParty )
				{
					GLPARTY_FIELD::MEMBER_ITER iter = pConftParty->m_cMEMBER.begin();
					GLPARTY_FIELD::MEMBER_ITER iter_end = pConftParty->m_cMEMBER.end();
					for ( ; iter!=iter_end; ++iter )
					{
						const GLPARTY_FNET &sMEMBER = (*iter).second;
						if ( !sMEMBER.m_bConfront )		continue;

						PGLCHAR pTAR = GLGaeaServer::GetInstance().GetChar(sMEMBER.m_dwGaeaID);
						if ( !pTAR )					continue;

						GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );
					}
				}
			}
			break;
		case EMCONFT_GUILD:
			{
				GLClubMan &sClubMan = GLGaeaServer::GetInstance().GetClubMan();

				GLCLUB *pMY_CLUB = sClubMan.GetClub ( m_dwGuild );
				if ( pMY_CLUB )
				{
					CLUBMEMBERS_ITER pos = pMY_CLUB->m_mapMembers.begin();
					CLUBMEMBERS_ITER end = pMY_CLUB->m_mapMembers.end();
					for ( ; pos!=end; ++pos )
					{
						PGLCHAR pTAR = GLGaeaServer::GetInstance().GetCharID((*pos).first);
						if ( !pTAR )								continue;
						if ( !pTAR->m_sCONFTING.IsCONFRONTING() )	continue;

						GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );
					}
				}

				GLCLUB *pTAR_CLUB = sClubMan.GetClub ( m_sCONFTING.dwTAR_ID );
				if ( pTAR_CLUB )
				{
					CLUBMEMBERS_ITER pos = pTAR_CLUB->m_mapMembers.begin();
					CLUBMEMBERS_ITER end = pTAR_CLUB->m_mapMembers.end();
					for ( ; pos!=end; ++pos )
					{
						PGLCHAR pTAR = GLGaeaServer::GetInstance().GetCharID((*pos).first);
						if ( !pTAR )								continue;
						if ( !pTAR->m_sCONFTING.IsCONFRONTING() )	continue;

						GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );
					}
				}
			}
			break;
		};
	}

	//	Note : ???? ???????? ???? ???? ?? ????.
	{
		PGLCHAR pTAR = NULL;
		for ( MAPPLAYHOSTILE_ITER pos = m_mapPlayHostile.begin(); pos != m_mapPlayHostile.end(); ++pos )
		{
			pTAR = GLGaeaServer::GetInstance().GetCharID( pos->first );
			if ( pTAR )
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pTAR->m_dwClientID, &NetMsgBrd );

			if( !pos->second )
				CDebugSet::ToLogFile( "GLChar::MsgSendUpdateState, pos->second = NULL" );
		}
	}

	bool bGuidBattleMap = m_pLandMan->m_bGuidBattleMap;
	bool bClubDeathMatch = m_pLandMan->m_bClubDeathMatchMap;
	bool bSCHOOL_FREEPK = GLSchoolFreePK::GetInstance().IsON();

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	//bool bBRIGHTEVENT   = GLGaeaServer::GetInstance().IsBRIGHTEVENT();
	bool bBRIGHTEVENT = false;
	if (m_pLandMan->m_bPVPFreePKMap)
	{
		GLPVPFreePK* pFreePK = GLPVPFreePKField::GetInstance().FindbyMapID(m_pLandMan->GetMapID());
		if (pFreePK && pFreePK->IsBattle()) bBRIGHTEVENT = true;
	}
	/////////////////////////////////////////////////////////////////////////////

	// ???????? ??? ??????? 
	/*pvp tyranny, Juver, 2017/08/24 */
	/*school wars, Juver, 2018/01/19 */
	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( bview || bGuidBattleMap || bClubDeathMatch || bSCHOOL_FREEPK || bBRIGHTEVENT || 
		m_pLandMan->m_bPVPTyrannyMap || m_pLandMan->m_bPVPSchoolWarsMap || m_pLandMan->m_bPVPCaptureTheFlagMap ||
		m_pLandMan->m_bPVPEmperiumMap /*ufdev emperium 22-07-69*/ )
	{
		SendMsgViewAround((NET_MSG_GENERIC*)&NetMsgBrd);
	}
}

inline HRESULT GLChar::MsgReady ( NET_MSG_GENERIC* nmg )
{
	//	Note : ???? ???.
	//
	ReSetSTATE(EM_ACT_WAITING);
	return S_OK;
}

inline HRESULT GLChar::MsgMoveState ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_MOVESTATE *pNetMsg = reinterpret_cast<GLMSG::SNETPC_MOVESTATE*> ( nmg );

	DWORD dwOldActState = m_dwActState;

	if ( UserPrivilegeRank(m_dwUserLvl) >= USER_GM3 )
	{
		if ( pNetMsg->dwActState & EM_REQ_VISIBLENONE )	SetSTATE ( EM_REQ_VISIBLENONE );
		else											ReSetSTATE ( EM_REQ_VISIBLENONE );
		
		if ( pNetMsg->dwActState & EM_REQ_VISIBLEOFF )	SetSTATE ( EM_REQ_VISIBLEOFF );
		else											ReSetSTATE ( EM_REQ_VISIBLEOFF );
	}

	if ( pNetMsg->dwActState&EM_ACT_RUN )			SetSTATE(EM_ACT_RUN);
	else											ReSetSTATE(EM_ACT_RUN);

	if ( pNetMsg->dwActState & EM_ACT_PEACEMODE )	SetSTATE ( EM_ACT_PEACEMODE );
	else											ReSetSTATE ( EM_ACT_PEACEMODE );

	if ( dwOldActState != m_dwActState )
	{
		//	Note : ??????? ????? ??? ??? ????.
		float fVelo = GetMoveVelo ();

		m_actorMove.SetMaxSpeed ( fVelo );

		//	Note : ????? ??? Char???? ????? Msg?? ????.
		//
		GLMSG::SNETPC_MOVESTATE_BRD NetMsgFB;
		NetMsgFB.dwGaeaID = m_dwGaeaID;
		NetMsgFB.dwActState = m_dwActState;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );
	}

	return S_OK;
}

// *****************************************************
// Desc: ??? ???
// *****************************************************
inline HRESULT GLChar::MsgGoto ( NET_MSG_GENERIC* nmg )
{
	if ( m_bPassenger )  return S_OK;
	if( GLGaeaServer::GetInstance().m_bEmptyMsg ) return S_OK;
	// ?????? ?????? ??????? ????? ?? ????.
	if( GLGaeaServer::GetInstance().m_bEmptyMsg ) return S_OK;

	if ( m_sPMarket.IsOpen() ) return E_FAIL;

	/*dmk14 stun fix*/
	if ( m_bSTATE_STUN )	   return E_FAIL;

	// ??????? DEAD ??? DEAD Animation ???
	if ( IsSTATE(EM_ACT_DIE) )
	{
		//	Note : ???????? ??????? ???? ???.
		GLMSG::SNET_ACTION_BRD NetMsgBrd;
		NetMsgBrd.emCrow	= CROW_PC;
		NetMsgBrd.dwID		= m_dwGaeaID;
		NetMsgBrd.emAction	= GLAT_FALLING;

		//	Note : ????? ?????????.
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, (NET_MSG_GENERIC*) &NetMsgBrd );

		return E_FAIL;
	}

	GLMSG::SNETPC_GOTO *pNetMsg = reinterpret_cast<GLMSG::SNETPC_GOTO*> ( nmg );

	BOOL bRun = IsSTATE ( EM_ACT_RUN );				// ????? ????????
	BOOL bToRun = pNetMsg->dwActState&EM_ACT_RUN;   // ????? ?????

	// ???? ????
	if ( bRun != bToRun )
	{
		if ( bToRun )		SetSTATE(EM_ACT_RUN);
		else				ReSetSTATE(EM_ACT_RUN);
	}

	D3DXVECTOR3 vDist = m_vPos - pNetMsg->vCurPos;
	float fDist = D3DXVec3Length(&vDist);
	if ( fDist > 60.0f )
	{
		// ?????? ????? ?????? ?????? ( ?????? ??????? ???? )
		if ( m_Action == GLAT_TALK || m_Action == GLAT_GATHERING )
			return E_FAIL;
			
		TurnAction ( GLAT_IDLE );

		//	Note : ????? ????????? ??? ???? ????.
		//
		GLMSG::SNET_GM_MOVE2GATE_FB NetMsgFB;
		NetMsgFB.vPOS = m_vPos;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

		//	Note : ??????????? ??? ???? ????.
		//
		GLMSG::SNETPC_JUMP_POS_BRD NetMsgJump;
		NetMsgJump.dwGaeaID = m_dwGaeaID;
		NetMsgJump.vPOS = m_vPos;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgJump );

		return S_OK;
	}

	BeginMovePath ( pNetMsg->vTarPos );
	return S_OK;
}

// Shared navmesh application/broadcast; MsgGoto keeps its existing validations.
BOOL GLChar::BeginMovePath ( const D3DXVECTOR3& target )
{
	m_TargetID.vPos = target;
	TurnAction ( GLAT_MOVE );

	BOOL bSucceed = m_actorMove.GotoLocation
	(
		m_TargetID.vPos+D3DXVECTOR3(0,+10,0),
		m_TargetID.vPos+D3DXVECTOR3(0,-10,0)
	);

	if ( !bSucceed )
	{
		//CDebugSet::ToLogFile ( "m_actorMove.GotoLocation error : %f, %f, %f", m_TargetID.vPos.x, m_TargetID.vPos.y, m_TargetID.vPos.z );
	}

	if ( bSucceed )
	{
		float fVelo = GetMoveVelo ();
		m_actorMove.SetMaxSpeed ( fVelo );
	
		//	Note : ????? ??? Char???? ????? Msg?? ????.
		//
		GLMSG::SNETPC_GOTO_BRD NetMsgFB;
		NetMsgFB.dwGaeaID = m_dwGaeaID;
		NetMsgFB.dwActState = m_dwActState;
		NetMsgFB.vCurPos = m_vPos;
		NetMsgFB.vTarPos = m_TargetID.vPos;
		NetMsgFB.fDelay = 0.0f;

		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );
	}

	return bSucceed;
}

void GLChar::PassengerGoto ()
{
	if ( !m_sPassenger.Valid() ) return;
	if ( !m_bPassenger ) return;
	D3DXVECTOR3 vDist(0,0,0);
	D3DXVECTOR3 vPos(0,0,0);

	PGLCHAR pChar = m_pGLGaeaServer->GetChar ( m_sPassenger.GetDriver() );
	if ( !pChar )
	{
		goto _Eject_saddle;
	}
	if ( pChar && !pChar->m_bVehicle )
	{
		goto _Eject_saddle;
	}
	if ( pChar && m_bVehicle )	
	{
		goto _Eject_saddle;
	}

	if ( pChar->GetPosition() == GetPosition() ) return; 

	SITEM* pITEM = pChar->GET_SLOT_ITEMDATA(SLOT_VEHICLE);
	if ( !pITEM )
	{
		goto _Eject_saddle;
		return;
	}
	if ( pITEM->sVehicle.emVehicleType == VEHICLE_TYPE_BMX ) goto _Eject_saddle;
	switch ( pITEM->sVehicle.emVehicleType )
	{
	case VEHICLE_TYPE_BIKE:
		{
			if ( pITEM->sVehicle.bNoAcc )	break;
			
			switch ( pITEM->sVehicle.emVehicleSubType )
			{
			case VEHICLE_SUBTYPE_00:
			case VEHICLE_SUBTYPE_01:
			case VEHICLE_SUBTYPE_02:
				pITEM = NULL;
				SITEMCUSTOM &sItemCustom = pChar->m_sVehicle.GetSlotitembySuittype( SUIT_VEHICLE_PARTS_E );
				pITEM = GLItemMan::GetInstance().GetItem( sItemCustom.sNativeID );
				if ( !pITEM )	
				{
					goto _Eject_saddle; 
				}
				
				break;
			}
		}
		break;
	};
	
	if ( IsSTATE(EM_ACT_DIE) )
	{
		//	Note : ???????? ??????? ???? ???.

		GLMSG::SNET_ACTION_BRD NetMsgBrd;
		NetMsgBrd.emCrow	= CROW_PC;
		NetMsgBrd.dwID		= m_dwGaeaID;
		NetMsgBrd.emAction	= GLAT_FALLING;

		//	Note : ????? ?????????.
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, (NET_MSG_GENERIC*) &NetMsgBrd );
		goto _Eject_saddle;
	}

	SetSTATE(pChar->GetSTATE());

	vDist = m_vPos - pChar->GetPosition();
	vPos = pChar->GetPosition();
	float fDist = D3DXVec3Length(&vDist);
	if ( fDist > 5.0f )
	{
		D3DXVECTOR3 vDirection = pChar->GetPosition() - m_vPos;
		D3DXVec3Normalize ( &vDirection, &vDirection );
		m_vDir = vDirection;
		SetPosition(vPos);

		GLMSG::SNETPC_JUMP_POS_BRD NetMsgJump;
		NetMsgJump.dwGaeaID = m_dwGaeaID;
		NetMsgJump.vPOS = m_vPos;
		NetMsgJump.bPassenger = true;
		NetMsgJump.vDir = m_vDir;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgJump );
	}


	TurnAction ( GLAT_MOVE ); 

	BOOL bSucceed = m_actorMove.GotoLocation
	(
		vPos+D3DXVECTOR3(0,+10,0),
		vPos+D3DXVECTOR3(0,-10,0)
	);

	if ( !bSucceed )
	{
		//TEXTCONSOLEMSG_WRITE ( "m_actorMove.GotoLocation error : %f, %f, %f", vPos.x, vPos.y, vPos.z );
	}

	if ( bSucceed )
	{
		float fVelo = pChar->GetMoveVelo ();
		m_actorMove.SetMaxSpeed ( fVelo );
		SetSTATE(EM_ACT_PEACEMODE);
		D3DXVECTOR3 vDirection = pChar->GetPosition() - m_vPos;
		D3DXVec3Normalize ( &vDirection, &vDirection );
		m_vDir = vDirection;
		SetPosition(vPos);
	
		//	Note : ????? ??? Char???? ????? Msg?? ????.
		//
		GLMSG::SNETPC_GOTO_BRD NetMsgFB;
		NetMsgFB.dwGaeaID = m_dwGaeaID;
		NetMsgFB.dwActState = m_dwActState;
		NetMsgFB.vCurPos = m_vPos;
		NetMsgFB.vTarPos = vPos;
		NetMsgFB.fDelay = 0.0f;

		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );
	}

	return;

_Eject_saddle:
	if ( m_bPassenger )
	{
		m_sPassenger.Reset();
		pChar->m_sPassenger.Reset();
		m_bPassenger = false;
		GLMSG::SNET_PASSENGER_BRD NetMsgBRD;
		NetMsgBRD.dwGaeaID = m_dwGaeaID;
		NetMsgBRD.bActive = false;
		NetMsgBRD.dwDriverID = GAEAID_NULL;
		NetMsgBRD.dwPassengerID = GAEAID_NULL;
		NetMsgBRD.emTYPE = VEHICLE_TYPE_NONE;
		NetMsgBRD.sVehicleID = NATIVEID_NULL();
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );

		GLMSG::SNET_PASSENGER_CANCEL_TAR NetMsg;
		NetMsg.emCancel = EMPASSENGER_CANCEL_OTHER;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg );
		GLGaeaServer::GetInstance().SENDTOAGENT ( pChar->m_dwClientID, &NetMsg );
	}
}

inline HRESULT GLChar::MsgAttack ( NET_MSG_GENERIC* nmg )
{
	if( GLGaeaServer::GetInstance().m_bEmptyMsg )													return S_OK;
	if ( !IsValidBody() )																			return E_FAIL;
	if ( m_pLandMan && m_pLandMan->IsPeaceZone() )													return E_FAIL;

	GLMSG::SNETPC_ATTACK *pNetMsg = reinterpret_cast<GLMSG::SNETPC_ATTACK*> ( nmg );
	return BeginNormalAttack ( pNetMsg->emTarCrow, pNetMsg->dwTarID, pNetMsg->dwAniSel );
}

// Shared normal attack application. MsgAttack retains its original entry guards.
HRESULT GLChar::BeginNormalAttack ( EMCROW targetCrow, DWORD targetID, DWORD animation )
{
	m_dwANISUBSELECT = animation;
	m_TargetID.emCrow = targetCrow;
	m_TargetID.dwID = targetID;

	//	Note : ??? ???.
	//
	GLACTOR* pTARGET = GLGaeaServer::GetInstance().GetTarget ( m_pLandMan, m_TargetID );
	if ( !pTARGET )																					return E_FAIL;

	// ?????? ??? ???
	D3DXVECTOR3 vTarPos = pTARGET->GetPosition();
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
	WORD wAttackRange = pTARGET->GetBodyRadius() + GETBODYRADIUS() + GETATTACKRANGE() + 2;
	if ( ISLONGRANGE_ARMS() )	 wAttackRange += (WORD) GETSUM_TARRANGE();
	WORD wAttackAbleDis = wAttackRange + 7;

	if ( fDist > wAttackAbleDis )
	{
		//	Note : ??????.
		GLMSG::SNETPC_ATTACK_AVOID NetMsg;
		NetMsg.emTarCrow	= m_TargetID.emCrow;
		NetMsg.dwTarID		= m_TargetID.dwID;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, (NET_MSG_GENERIC*) &NetMsg );

		//	Note : ??? ??????????? ????? ????.
		//
		GLMSG::SNETPC_ATTACK_AVOID_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID	= m_dwGaeaID;
		NetMsgBrd.emTarCrow	= m_TargetID.emCrow;
		NetMsgBrd.dwTarID	= m_TargetID.dwID;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );
			
		return E_FAIL;
	}

	bool bFreePKMap		= m_pLandMan->IsFreePK();
	bool bGuidBattleMap = m_pLandMan->m_bGuidBattleMap;

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	//bool bBRIGHTEVENT   = GLGaeaServer::GetInstance().IsBRIGHTEVENT();
	bool bBRIGHTEVENT = false;
	if (m_pLandMan->m_bPVPFreePKMap)
	{
		GLPVPFreePK* pFreePK = GLPVPFreePKField::GetInstance().FindbyMapID(m_pLandMan->GetMapID());
		if (pFreePK && pFreePK->IsBattle()) bBRIGHTEVENT = true;
	}
	/////////////////////////////////////////////////////////////////////////////

	bool bSCHOOL_FREEPK = GLSchoolFreePK::GetInstance().IsON();
	if ( GetSchool() == pTARGET->GetSchool() )	bSCHOOL_FREEPK = false;

	bool bREACTIONALBE  = IsReActionable(pTARGET);
	if ( !bREACTIONALBE )																			return E_FAIL;

	//	Note : pc ??? pk ????? ??? ???? ????.
	if ( pTARGET->GetCrow()==CROW_PC )
	{
		PGLCHAR pCHAR = GLGaeaServer::GetInstance().GetChar ( m_TargetID.dwID );
		if ( pCHAR )
		{

			// ?????? ??? ?????? ?????????? ???? ????
			if ( pCHAR->m_sCONFTING.IsPOWERFULTIME () )	
				return E_FAIL;
			// ???? ??? ?????? ?????????? ???? ????
			if ( m_sCONFTING.IsPOWERFULTIME() )			
				return E_FAIL;

			bool bClubBattle = false;
			bool bClubDeathMatch = false;
			
			if ( m_pLandMan->IsClubBattleZone() )
			{	
				GLClubMan &cClubMan = m_pGLGaeaServer->GetClubMan();
				GLCLUB *pMyClub = cClubMan.GetClub ( m_dwGuild );
				GLCLUB *pTarClub = cClubMan.GetClub ( pCHAR->m_dwGuild );

				if ( pMyClub && pTarClub )
				{
					bool bClub = pMyClub->IsBattle( pCHAR->m_dwGuild );
					bool bAlliance = pMyClub->IsBattleAlliance ( pTarClub->m_dwAlliance );
					bClubBattle = (bClub || bAlliance);
				}				
			}

			if ( m_pLandMan->m_bClubDeathMatchMap )
			{
				GLClubDeathMatch* pCDM = GLClubDeathMatchFieldMan::GetInstance().Find( m_pLandMan->m_dwClubMapID );
				if ( pCDM && pCDM->IsBattle() ) bClubDeathMatch = true;
			}

			/*pvp tyranny, Juver, 2017/08/24 */
			bool bPVPTyranny = false;
			if ( m_pLandMan->m_bPVPTyrannyMap && GLPVPTyrannyField::GetInstance().IsBattle() )
				bPVPTyranny = true;

			/*school wars, Juver, 2018/01/19 */
			bool bPVPSchoolWars = false;
			if ( m_pLandMan->m_bPVPSchoolWarsMap && GLPVPSchoolWarsField::GetInstance().IsBattle() )
				bPVPSchoolWars = true;

			/*pvp capture the flag, Juver, 2018/01/31 */
			bool bPVPCaptureTheFlag = false;
			if ( m_pLandMan->m_bPVPCaptureTheFlagMap && GLPVPCaptureTheFlagField::GetInstance().IsBattle() )
				bPVPCaptureTheFlag = true;

			/*ufdev emperium 22-07-69*/
			bool bPVPEmperium = false;
			if ( m_pLandMan->m_bPVPEmperiumMap && GLPVPEmperiumField::GetInstance().IsBattle() )
				bPVPEmperium = true;

			/*pvp tyranny, Juver, 2017/08/24 */
			/*school wars, Juver, 2018/01/19 */
			/*pvp capture the flag, Juver, 2018/01/31 */
			if ( !(bGuidBattleMap || bClubDeathMatch || bSCHOOL_FREEPK || bFreePKMap || bBRIGHTEVENT || IsConflictTarget(pTARGET) || bClubBattle || 
				bPVPTyranny || bPVPSchoolWars || bPVPCaptureTheFlag || bPVPEmperium /*ufdev emperium 22-07-69*/ ) )
			{
				//	Note : ?????? ??????? ???? ??????? ????? ???????? ????????? 
				//		????? ?????????? ??????.
				if ( !IS_PLAYHOSTILE(pCHAR->m_dwCharID) && !pCHAR->ISOFFENDER() )
				{
					int nBRIGHT(GLCONST_CHAR::nPK_TRY_BRIGHT_POINT), nLIFE(GLCONST_CHAR::nPK_TRY_LIVING_POINT);

					//	Note : ?????? ???.
					m_nBright += nBRIGHT;

					GLMSG::SNETPC_UPDATE_BRIGHT NetMsg;
					NetMsg.nBright = m_nBright;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

					GLMSG::SNETPC_UPDATE_BRIGHT_BRD NetMsgBrd;
					NetMsgBrd.dwGaeaID = m_dwGaeaID;
					NetMsgBrd.nBright = m_nBright;
					SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

					//	Note : ??????? ???.
					m_nLiving += nLIFE;

					GLMSG::SNETPC_UPDATE_LP NetMsgLp;
					NetMsgLp.nLP = m_nLiving;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgLp);

					//	Note : ???????? ??? ???.
					GLITEMLMT::GetInstance().ReqAction
					(
						m_dwCharID,					//	?????.
						EMLOGACT_HOSTILE,			//	????.
						ID_CHAR, pCHAR->m_dwCharID,	//	????.
						0,							//	exp
						nBRIGHT,					//	bright
						nLIFE,						//	life
						0							//	money
					);
				}
			}

			if ( !IsConflictTarget(pTARGET) )
			{
				//	Note : ???? ????????? ?????? ???. ( pk )
				AddPlayHostile ( pCHAR->m_dwCharID, TRUE, bClubBattle );

				//	Note : ???? ????????? ?????? ???. ( PK )
				pCHAR->AddPlayHostile ( m_dwCharID, FALSE, bClubBattle);
			}

			STARGETID sTargetID = STARGETID ( CROW_PC, m_dwGaeaID, m_vPos );
			
			// ??????? ???????? ??? ???? ??????? ????
			// ?????
			PGLPETFIELD pEnemyPet = GLGaeaServer::GetInstance().GetPET ( pCHAR->m_dwPetGUID );
			if ( pEnemyPet && pEnemyPet->IsValid () && !pEnemyPet->IsSTATE ( EM_PETACT_ATTACK ) )
			{
				D3DXVECTOR3 vOwnerPos, vDist;
				float fDist;
				vOwnerPos = pCHAR->GetPosition ();
				vDist = pEnemyPet->m_vPos - vOwnerPos;
				fDist = D3DXVec3Length(&vDist);

				// ??????? ??? ?????? 
				if ( fDist <= GLCONST_PET::fWalkArea )
				{
					pEnemyPet->ReSetAllSTATE ();
					pEnemyPet->SetSTATE ( EM_PETACT_ATTACK );

					GLMSG::SNETPET_ATTACK NetMsg;
					NetMsg.sTarID = sTargetID;
					GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsg );
					
					GLMSG::SNETPET_ATTACK_BRD NetMsgBRD;
					NetMsgBRD.dwGUID = pEnemyPet->m_dwGUID;
					NetMsgBRD.sTarID = sTargetID;
					pCHAR->SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
				}
			}
			// ?????? Summon Attack ???

			/*skill summon, Juver, 2017/10/09 */
			for ( int ii=0; ii<SKILL_SUMMON_MAX_CLIENT_NUM; ++ii )
			{
				PGLSUMMONFIELD pEnemySummon = GLGaeaServer::GetInstance().GetSummon ( pCHAR->m_dwSummonGUID_FLD[ii] );
				if ( pEnemySummon && pEnemySummon->IsValid () && !pEnemySummon->IsSTATE ( EM_SUMMONACT_ATTACK ) && 
					pEnemySummon->GetAttackTarget( sTargetID ) )
				{
					D3DXVECTOR3 vOwnerPos, vDist;
					float fDist;
					vOwnerPos = pCHAR->GetPosition ();
					vDist = pEnemySummon->m_vPos - vOwnerPos;
					fDist = D3DXVec3Length(&vDist);

					// ??????? ??? ?????? 
					//if ( fDist <= pEnemySummon->m_fWalkArea )
					{
						pEnemySummon->SetAttackTarget( sTargetID );
					}
				}
			}
			

			// ??????
			PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
			if ( pMyPet && pMyPet->IsValid () && !pMyPet->IsSTATE ( EM_PETACT_ATTACK ) )
			{
				D3DXVECTOR3 vDist;
				float fDist;
				vDist = pMyPet->m_vPos - m_vPos;
				fDist = D3DXVec3Length(&vDist);

				// ??????? ??? ?????? 
				if ( fDist <= GLCONST_PET::fWalkArea )
				{
					pMyPet->ReSetAllSTATE ();
					pMyPet->SetSTATE ( EM_PETACT_ATTACK );

					m_TargetID.vPos = pCHAR->GetPosition ();

					GLMSG::SNETPET_ATTACK NetMsg;
					NetMsg.sTarID = m_TargetID;
					GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
					
					GLMSG::SNETPET_ATTACK_BRD NetMsgBRD;
					NetMsgBRD.dwGUID = pMyPet->m_dwGUID;
					NetMsgBRD.sTarID = m_TargetID;
					SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
				}
			}
		}
	}else if ( pTARGET->GetCrow()==CROW_SUMMON )
	{
		STARGETID sTargetID = STARGETID ( CROW_PC, m_dwGaeaID, m_vPos );

		// Summon Attack ???
		PGLSUMMONFIELD pEnemySummon = GLGaeaServer::GetInstance().GetSummon ( m_TargetID.dwID );
		if ( pEnemySummon && pEnemySummon->IsValid () && !pEnemySummon->IsSTATE ( EM_SUMMONACT_ATTACK ) && 
			pEnemySummon->GetAttackTarget( sTargetID ) )
		{
			/*D3DXVECTOR3 vOwnerPos, vDist;
			float fDist;
			vOwnerPos = pEnemySummon->m_pOwner->GetPosition ();
			vDist = pEnemySummon->m_vPos - vOwnerPos;
			fDist = D3DXVec3Length(&vDist);

			if ( fDist <= pEnemySummon->m_fWalkArea )*/
			{
				pEnemySummon->SetAttackTarget( sTargetID );
			}
		}
	}

	EMSLOT emRHand = GetCurRHand();
	EMSLOT emLHand = GetCurLHand();
    
	EMANI_SUBTYPE emANISUBTYPE = CHECK_ATTACK_ANISUB ( m_pITEMS[emRHand], m_pITEMS[emLHand] );

	GLCONST_CHARCLASS &ConstCharClass = GLCONST_CHAR::cCONSTCLASS[m_CHARINDEX];
	VECANIATTACK &vecAniAttack = ConstCharClass.m_ANIMATION[AN_ATTACK][emANISUBTYPE];
	if ( vecAniAttack.empty() )		return E_FAIL;
	if ( vecAniAttack.size() <= m_dwANISUBSELECT )	m_dwANISUBSELECT = 0;

	const SANIATTACK &sAniAttack = vecAniAttack[m_dwANISUBSELECT];
	WORD wStrikeNum = sAniAttack.m_wDivCount;

	m_TargetID.vPos = pTARGET->GetPosition();

	//	Note : ?????? ???????? ???.
	//
	EMBEGINATTACK_FB emBeginFB = BEGIN_ATTACK(wStrikeNum);
	if ( emBeginFB!=EMBEGINA_OK && emBeginFB!=EMBEGINA_SP )		return E_FAIL;

	//	Note : ??? ?????? ????? ?????, ??????? ????? ???.
	//
	CheckInstanceItem ();

	//	Note : ???? ????? ???.
	//
	BOOL bLowSP = (emBeginFB==EMBEGINA_SP) ? TRUE: FALSE;
	PreStrikeProc ( FALSE, bLowSP );

	//	Note : ???? ????.
	//
	TurnAction ( GLAT_ATTACK );

	//	Note : ???? ?????? - ????? ??? Char???? ????? Msg?? ????.
	//
	GLMSG::SNETPC_ATTACK_BRD NetMsgFB;
	NetMsgFB.dwGaeaID = m_dwGaeaID;
	NetMsgFB.emTarCrow = targetCrow;
	NetMsgFB.dwTarID = targetID;
	NetMsgFB.dwAniSel = m_dwANISUBSELECT;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );

	// ???? ??????? ???? ???????? ????
	if ( pTARGET->GetCrow()==CROW_MOB )
	{
		PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
		if ( pMyPet && pMyPet->IsValid () && !pMyPet->IsSTATE ( EM_PETACT_ATTACK ) )
		{
			D3DXVECTOR3 vDist;
			float fDist;
			vDist = pMyPet->m_vPos - m_vPos;
			fDist = D3DXVec3Length(&vDist);

			// ??????? ??? ?????? 
			if ( fDist <= GLCONST_PET::fWalkArea )
			{
				GLMSG::SNETPET_ATTACK NetMsg;
				NetMsg.sTarID = m_TargetID;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
				
				GLMSG::SNETPET_ATTACK_BRD NetMsgBRD;
				NetMsgBRD.dwGUID = m_dwPetGUID;
				NetMsgBRD.sTarID = m_TargetID;
				SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
			}
		}
	}

	/*skill summon, Juver, 2017/10/11 */
	ReTargetSummon( STARID(m_TargetID.emCrow,m_TargetID.dwID) );

	return S_OK;
}

inline HRESULT GLChar::MsgAttackCancel ( NET_MSG_GENERIC* nmg )
{
	//	Note : ??? ???.
	if ( IsACTION(GLAT_ATTACK) )	TurnAction ( GLAT_IDLE );

	//	Note : ????? ??? Char???? ????? Msg?? ????.
	//
	GLMSG::SNETPC_ATTACK_CANCEL_BRD NetMsgFB;
	NetMsgFB.dwGaeaID = m_dwGaeaID;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgFB );

	return S_OK;
}

inline HRESULT GLChar::MsgGatheringCancel ( NET_MSG_GENERIC* nmg )
{
	//	Note : ??? ???.
	if ( IsACTION(GLAT_GATHERING) )	TurnAction ( GLAT_IDLE );
	return S_OK;
}

void GLChar::ReSetStartMap()
{
	// ??????? ?? ????? ???? ???? ????? ??????.
	m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
	m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[m_wSchool];
	m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);

	// ??????? ???? (??????? ?????????)
	GLMSG::SNETPC_UPDATE_STARTCALL NetMsg;
	NetMsg.sStartMapID   = m_sStartMapID;
	NetMsg.dwStartGateID = m_dwStartGate;
	NetMsg.vStartPos	 = m_vStartPos;

	// ????????? ???
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

	// Agent?? ???
	GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg );		

	return;
}

BOOL GLChar::CheckStartMap()
{
	GLLandMan *pLandMan=NULL;
	DWORD dwGenGate = 0;
	pLandMan = GLGaeaServer::GetInstance().GetByMapID ( m_sStartMapID );

	if ( pLandMan && pLandMan->m_bClubDeathMatchMap )
	{
		if ( GLCONST_CHAR::bPKLESS ) return FALSE;	

	    GLClubDeathMatch *pCDM = GLClubDeathMatchFieldMan::GetInstance().Find ( pLandMan->m_dwClubMapID );
		if ( pCDM && !pCDM->IsEnterMap( m_dwGuild ) )	return FALSE;
		
		GLCLUB* pClub = GLGaeaServer::GetInstance().GetClubMan().GetClub ( m_dwGuild );
		if ( !pClub ) return FALSE;
		if ( pClub->GetAllBattleNum() > 0 ) return FALSE;
		if ( !pClub->IsMemberFlgCDM(m_dwCharID) )	return FALSE;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	/*school wars, Juver, 2018/01/19 */
	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( pLandMan && ( pLandMan->m_bPVPTyrannyMap || pLandMan->m_bPVPSchoolWarsMap || pLandMan->m_bPVPCaptureTheFlagMap || pLandMan->m_bPVPEmperiumMap /*ufdev emperium 22-07-69*/ ) )
	{
		return FALSE;
	}

	if ( pLandMan && pLandMan->GetLandGateMan().FindLandGate(m_dwStartGate) ) 		
	{
		return TRUE;
	}
	
	return FALSE;

}

/*dmk14 map item requirement check*/
void GLChar::DoRebirthStartMapItem ()
{
	SMAPNODE *pMapNode = GLGaeaServer::GetInstance().FindMapNode ( m_sStartMapID );
	if ( pMapNode )
	{
		SNATIVEID sMAPID(false);
		DWORD dwGATEID(UINT_MAX);
		D3DXVECTOR3 vPOS(FLT_MAX,FLT_MAX,FLT_MAX);

		sMAPID = m_sStartMapID;
		dwGATEID = m_dwStartGate;

		GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
		GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

		/*skill summon, Juver, 2017/10/09 */
		for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
			GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

		if ( pMapNode->dwFieldSID!=GLGaeaServer::GetInstance().GetFieldSvrID() )
		{
			GLMSG::SNETPC_REQ_RECALL_AG NetMsgAg;
			NetMsgAg.sMAPID = sMAPID;
			NetMsgAg.dwGATEID = dwGATEID;
			NetMsgAg.vPOS = vPOS;
			GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAg );
		}
		//	Note : ???? ??? ?????? ???.
		else
		{
			GLMSG::SNETPC_REQ_RECALL_FB	NetMsgFB;
			SNATIVEID sCurMapID = m_sMapID;

			BOOL bOK = GLGaeaServer::GetInstance().RequestInvenRecallThisSvr ( this, sMAPID, dwGATEID, vPOS );
			if ( bOK )
			{
				// ?????? ??????? ????
				if ( sCurMapID != sMAPID )
				{
					for ( int i=0; i<EMBLOW_MULTI; ++i )		DISABLEBLOW ( i );
					for ( int i=0; i<SKILLFACT_SIZE; ++i )		DISABLESKEFF ( i );
					DISABLEALLLANDEFF();
				}

				ResetAction();

				//	Note : ?? ??? ?????? ???.
				//
				NetMsgFB.emFB = EMREQ_RECALL_FB_OK;
				NetMsgFB.sMAPID = sMAPID;
				NetMsgFB.vPOS = m_vPos;
				GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );
			}			
		}
	}
}

inline void GLChar::DoReBirth2StartMap ()
{
	SNATIVEID nidSTARTMAP = m_sStartMapID;
	DWORD dwSTARTGATE = m_dwStartGate;

	//	???.
	GLLandMan *pLandMan=NULL;
	DWORD dwGenGate = 0;


	//	???????? ??? 
	if ( CheckStartMap() )
	{
		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidSTARTMAP );
		if ( pLandMan )
		{
			BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, pLandMan->GetMapID(), dwSTARTGATE, D3DXVECTOR3(0,0,0) );
			if ( !bOk )	DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () bOk false" );
			return;
		}
		else
		{
			//	????? ???? ???
			DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () pLandMan NULL" );
			return;
		}
	}
	else	//	????????? ???
	{
		// ??????? ?? ????? ???? ???? ????? ??????.
		ReSetStartMap();

		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( m_sStartMapID );
		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
			if ( !pLandGateMan->FindLandGate ( m_dwStartGate ) )
			{
				DEBUGMSG_WRITE ( "(Revive) - Default gate is a failure. school %d", m_wSchool );
				return;
			}
			else
			{
//				m_bEntryFailed = TRUE;
				BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, pLandMan->GetMapID(), m_dwStartGate, D3DXVECTOR3(0,0,0) );	
				if ( !bOk )	DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () bOk false" );
				return;
			}
		}
		else
		{
			DEBUGMSG_WRITE ( "(Revive) - Default map is a failure. school %d", m_wSchool );
			return;
		}
	}

	return;

/*


	//	????? Map?? Gate ????? ???.
	if ( nidSTARTMAP!=NATIVEID_NULL() )
	{
		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidSTARTMAP );

		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
			if ( pLandGateMan->FindLandGate(dwSTARTGATE)==NULL )
			{
				//PDXLANDGATE pLandGate = pLandGateMan->GetListLandGate();
				//if ( !pLandGate )	pLandMan = NULL;	//	Gate?? ????? ???? ???? ????? ?? ????.
				//else
				//{
				//	dwGenGate = pLandGate->GetGateID();	//	???? Gate ???? ????.
				//}
				// ??????? ?? ????? ???? ???? ????? ??????.
				m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
				m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[m_wSchool];
				m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);

				// ??????? ???? (??????? ?????????)
				GLMSG::SNETPC_UPDATE_STARTCALL NetMsg;
				NetMsg.sStartMapID   = m_sStartMapID;
				NetMsg.dwStartGateID = m_dwStartGate;
				NetMsg.vStartPos	 = m_vStartPos;

				// ????????? ???
				GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

				// Agent?? ???
				GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg );

				pLandMan = GLGaeaServer::GetInstance().GetByMapID ( m_sStartMapID );
				DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
				if ( !pLandGateMan->FindLandGate ( m_dwStartGate ) )
				{
					DEBUGMSG_WRITE ( "Gate == NULL (Revive) - Default gate is a failure. school %d", m_wSchool );
					return;
				}else{
					dwGenGate = m_dwStartGate;
				}

				m_bEntryFailed = TRUE;
			}
			else	dwGenGate = dwSTARTGATE;
		}
	}

	if ( !pLandMan )
	{
		SNATIVEID nidSTARTMAP = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
		DWORD dwSTARTGATE = GLCONST_CHAR::dwSTARTGATE[m_wSchool];

		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidSTARTMAP );
		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = &pLandMan->GetLandGateMan();
			if ( !pLandGateMan->FindLandGate ( dwSTARTGATE ) )
			{
				DEBUGMSG_WRITE ( "(Revive) - Default gate is a failure. school %d", m_wSchool );
				return;
			}
			else
			{
				dwGenGate = dwSTARTGATE;
			}
		}
	}

	if ( !pLandMan )
	{
		DEBUGMSG_WRITE ( "(Revive) - Default map is a failure. school %d", m_wSchool );
		return;
	}

	//	Note : ??? map?? ??? gate ????, ????? ??? ???? ??.
	BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, pLandMan->GetMapID(), dwGenGate, D3DXVECTOR3(0,0,0) );
	if ( !bOk )
	{
		DEBUGMSG_WRITE ( "GLGaeaServer::GetInstance().RequestReBirth () bOk false" );
		return;
	}
*/
}

// *****************************************************
// Desc: ?????? ??? ( Ageng->Field )
// *****************************************************
inline HRESULT GLChar::MsgReqReBirth ( NET_MSG_GENERIC* nmg )
{
	// Controlled event actors revive only through their native event controller/gate.
	if (RanLife::GMEventOwnsActor(*this)) return S_FALSE;
	if ( !IsSTATE(EM_ACT_DIE) )
	{
		DEBUGMSG_WRITE ( "GLChar::MsgReqReBirth IsSTATE(EM_ACT_DIE) false" );
		return S_OK;
	}

	if( m_bDeathTimer )
	{
		//emulator dont send packets to agent
		//fastrevive fix
		GLMSG::SNETPC_REQ_REVIVE_DEATHTIMER_FB NetMsgFB;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return FALSE;
	}

	// Scoped clientless hunters have no gate checkpoint. Resolve the actual
	// monster-area rebirth BEFORE clearing death or recovering HP. A failed
	// placement must leave the actor dead for the normal maintenance retry.
	bool ranLifeDeploymentRebirth=false;
	const RanLife::HuntDeployment* deployment=IsRanLifePersistent() ?
		GLGaeaServer::GetInstance().GetRanLifeDeployment(GetRanLifeUserNum()) : NULL;
	if (deployment)
	{
		SNATIVEID target;
		target.dwID=deployment->map;
		if (!GLGaeaServer::GetInstance().RequestReBirth(m_dwGaeaID,target,UINT_MAX,m_vPos))
			return S_FALSE;
		ranLifeDeploymentRebirth=true;
	}

	//	??? ??? ??.
	ReSetSTATE(EM_ACT_DIE);

	//  ??? ???????? ???? ????? ??? ?????? ???????.
	GLMSG::SNETPC_REQ_REBIRTH *pNetMsg = (GLMSG::SNETPC_REQ_REBIRTH *) nmg;
	if( pNetMsg->bRegenEntryFailed && !ranLifeDeploymentRebirth )
	{
		m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[m_wSchool];
		m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[m_wSchool];
		m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);
	}

	//	Note : ?????? ??????????? ???????? ??? ???.
	//
	if (!ranLifeDeploymentRebirth) DoReBirth2StartMap ();

	//	????? ??? ???.
	m_fGenAge = 0.0f;
	GLCHARLOGIC::INIT_RECOVER();
	TurnAction ( GLAT_IDLE );

	//	Note : ????? ????? ????.
	ReBirthDecExp ();

	// PET
	// ??????? Pet ????
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	??? ??? ?????.
	GLMSG::SNETPC_REQ_REBIRTH_FB NetMsg;
	NetMsg.sMapID = m_pLandMan->GetMapID();
	NetMsg.vPos = GetPosition();
	NetMsg.wNowHP = m_sHP.wNow;
	NetMsg.wNowMP = m_sMP.wNow;
	NetMsg.wNowSP = m_sSP.wNow;
	NetMsg.bRegenEntryFailed = pNetMsg->bRegenEntryFailed;

	//	Note : ?????? ??? ???.
	// ?????? ????? ?????? ??? ???? ??????? ??? ??? ?????? ?????? ?????.
	//{
	//	EMIDTYPE emKILL = ID_MOB;
	//	if ( m_sAssault.emCrow==CROW_PC )	emKILL = ID_CHAR;

	//	GLITEMLMT::GetInstance().ReqAction
	//		(
	//		m_dwCharID,					//	?????.
	//		EMLOGACT_DIE,				//	????.
	//		emKILL, 0,					//	????.
	//		m_nDECEXP,					// exp
	//		0,							// bright
	//		0,							// life
	//		0							// money
	//		);
	//}


	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);

	return S_OK;
}

// *****************************************************
// Desc: ?????? ??? (????? ???)
// *****************************************************
inline HRESULT GLChar::MsgReqRevive ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_REVIVE *pNetMsg = (GLMSG::SNETPC_REQ_REVIVE *)nmg;
	GLMSG::SNETPC_REQ_REVIVE_FB MsgFB;

	if ( m_bDeathTimer )
	{
		//fastrevive fix
		GLMSG::SNETPC_REQ_REVIVE_DEATHTIMER_FB NetMsgFB;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return FALSE;
	}

	// ??????? ?????
	SITEM* pITEM = GET_SLOT_ITEMDATA(SLOT_NECK);
	if ( !pITEM )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime ( pITEM->sBasicOp.sNativeID ) )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

/*
	// ????? ????
	if ( pITEM->sBasicOp.emItemType != ITEM_REVIVE )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
*/
	// ?????? ????? ??????????
	if ( pITEM->sDrugOp.emDrug!=ITEM_DRUG_CALL_REVIVE )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// ??????????
	if ( m_pLandMan && m_pLandMan->m_bGuidBattleMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// ?????????? ??
	if ( m_pLandMan->m_bClubDeathMatchMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( m_pLandMan->m_bPVPTyrannyMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( m_pLandMan->m_bPVPSchoolWarsMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*ufdev emperium 22-07-69*/
	if ( m_pLandMan->m_bPVPEmperiumMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( m_pLandMan->m_bPVPCaptureTheFlagMap )
	{
		MsgFB.emFB = EMREQ_REVIVE_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : ????? ???.
	//SITEMCUSTOM &sCUSTOM = m_PutOnItems[SLOT_NECK];

	//	Note : ???? ????? ???.
	//
	DoDrugSlotItem(SLOT_NECK);

	//	Note : ??? map?? ??? gate ????, ????? ??? ???? ??.
	BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, m_pLandMan->GetMapID(), UINT_MAX, m_vPos );
	if ( !bOk )
	{
		DEBUGMSG_WRITE ( "????? ??? ?????? ?????? ???! GLGaeaServer::GetInstance().RequestReBirth ()" );
		return E_FAIL;
	}

	//	??? ??? ??.
	ReSetSTATE(EM_ACT_DIE);

	//	????? ??? ???.
	m_fGenAge = 0.0f;
	GLCHARLOGIC::INIT_RECOVER(100);
	TurnAction ( GLAT_IDLE );	

	// PET
	// ??????? Pet ????
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	??? ??? ?????.
	GLMSG::SNETPC_REQ_REBIRTH_FB NetMsg;
	NetMsg.sMapID = m_pLandMan->GetMapID();
	NetMsg.vPos = GetPosition();
	NetMsg.wNowHP = m_sHP.wNow;
	NetMsg.wNowMP = m_sMP.wNow;
	NetMsg.wNowSP = m_sSP.wNow;

	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);

	// ????? ??? ??? ?????? ???
	MsgFB.emFB = EMREQ_REVIVE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	////	Note : ?????? ??? ???.
	// ?????? ????? ?????? ??? ???? ??????? ??? ??? ????? ???? ???? ?????.
	{

		GLITEMLMT::GetInstance().ReqAction
			(
			m_dwCharID,					//	?????.
			EMLOGACT_RESTORE,			//	????.
			ID_CHAR, 0,					//	????.
			m_nDECEXP,					// exp
			0,							// bright
			0,							// life
			0							// money
			);
	}

	return S_OK;
}

HRESULT GLChar::MsgReqRecovery ( NET_MSG_GENERIC* nmg )
{
	/*recovery exp setting, Juver, 2017/11/18 */
	if ( !RANPARAM::bFeatureUseRecoveryEXP )	return E_FAIL;
	
	if ( m_bDeathTimer )
	{
		//fastrevive fix
		GLMSG::SNETPC_REQ_REVIVE_DEATHTIMER_FB NetMsgFB;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return FALSE;
	}

	GLMSG::SNETPC_REQ_RECOVERY *pNetMsg = (GLMSG::SNETPC_REQ_RECOVERY *)nmg;
	GLMSG::SNETPC_REQ_RECOVERY_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;

	nReExp = GetReExp();
	nDecMoney = GetReExpMoney ( nReExp );

	if ( nDecMoney > m_lnMoney )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOMONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( nReExp <= 0  )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOREEXP;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}


	// ??????????
	if ( m_pLandMan && m_pLandMan->m_bGuidBattleMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// ????????????
	if ( m_pLandMan->m_bClubDeathMatchMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( m_pLandMan->m_bPVPTyrannyMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( m_pLandMan->m_bPVPSchoolWarsMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*ufdev emperium 22-07-69*/
	if ( m_pLandMan->m_bPVPEmperiumMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( m_pLandMan->m_bPVPCaptureTheFlagMap )
	{
		MsgFB.emFB = EMREQ_RECOVERY_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : ??? map?? ??? gate ????, ????? ??? ???? ??.
	BOOL bOk = GLGaeaServer::GetInstance().RequestReBirth ( m_dwGaeaID, m_pLandMan->GetMapID(), UINT_MAX, m_vPos );
	if ( !bOk )
	{
		DEBUGMSG_WRITE ( "????? ??? ?????? ?????? ???! GLGaeaServer::GetInstance().RequestReBirth ()" );
		return E_FAIL;
	}

	//	??? ??? ??.
	ReSetSTATE(EM_ACT_DIE);

	//	????? ??? ???.
	m_fGenAge = 0.0f;
	GLCHARLOGIC::INIT_RECOVER(100);
	TurnAction ( GLAT_IDLE );
	
	if ( m_nDECEXP > m_sExperience.lnNow ) m_nDECEXP = m_sExperience.lnNow;

	if ( m_nDECEXP >= nReExp ) m_nDECEXP -= nReExp;

	CheckMoneyUpdate( m_lnMoney, nDecMoney, FALSE, "Recovery Exp" );
	m_bMoneyUpdate = TRUE;

	m_lnMoney -= nDecMoney;

	ReBirthDecExp ();

	m_lnReExp = 0;	// ????? ??? ????? 0???? ????

	// PET
	// ??????? Pet ????
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	??? ??? ?????.
	GLMSG::SNETPC_REQ_REBIRTH_FB NetMsg;
	NetMsg.sMapID = m_pLandMan->GetMapID();
	NetMsg.vPos = GetPosition();
	NetMsg.wNowHP = m_sHP.wNow;
	NetMsg.wNowMP = m_sMP.wNow;
	NetMsg.wNowSP = m_sSP.wNow;

	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);

	// ????? ??? ???? ???
	MsgFB.emFB = EMREQ_RECOVERY_FB_OK;
	MsgFB.nReExp = nReExp;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	
	//	????? ??? ???
	{

		GLITEMLMT::GetInstance().ReqAction
			(
			m_dwCharID,					//	?????.
			EMLOGACT_RECOVERY,			//	????.
			ID_CHAR, 0,					//	????.
			nReExp,						// exp
			0,							// bright
			0,							// life
			(int)nDecMoney				// money
			);
	}

	return S_OK;
}


// ?????? ????????? ?????.
HRESULT GLChar::MsgReqGetExpRecovery ( NET_MSG_GENERIC* nmg )
{
	//fastrevive fix
	if ( m_bDeathTimer )
	{
		GLMSG::SNETPC_REQ_REVIVE_DEATHTIMER_FB NetMsgFB;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return FALSE;
	}
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY *pNetMsg = (GLMSG::SNETPC_REQ_GETEXP_RECOVERY *)nmg;
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;
	LONGLONG nDecExp = 0;

	nDecExp = m_nDECEXP;
	if ( nDecExp > m_sExperience.lnNow ) nDecExp = m_sExperience.lnNow;

	nReExp = GetReExp();
	nDecMoney = GetReExpMoney ( nReExp );

	
	MsgFB.nDecExp = nDecExp;
	MsgFB.nReExp = nReExp;
	MsgFB.nDecMoney = nDecMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);	

	return S_OK;
}

//	????? ????????? ??????. NPC
HRESULT GLChar::MsgReqGetExpRecoveryNpc ( NET_MSG_GENERIC* nmg )
{
// ????????_????_Npc
#if defined( _RELEASED ) || defined ( KRT_PARAM ) || defined ( KR_PARAM ) || defined ( TH_PARAM ) || defined ( MYE_PARAM ) || defined ( MY_PARAM ) || defined ( PH_PARAM ) || defined ( CH_PARAM ) || defined ( TW_PARAM ) || defined ( HK_PARAM ) || defined ( GS_PARAM )
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY_NPC *pNetMsg = (GLMSG::SNETPC_REQ_GETEXP_RECOVERY_NPC *)nmg;
	GLMSG::SNETPC_REQ_GETEXP_RECOVERY_NPC_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;

	nReExp = m_lnReExp;
	nDecMoney = GetReExpMoney ( nReExp );	

	MsgFB.nReExp = nReExp;
	MsgFB.nDecMoney = nDecMoney;
	MsgFB.dwNPCID = pNetMsg->dwNPCID;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);	
#endif

	return S_OK;
}

//	??????? ??????.
HRESULT GLChar::MsgReqRecoveryNpc ( NET_MSG_GENERIC* nmg )
{
// ????????_????_Npc
#if defined( _RELEASED ) || defined ( KRT_PARAM ) || defined ( KR_PARAM ) || defined ( TH_PARAM ) || defined ( MYE_PARAM ) || defined ( MY_PARAM ) || defined ( PH_PARAM ) || defined ( CH_PARAM ) || defined ( TW_PARAM ) || defined ( HK_PARAM ) || defined ( GS_PARAM )
	GLMSG::SNETPC_REQ_RECOVERY_NPC *pNetMsg = (GLMSG::SNETPC_REQ_RECOVERY_NPC *)nmg;
	GLMSG::SNETPC_REQ_RECOVERY_NPC_FB MsgFB;

	LONGLONG nReExp = 0;
	LONGLONG nDecMoney = 0;

	nReExp = m_lnReExp;
	nDecMoney = GetReExpMoney ( nReExp );

	if ( nDecMoney > m_lnMoney )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_NOMONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( nReExp <= 0  )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_NOREEXP;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// NPC ?? 
	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
	if ( !pCrow )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )
	{
		MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_NOTUSE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	CheckMoneyUpdate( m_lnMoney, nDecMoney, FALSE, "Recovery Exp To Npc" );
	m_bMoneyUpdate = TRUE;

	m_sExperience.lnNow += m_lnReExp;
	m_lnMoney -= nDecMoney;
	m_lnReExp = 0;	// ????? ??? ????? 0???? ????		
	
	// ????? ??? ???? ???
	MsgFB.emFB = EMREQ_RECOVERY_NPC_FB_OK;
	MsgFB.nReExp = nReExp;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	
	//	????? ??? ???
	{

		GLITEMLMT::GetInstance().ReqAction
			(
			m_dwCharID,					//	?????.
			EMLOGACT_RECOVERY_NPC,		//	????.
			ID_CHAR, 0,					//	????.
			nReExp,						// exp
			0,							// bright
			0,							// life
			(int)nDecMoney				// money
			);
	}

#endif
	
	return S_OK;


}

// *****************************************************
// Desc: ?????? ??? (Agent->Field)
// *****************************************************
inline HRESULT GLChar::MsgReqFriendFld ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_2_FRIEND_FLD *pNetMsg = (GLMSG::SNETPC_2_FRIEND_FLD *)nmg;
	GLMSG::SNETPC_2_FRIEND_FB MsgFB;

	//	Note : ?????? ???? ???? ???.
	SINVENITEM *pINVENITEM = m_cInventory.GetItem ( pNetMsg->wItemPosX, pNetMsg->wItemPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EM2FRIEND_FB_NO_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return S_FALSE;

	SITEM *pITEM_DATA = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( !pITEM_DATA )
	{
		MsgFB.emFB = EM2FRIEND_FB_NO_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	if ( pITEM_DATA->sBasicOp.emItemType!=ITEM_2FRIEND )
	{
		MsgFB.emFB = EM2FRIEND_FB_NO_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	//	????? ???? ????? ??? ???.
	if ( !IsValidBody() )
	{
		MsgFB.emFB = EM2FRIEND_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	??? ?????? ???.
	if ( m_sCONFTING.IsCONFRONTING() )
	{
		MsgFB.emFB = EM2FRIEND_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	??????? ???.
	if ( m_sTrade.Valid() )
	{
		MsgFB.emFB = EM2FRIEND_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	SMAPNODE *pMapNode = GLGaeaServer::GetInstance().FindMapNode ( pNetMsg->sFriendMapID );
	if ( !pMapNode )
	{
		MsgFB.emFB = EM2FRIEND_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	if ( pMapNode->bBattleZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	if ( pMapNode->bCDMZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( pMapNode->bPVPTyrannyZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( pMapNode->bPVPSchoolWarsZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( pMapNode->bPVPCaptureTheFlagZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*ufdev emperium 22-07-69*/
	if ( pMapNode->bPVPEmperiumZone )
	{
		MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	Note : ??? ?????? ???? ???? ???.
	const SLEVEL_REQUIRE* pLEVEL_REQUIRE = GLGaeaServer::GetInstance().GetLevelRequire(pNetMsg->sFriendMapID);
	if ( !pLEVEL_REQUIRE )
	{
		MsgFB.emFB = EM2FRIEND_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	/*dmk14 disable gm execption map requirements*/
	//if ( UserPrivilegeRank(m_dwUserLvl) < USER_GM3 )
	{
		if ( pLEVEL_REQUIRE->ISCOMPLETE(this)!=EMREQUIRE_COMPLETE )
		{
			MsgFB.emFB = EM2FRIEND_FB_MAP_CONDITION;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
			return FALSE;
		}
	}

	//	Note : pk ????? ?????? ??? ????? ??? ??? ????? ????? ?????.
	//
	DWORD dwPK_LEVEL = GET_PK_LEVEL();
	if ( dwPK_LEVEL != UINT_MAX && dwPK_LEVEL>GLCONST_CHAR::dwPK_RECALL_ENABLE_LEVEL )
	{
		MsgFB.emFB = EM2FRIEND_FB_PK_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return E_FAIL;
	}

	//	Note : ?????? ???.
	DoDrugInvenItem ( pNetMsg->wItemPosX, pNetMsg->wItemPosY, true );

	SNATIVEID sMAPID = pNetMsg->sFriendMapID;
	DWORD dwGATEID(UINT_MAX);
	D3DXVECTOR3 vPOS = pNetMsg->vFriendPos;

	// PET
	// ??????? Pet ????
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	Note : ??? ??? ?????? ???.
	if ( pMapNode->dwFieldSID!=GLGaeaServer::GetInstance().GetFieldSvrID() )
	{
		GLMSG::SNETPC_REQ_RECALL_AG NetMsgAg;
		NetMsgAg.sMAPID = sMAPID;
		NetMsgAg.dwGATEID = dwGATEID;
		NetMsgAg.vPOS = vPOS;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAg );
	}
	//	Note : ???? ??? ?????? ???.
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	NetMsgFB;
		SNATIVEID sCurMapID = m_sMapID;

		BOOL bOK = GLGaeaServer::GetInstance().RequestInvenRecallThisSvr ( this, sMAPID, dwGATEID, vPOS );
		if ( !bOK )
		{
			NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		// ?????? ??????? ????
		if ( sCurMapID != sMAPID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		DISABLESKEFF ( i );
			DISABLEALLLANDEFF();
		}

		ResetAction();

		//	Note : ?? ??? ?????? ???.
		//
		NetMsgFB.emFB = EMREQ_RECALL_FB_OK;
		NetMsgFB.sMAPID = sMAPID;
		NetMsgFB.vPOS = m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );
	}

	return S_OK;
}

inline HRESULT GLChar::MsgReqMove2CharFld ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_GM_MOVE2CHAR_FLD *pNetMsg = (GLMSG::SNETPC_GM_MOVE2CHAR_FLD *)nmg;
	GLMSG::SNETPC_GM_MOVE2CHAR_FB MsgFB;

	//	????? ???? ????? ??? ???.
	if ( !IsValidBody() )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	??? ?????? ???.
	if ( m_sCONFTING.IsCONFRONTING() )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	//	??????? ???.
	if ( m_sTrade.Valid() )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_MY_CONDITION;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	SMAPNODE *pMapNode = GLGaeaServer::GetInstance().FindMapNode ( pNetMsg->sToMapID );
	if ( !pMapNode )
	{
		MsgFB.emFB = EMGM_MOVE2CHAR_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return FALSE;
	}

	SNATIVEID sMAPID = pNetMsg->sToMapID;
	DWORD dwGATEID(UINT_MAX);
	D3DXVECTOR3 vPOS = pNetMsg->vToPos;

	// PET
	// ??????? Pet ????
	GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,false,true) );
	//GLGaeaServer::GetInstance().ReserveDropOutSummon ( SDROPOUTSUMMONINFO(m_dwSummonGUID,true) );
	GLGaeaServer::GetInstance().SetActiveVehicle( m_dwClientID, m_dwGaeaID, false );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().ReserveDropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	Note : ??? ??? ?????? ???.
	if ( pMapNode->dwFieldSID!=GLGaeaServer::GetInstance().GetFieldSvrID() )
	{
		GLMSG::SNETPC_REQ_RECALL_AG NetMsgAg;
		NetMsgAg.sMAPID = sMAPID;
		NetMsgAg.dwGATEID = dwGATEID;
		NetMsgAg.vPOS = vPOS;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAg );
	}
	//	Note : ???? ??? ?????? ???.
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	NetMsgFB;
		SNATIVEID sCurMapID = m_sMapID;

		BOOL bOK = GLGaeaServer::GetInstance().RequestInvenRecallThisSvr ( this, sMAPID, dwGATEID, vPOS );
		if ( !bOK )
		{
			NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		// ?????? ??????? ????
		if ( sCurMapID != sMAPID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		DISABLESKEFF ( i );
			DISABLEALLLANDEFF();
		}

		ResetAction();

		//	Note : ?? ??? ?????? ???.
		//
		NetMsgFB.emFB = EMREQ_RECALL_FB_OK;
		NetMsgFB.sMAPID = sMAPID;
		NetMsgFB.vPOS = m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );
	}

	return S_OK;
}

inline HRESULT GLChar::MsgReqLevelUp ( NET_MSG_GENERIC* nmg )
{
	if( GLGaeaServer::GetInstance().m_bEmptyMsg ) return S_OK;
	// The native automatic EXP path also reaches here, not only AI maintenance.
	const bool hunter=RanLife::HunterProgressionIdentity(IsRanLifePersistent(),GetRanLifeUserNum(),m_dwCharID);
	const bool pvpHunter=hunter && RanLife::IsConfiguredPvPGuildHunter(*this);
	if (hunter && !RanLife::HunterLevelUpAllowed(pvpHunter,m_wLevel)) return S_FALSE;
	if ( VALID_LEVELUP() )
	{

		//	????? ???.
		LEVLEUP ( !m_bVietnamLevelUp );

		/*dmk14 level date log*/
		CTime cTime = CTime::GetCurrentTime();
		CUpdateLevelUpTime *pDbAction = new CUpdateLevelUpTime(m_dwCharID, m_wLevel, cTime.GetTime() );
		GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDbMan ) pDbMan->AddJob ( pDbAction );
		///

	/* Log Max Level  in game*/


		DWORD dwMaxLevel = 0;

		if ( m_CHARINDEX == GLCI_EXTREME_M || m_CHARINDEX == GLCI_EXTREME_W )
					dwMaxLevel = GLCONST_CHAR::wMAX_EXTREME_LEVEL;
			else		dwMaxLevel = GLCONST_CHAR::wMAX_LEVEL;
		if ( m_wLevel >= dwMaxLevel )
		{
            AuditEvent("\xE0\xC5\xE0\xC7\xC5\xB6\xD6\xA7\xA2\xD5\xB4\xCA\xD9\xA7\xCA\xD8\xB4","level:%u cap:%u class:%u school:%u",m_wLevel,dwMaxLevel,(unsigned)m_emClass,m_wSchool);
			CDebugSet::ToFileWithTime( "LevelMax.txt", "UserId:[%d] Name:[%s] Class:[%s] School:[%s]"
			, m_dwCharID
			, m_szName 
			, COMMENT::CHARCLASS[CharClassToIndex(m_emClass)].c_str()
			, GLCONST_CHAR::strSCHOOLNAME[m_wSchool].c_str());
			CString strTEXT;
			strTEXT.Format( "#INTEXT:CHAR_MAX_LEVEL_ANNOUNCE#%s\t%s\t%s"
			, m_szName
			, COMMENT::CHARCLASS[CharClassToIndex(m_emClass)].c_str()
			, GLCONST_CHAR::strSCHOOLNAME[m_wSchool].c_str());

			GLMSG::SNET_SERVER_GENERALCHAT NetMsgMaxLvl;
			NetMsgMaxLvl.SETTEXT ( strTEXT.GetString() );
			NetMsgMaxLvl.iColor = 9; // GREEN_WOW
			NetMsgMaxLvl.bNotify = true;
			if (!pvpHunter) m_pGLGaeaServer->SENDTOAGENT(&NetMsgMaxLvl);
		}

		//	Note : ?????? ???? ????? ??? ????.
		//
		QuestStartFromGetLEVEL ( m_wLevel );

		//	Note : ????? ???? ???? ???? ????.
		//
		DoQuestLevel ();

		/*activity system, Juver, 2017/10/30 */
		DoActivityLevel();

		//	[??????]
		GLMSG::SNETPC_REQ_LEVELUP_FB NetMsg;
		NetMsg.wLevel		 = m_wLevel;
		NetMsg.wStatsPoint	 = m_wStatsPoint;
		NetMsg.dwSkillPoint  = m_dwSkillPoint;
		NetMsg.bInitNowLevel = !m_bVietnamLevelUp;
		NetMsg.sMapID		 = m_sMapID;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

		//	[??????]
		GLMSG::SNETPC_REQ_LEVELUP_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;
		SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBrd) );
	
		//	[???,?????] hp ??? ???.
		MsgSendUpdateState();


		//	Note : ?????? ??? ???.(???? 20????)
		if( m_wLevel > 20 )
		{
			GLITEMLMT::GetInstance().ReqAction( m_dwCharID,				//	?????.
												EMLOGACT_LEV_UP,		//	????.
												ID_CHAR, 0,				//	????.
												m_sExperience.lnNow,	//	exp
												0,						//	bright
												0,						//	life
												0 );					//	money
		}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
		if( m_bTracingUser )
		{
			NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
			TracingMsg.nUserNum  = GetUserID();
			StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

			CString strTemp;
			strTemp.Format( "LevelUp!!, [%s][%s], Level[%d]", m_szUID, m_szName, m_wLevel );

			StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
		}
#endif

		//** Add EventTime

		SEventState sEventState = GLGaeaServer::GetInstance().m_sEventState;
		if( sEventState.bEventStart )
		{
			if( m_bEventApply == TRUE )
			{
				if( sEventState.MinEventLevel > GETLEVEL() || sEventState.MaxEventLevel < GETLEVEL() )
				{
					m_bEventApply = FALSE;
				}
			}else{
				if( sEventState.MinEventLevel <= GETLEVEL() && sEventState.MaxEventLevel >= GETLEVEL() )
				{
					CTime	  crtTime     = CTime::GetCurrentTime();
					m_sEventTime.loginTime = crtTime.GetTime();

					GLMSG::SNET_GM_LIMIT_EVENT_RESTART NetMsg;
					NetMsg.restartTime = crtTime.GetTime();
					GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg);
					m_bEventApply = TRUE;
				}
			}
		}

		if( m_bVietnamLevelUp )
		{
			if ( m_sExperience.ISOVER() )
			{
				//	Note : ???? ????. ( ???? ????? ???. )
				//
				GLMSG::SNETPC_REQ_LEVELUP NetMsg;
				MsgReqLevelUp ( (NET_MSG_GENERIC*) &NetMsg );

				m_lnLastSendExp = m_sExperience.lnNow;
			}
		}

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 GlobalRanking

		if ( m_CHARINDEX == GLCI_BRAWLER_M || m_CHARINDEX == GLCI_BRAWLER_W ) 
		{
			STOP_RANK_KILL_BR sPKWIN;
			sPKWIN.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKWIN.szChaName, CHAR_SZNAME, m_szName);
			sPKWIN.wChaLevel	= m_wLevel;
			sPKWIN.nChaClass	= (int)m_emClass;
			sPKWIN.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKWIN.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKWIN.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKWIN.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKWIN.dwChaPKWin	= m_dwPKScore;
			sPKWIN.dwChaPKLoss	= m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateBr(sPKWIN, TRUE);
		}

		if ( m_CHARINDEX == GLCI_SWORDSMAN_M || m_CHARINDEX == GLCI_SWORDSMAN_W ) 
		{
			STOP_RANK_KILL_SW sPKWIN;
			sPKWIN.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKWIN.szChaName, CHAR_SZNAME, m_szName);
			sPKWIN.wChaLevel	= m_wLevel;
			sPKWIN.nChaClass	= (int)m_emClass;
			sPKWIN.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKWIN.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKWIN.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKWIN.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKWIN.dwChaPKWin	= m_dwPKScore;
			sPKWIN.dwChaPKLoss	= m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateSw(sPKWIN, TRUE);
		}

		if ( m_CHARINDEX == GLCI_ARCHER_M || m_CHARINDEX == GLCI_ARCHER_W ) 
		{
			STOP_RANK_KILL_AR sPKWIN;
			sPKWIN.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKWIN.szChaName, CHAR_SZNAME, m_szName);
			sPKWIN.wChaLevel	= m_wLevel;
			sPKWIN.nChaClass	= (int)m_emClass;
			sPKWIN.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKWIN.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKWIN.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKWIN.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKWIN.dwChaPKWin	= m_dwPKScore;
			sPKWIN.dwChaPKLoss	= m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateAr(sPKWIN, TRUE);
		}

		if ( m_CHARINDEX == GLCI_SHAMAN_M || m_CHARINDEX == GLCI_SHAMAN_W ) 
		{
			STOP_RANK_KILL_SH sPKWIN;
			sPKWIN.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKWIN.szChaName, CHAR_SZNAME, m_szName);
			sPKWIN.wChaLevel	= m_wLevel;
			sPKWIN.nChaClass	= (int)m_emClass;
			sPKWIN.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKWIN.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKWIN.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKWIN.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKWIN.dwChaPKWin	= m_dwPKScore;
			sPKWIN.dwChaPKLoss	= m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateSh(sPKWIN, TRUE);
		}

		if ( m_CHARINDEX == GLCI_EXTREME_M || m_CHARINDEX == GLCI_EXTREME_W ) 
		{
			STOP_RANK_KILL_EX sPKWIN;
			sPKWIN.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKWIN.szChaName, CHAR_SZNAME, m_szName);
			sPKWIN.wChaLevel	= m_wLevel;
			sPKWIN.nChaClass	= (int)m_emClass;
			sPKWIN.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKWIN.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKWIN.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKWIN.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKWIN.dwChaPKWin	= m_dwPKScore;
			sPKWIN.dwChaPKLoss	= m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateEx(sPKWIN, TRUE);
		}

		if ( m_CHARINDEX == GLCI_GUNNER_M || m_CHARINDEX == GLCI_GUNNER_W ) 
		{
			STOP_RANK_KILL_SC sPKWIN;
			sPKWIN.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKWIN.szChaName, CHAR_SZNAME, m_szName);
			sPKWIN.wChaLevel	= m_wLevel;
			sPKWIN.nChaClass	= (int)m_emClass;
			sPKWIN.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKWIN.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKWIN.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKWIN.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKWIN.dwChaPKWin	= m_dwPKScore;
			sPKWIN.dwChaPKLoss	= m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateSc(sPKWIN, TRUE);
		}

		if ( m_CHARINDEX == GLCI_ASSASSIN_M || m_CHARINDEX == GLCI_ASSASSIN_W ) 
		{
			STOP_RANK_KILL_AS sPKWIN;
			sPKWIN.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKWIN.szChaName, CHAR_SZNAME, m_szName);
			sPKWIN.wChaLevel	= m_wLevel;
			sPKWIN.nChaClass	= (int)m_emClass;
			sPKWIN.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKWIN.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKWIN.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKWIN.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKWIN.dwChaPKWin	= m_dwPKScore;
			sPKWIN.dwChaPKLoss	= m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateAs(sPKWIN, TRUE);
		}

		/*if ( m_CHARINDEX == GLCI_BRAWLER_M || m_CHARINDEX == GLCI_BRAWLER_W )
		{
			STOP_RANK_KILL_BR sPKLOSS;
			sPKLOSS.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
			sPKLOSS.wChaLevel	= m_wLevel;
			sPKLOSS.nChaClass	= (int)m_emClass;
			sPKLOSS.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKLOSS.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKLOSS.dwChaPKLoss = m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateBr(sPKLOSS, FALSE);
		}

		if ( m_CHARINDEX == GLCI_SWORDSMAN_M || m_CHARINDEX == GLCI_SWORDSMAN_W )
		{
			STOP_RANK_KILL_SW sPKLOSS;
			sPKLOSS.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
			sPKLOSS.wChaLevel	= m_wLevel;
			sPKLOSS.nChaClass	= (int)m_emClass;
			sPKLOSS.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKLOSS.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKLOSS.dwChaPKLoss = m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateSw(sPKLOSS, FALSE);
		}

		if ( m_CHARINDEX == GLCI_ARCHER_M || m_CHARINDEX == GLCI_ARCHER_W )
		{
			STOP_RANK_KILL_AR sPKLOSS;
			sPKLOSS.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
			sPKLOSS.wChaLevel	= m_wLevel;
			sPKLOSS.nChaClass	= (int)m_emClass;
			sPKLOSS.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKLOSS.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKLOSS.dwChaPKLoss = m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateAr(sPKLOSS, FALSE);
		}

		if ( m_CHARINDEX == GLCI_SHAMAN_M || m_CHARINDEX == GLCI_SHAMAN_W )
		{
			STOP_RANK_KILL_SH sPKLOSS;
			sPKLOSS.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
			sPKLOSS.wChaLevel	= m_wLevel;
			sPKLOSS.nChaClass	= (int)m_emClass;
			sPKLOSS.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKLOSS.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKLOSS.dwChaPKLoss = m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateSh(sPKLOSS, FALSE);
		}

		if ( m_CHARINDEX == GLCI_EXTREME_M || m_CHARINDEX == GLCI_EXTREME_W )
		{
			STOP_RANK_KILL_EX sPKLOSS;
			sPKLOSS.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
			sPKLOSS.wChaLevel	= m_wLevel;
			sPKLOSS.nChaClass	= (int)m_emClass;
			sPKLOSS.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKLOSS.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKLOSS.dwChaPKLoss = m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateEx(sPKLOSS, FALSE);
		}

		if ( m_CHARINDEX == GLCI_GUNNER_M || m_CHARINDEX == GLCI_GUNNER_W )
		{
			STOP_RANK_KILL_SC sPKLOSS;
			sPKLOSS.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
			sPKLOSS.wChaLevel	= m_wLevel;
			sPKLOSS.nChaClass	= (int)m_emClass;
			sPKLOSS.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKLOSS.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKLOSS.dwChaPKLoss = m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateSc(sPKLOSS, FALSE);
		}

		if ( m_CHARINDEX == GLCI_ASSASSIN_M || m_CHARINDEX == GLCI_ASSASSIN_W)
		{
			STOP_RANK_KILL_AS sPKLOSS;
			sPKLOSS.dwChaNum	= m_dwCharID;
			StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
			sPKLOSS.wChaLevel	= m_wLevel;
			sPKLOSS.nChaClass	= (int)m_emClass;
			sPKLOSS.wChaSchool	= m_wSchool;
			{
				BOOL bGuild = m_dwGuild ? TRUE : FALSE;
				if (bGuild)
				{
					sPKLOSS.wGuNum		= (WORD)m_dwGuild;
					GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
					GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
					if (pCLUB)
					{
						sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
						StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
					}
				}
			}
			sPKLOSS.dwChaPKLoss = m_dwPKDeath;
			GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdateAs(sPKLOSS, FALSE);
		}*/

		/* old 
		STOP_RANK_KILL sPKLOSS;
		sPKLOSS.dwChaNum	= m_dwCharID;
		StringCchCopy(sPKLOSS.szChaName, CHAR_SZNAME, m_szName);
		sPKLOSS.wChaLevel	= m_wLevel;
		sPKLOSS.nChaClass	= (int)m_emClass;
		sPKLOSS.wChaSchool	= m_wSchool;
		{
			BOOL bGuild = m_dwGuild ? TRUE : FALSE;
			if (bGuild)
			{
				sPKLOSS.wGuNum		= (WORD)m_dwGuild;
				GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
				GLCLUB* pCLUB		= cClubMan.GetClub(m_dwGuild);
				if (pCLUB)
				{
					sPKLOSS.wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
					StringCchCopy(sPKLOSS.szGuName, CHAR_SZNAME, pCLUB->m_szName);
				}
			}
		}
		sPKLOSS.dwChaPKWin	= m_dwPKScore;
		sPKLOSS.dwChaPKLoss	= m_dwPKDeath;
		GLGaeaServer::GetInstance().ReqGlobalRankingKillUpdate(sPKLOSS, FALSE);
		*/
		/////////////////////////////////////////////////////////////////////////////

		
	}else{
		if( m_CHARINDEX == GLCI_EXTREME_M || m_CHARINDEX == GLCI_EXTREME_W )
		{
			if ( m_wLevel > GLCONST_CHAR::wMAX_EXTREME_LEVEL )
			{
				HACKINGLOG_WRITE( "Level up Failed!!, Account[%s], ID[%s], Level %d, NowExp %d, MaxExp %d", 
					m_szUID, m_szName, m_wLevel, m_sExperience.lnNow, m_sExperience.lnMax );	

				m_sExperience.lnMax = GLOGICEX::GLNEEDEXP2(GLCONST_CHAR::wMAX_EXTREME_LEVEL);
			}
		}else{
			if ( m_wLevel > GLCONST_CHAR::wMAX_LEVEL )	
			{
				HACKINGLOG_WRITE( "Level up Failed!!, Account[%s], ID[%s], Level %d, NowExp %d, MaxExp %d", 
					m_szUID, m_szName, m_wLevel, m_sExperience.lnNow, m_sExperience.lnMax );

				m_sExperience.lnMax = GLOGICEX::GLNEEDEXP(GLCONST_CHAR::wMAX_LEVEL);
			}
		}
		return E_FAIL;
	}

	m_bVietnamLevelUp = FALSE;

	return S_OK;
}

inline HRESULT GLChar::MsgReqStatsUp ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STATSUP *pNetMsg = (GLMSG::SNETPC_REQ_STATSUP *) nmg;
	if ( m_wStatsPoint == 0 )	return S_FALSE;
	if ( pNetMsg->sStats.GetTotal() >  m_wStatsPoint )	return S_FALSE;

	//	?????? STATE?? ???????.
	STATSUP(pNetMsg->sStats);

	//	??? ??? ????.
	GLMSG::SNETPC_REQ_STATSUP_FB NetMsg;
	NetMsg.sStats = pNetMsg->sStats;
	NetMsg.wStatsPoint = m_wStatsPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	[???,?????] hp ??? ???.
	MsgSendUpdateState();

	return S_OK;
}


inline HRESULT GLChar::MsgReqStatsUpOld ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STATSUP_OLD *pNetMsg = (GLMSG::SNETPC_REQ_STATSUP_OLD *) nmg;
	if ( m_wStatsPoint == 0 )	return S_FALSE;

	//	?????? STATE?? ???????.
	STATSUP(pNetMsg->emStats);

	//	??? ??? ????.
	GLMSG::SNETPC_REQ_STATSUP_OLD_FB NetMsg;
	NetMsg.emStats = pNetMsg->emStats;
	NetMsg.wStatsPoint = m_wStatsPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	[???,?????] hp ??? ???.
	MsgSendUpdateState();

	return S_OK;
}

/*dmk14 remove active buff selection*/
inline HRESULT GLChar::MsgReqDisableSkillEff ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_DISABLESKILLEFF *pNetMsg = (GLMSG::SNETPC_REQ_DISABLESKILLEFF *) nmg;
	if ( pNetMsg->dwSKILL >= SKILLFACT_SIZE ) return S_FALSE;

	DISABLESKEFF(pNetMsg->dwSKILL);

	GLMSG::SNETPC_REQ_DISABLESKILLEFF_FB NetMsg;
	NetMsg.dwSKILL = pNetMsg->dwSKILL;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	GLMSG::SNETPC_REQ_DISABLESKILLEFF_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwSKILL = pNetMsg->dwSKILL;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	MsgSendUpdateState();

	return S_OK;
}

inline HRESULT GLChar::MsgReqDisableItemFact ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_DISABLEITEMFACT *pNetMsg = (GLMSG::SNETPC_REQ_DISABLEITEMFACT *) nmg;
	if ( pNetMsg->dwSKILL > FITEMFACT_SIZE ) return S_FALSE;


	m_sFITEMFACT[pNetMsg->dwSKILL].RESET();

	GLMSG::SNETPC_REQ_DISABLEITEMFACT_FB NetMsg;
	NetMsg.dwSKILL = pNetMsg->dwSKILL;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	GLMSG::SNETPC_REQ_DISABLEITEMFACT_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwSKILL = pNetMsg->dwSKILL;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	MsgSendUpdateState();

	return S_OK;
}

inline HRESULT GLChar::MsgReqActionQSet ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_ACTIONQUICK_SET *pNetMsg = (GLMSG::SNETPC_REQ_ACTIONQUICK_SET *) nmg;

	WORD wSLOT = pNetMsg->wSLOT;
	if ( EMACTIONQUICK_SIZE <= wSLOT )		return E_FAIL;
	if ( !VALID_HOLD_ITEM() )				return S_FALSE;

	const SITEMCUSTOM& sITEM = GET_HOLD_ITEM ();

#if defined(VN_PARAM) //vietnamtest%%%
	if ( sITEM.bVietnamGainItem ) return E_FAIL;
#endif

	SITEM* pITEM = GLItemMan::GetInstance().GetItem ( sITEM.sNativeID );
	if ( !pITEM )							return S_FALSE;

	if (wSLOT > 5)
	{
		if ( wSLOT >= 6 && wSLOT <= 8 )
		{
			if ( pITEM->sBasicOp.emItemType != ITEM_CURE ) return S_FALSE;
			const EMITEM_DRUG emDrug = pITEM->sDrugOp.emDrug;
			if ( wSLOT == 6 && emDrug != ITEM_DRUG_HP && emDrug != ITEM_DRUG_HP_MP && emDrug != ITEM_DRUG_HP_MP_SP ) return S_FALSE;
			if ( wSLOT == 7 && emDrug != ITEM_DRUG_MP && emDrug != ITEM_DRUG_HP_MP && emDrug != ITEM_DRUG_MP_SP && emDrug != ITEM_DRUG_HP_MP_SP ) return S_FALSE;
			if ( wSLOT == 8 && emDrug != ITEM_DRUG_SP && emDrug != ITEM_DRUG_MP_SP && emDrug != ITEM_DRUG_HP_MP_SP ) return S_FALSE;
		}
		else if ( wSLOT == 9 || wSLOT == 10 )
		{
			if ( pITEM->sBasicOp.emItemType != ITEM_EMOJI ) return S_FALSE;
		}
	}
	else
	{
		if ( pITEM->sBasicOp.emItemType != ITEM_CURE &&
			pITEM->sBasicOp.emItemType != ITEM_RECALL &&
			pITEM->sBasicOp.emItemType != ITEM_TELEPORT_CARD &&
			pITEM->sBasicOp.emItemType != ITEM_PET_CARD &&
	    	 pITEM->sBasicOp.emItemType != ITEM_QITEM&&
			 pITEM->sBasicOp.emItemType != ITEM_BUFFCARD_FULL&&
		 	pITEM->sBasicOp.emItemType != ITEM_BUFFCARD_BA&&
		 	pITEM->sBasicOp.emItemType != ITEM_BUFFCARD_NO_BA)
			return S_FALSE;
	}

	//	Note : ???? ?? ???? ????.
	//
	m_sACTIONQUICK[wSLOT].wACT = pNetMsg->wACT;
	m_sACTIONQUICK[wSLOT].sNID = sITEM.sNativeID;

	//	Note : ????????? ????.
	//
	GLMSG::SNETPC_REQ_ACTIONQUICK_FB NetMsgFB;
	NetMsgFB.wSLOT = wSLOT;
	NetMsgFB.sACT = m_sACTIONQUICK[wSLOT];
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	//	Note : hold ?????? ????? ?????.
	WORD wPosX, wPosY;
	BOOL bOk = m_cInventory.FindInsrtable ( pITEM->sBasicOp.wInvenSizeX, pITEM->sBasicOp.wInvenSizeY, wPosX, wPosY );
	if ( !bOk )		return S_OK;	//	??? ???? ???????? ????? ????.

	//	?????? ?????? ??? ????.
	m_cInventory.InsertItem ( GET_HOLD_ITEM(), wPosX, wPosY );

	//	????? ?????? ????.
	RELEASE_HOLD_ITEM ();

	SINVENITEM *pInvenItem = m_cInventory.GetItem ( wPosX, wPosY );
	if ( !pInvenItem ) return E_FAIL;
	
	//	[??????] ????? ???.
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
	NetMsg_Inven.Data = *pInvenItem;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

	//	[??????] ?? ????? ?????? ????.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);

	return S_OK;
}

inline HRESULT GLChar::MsgReqActionQReSet ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_ACTIONQUICK_RESET *pNetMsg = (GLMSG::SNETPC_REQ_ACTIONQUICK_RESET *) nmg;

	WORD wSLOT = pNetMsg->wSLOT;
	if ( EMACTIONQUICK_SIZE <= wSLOT )		return E_FAIL;

	m_sACTIONQUICK[wSLOT].RESET ();

	//	Note : ????????? ????.
	//
	GLMSG::SNETPC_REQ_ACTIONQUICK_FB NetMsgFB;
	NetMsgFB.wSLOT = wSLOT;
	NetMsgFB.sACT = m_sACTIONQUICK[wSLOT];
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;
}

// *****************************************************
// Desc: ????????? ???
// *****************************************************
HRESULT GLChar::MsgReqReGenGate ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_REGEN_GATE *pNetMsg = (GLMSG::SNETPC_REQ_REGEN_GATE *)nmg;

	GLMSG::SNETPC_REQ_REGEN_GATE_FB	MsgFB;
	MsgFB.emFB = EMREGEN_GATE_FAIL;

	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );
	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	GLMobSchedule* pMOBSCH = pCrow->GetMobSchedule();
	if ( !pMOBSCH )										goto _REQ_FAIL;

	if ( pMOBSCH->m_dwPC_REGEN_GATEID == UINT_MAX )		goto _REQ_FAIL;

	DxLandGateMan* pLandGateMan = &m_pLandMan->GetLandGateMan();
	PDXLANDGATE pLandGate = pLandGateMan->FindLandGate ( pMOBSCH->m_dwPC_REGEN_GATEID );
	if ( !pLandGate )									goto _REQ_FAIL;

	if ( !(pLandGate->GetFlags()&DxLandGate::GATE_IN) )	goto _REQ_FAIL;

	//	Note : ??? ??? ????.
	//
	m_sStartMapID = m_pLandMan->GetMapID();
	m_dwStartGate = pLandGate->GetGateID();

	//	Note : ??? ??? ?????? ??????????? ???.
	//
	MsgFB.emFB = EMREGEN_GATE_SUCCEED;
	MsgFB.sMapID = m_sStartMapID;
	MsgFB.dwGateID = m_dwStartGate;
	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:
	//	Note : ??? ??? ?????? ??????????? ???.
	//
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
	return E_FAIL;
}

HRESULT GLChar::MsgReqCure ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_CURE *pNetMsg = (GLMSG::SNETPC_REQ_CURE *)nmg;

	GLMSG::SNETPC_REQ_CURE_FB	MsgFB;
	MsgFB.emFB = EMREGEN_CURE_FAIL;

	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );
	
	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	//	Note : ??????? NPC???? ??? ???.
	//

	bool bCURE = pCrow->m_pCrowData->m_sNpcTalkDlg.IsCURE();
	if ( !bCURE )										goto _REQ_FAIL;

	// ??????? ???????? ??
	SNpcTalk* pTalk = pCrow->m_pCrowData->m_sNpcTalkDlg.GetTalk( pNetMsg->dwGlobalID );
	if ( !pTalk )										goto _REQ_FAIL;

    GLCHARLOGIC* pCharLogic = dynamic_cast<GLCHARLOGIC*>(this);
	if ( pCharLogic )
	{
		if ( !(pTalk->DoTEST ( pCharLogic )) )
		{
			goto _REQ_FAIL;
		}
	}

	// ??? ???? ????
	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )							goto _REQ_FAIL;

	//	Note : ?????.
	//
	m_sHP.TO_FULL();
	CURE_STATEBLOW ( DIS_ALL );

	//	Note : ??? ????.
	//
	MsgFB.emFB = EMREGEN_CURE_SUCCEED;
	MsgFB.sHP = m_sHP;
	MsgFB.dwCUREFLAG = DIS_ALL;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqCharReset ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_CHARRESET *pNetMsg = (GLMSG::SNETPC_REQ_CHARRESET *)nmg;

	GLMSG::SNETPC_REQ_CHARRESET_FB	MsgFB;
	MsgFB.emFB = EMREGEN_CHARRESET_FAIL;

	GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;


	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );

	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	//	Note : ??????? NPC???? ??? ???.
	//
	bool bRESET = pCrow->m_pCrowData->m_sNpcTalkDlg.IsCHARRESET();
	if ( !bRESET )										goto _REQ_FAIL;

	//	Note : char reset ?????? ??.
	//
	WORD wPosX(0), wPosY(0);
	bool bITEM = m_cInventory.GetCharResetItem ( wPosX, wPosY );
	if ( !bITEM )
	{
		MsgFB.emFB = EMREGEN_CHARRESET_ITEM_FAIL;
		goto _REQ_FAIL;
	}

	m_cInventory.DeleteItem ( wPosX, wPosY );

	//	[??????] ??? ?????? ????.
	NetMsg_Inven_Delete.wPosX = wPosX;
	NetMsg_Inven_Delete.wPosY = wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);


	//	Note : ???? ????. ( stats, skill )
	//
	RESET_STATS_SKILL();

	//	Note : ???? SKILL ????????? ??? ????.
	//
	if ( IsACTION(GLAT_SKILL) )
	{
		GLMSG::SNETPC_SKILL_CANCEL_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;

		SendMsgViewAround ( (NET_MSG_GENERIC *)&NetMsgBrd );

		TurnAction(GLAT_IDLE);
	}

	//	Note : ??? ????.
	//
	MsgFB.emFB = EMREGEN_CHARRESET_SUCCEED;
	MsgFB.dwSKILL_P = m_dwSkillPoint;
	MsgFB.dwSTATS_P = m_wStatsPoint;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:

	//	Note : ???? ???? ??????????? ???.
	//
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

void GLChar::DoConftStateBackup ()
{
	//	Note : ??? ?????? ???.
	//
	m_sCONFTING.sBACKUP_HP = m_sHP;
	m_sCONFTING.sBACKUP_MP = m_sMP;
	m_sCONFTING.sBACKUP_SP = m_sSP;

	if ( !m_mapPlayHostile.empty() )
	{
		m_sCONFTING.sOption.fHP_RATE = 1.0f;
	}

	//	Note : ????? ??? ??? ???.
	UPDATE_MAX_POINT ( m_sCONFTING.sOption.fHP_RATE );

	//	Note : ???? ???? ???? ????.
	m_sHP.TO_FULL();
	m_sMP.TO_FULL();
	m_sSP.TO_FULL();

	//	Note : ??? ????? ???. [???,???,?????]
	//
	MsgSendUpdateState();
}

void GLChar::DoConftStateRestore ()
{
	if ( !m_sCONFTING.IsCONFRONTING() )		return;

	//	Note : ??? ???.
	//
	m_sHP = m_sCONFTING.sBACKUP_HP;
	m_sMP = m_sCONFTING.sBACKUP_MP;
	m_sSP = m_sCONFTING.sBACKUP_SP;

	//	Note : ????? ??? ??? ???.
	UPDATE_MAX_POINT ( 1.0f );

	m_sHP.LIMIT();
	m_sMP.LIMIT();
	m_sSP.LIMIT();

	//	Note : ??? ????? ???. [???,???,?????]
	//
	MsgSendUpdateState();

	//	Note : ???? ??????.
	//
	TurnAction(GLAT_IDLE);
}

HRESULT GLChar::MsgReqConFrontStart ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CONFRONT_START2_FLD *pNetMsg = (GLMSG::SNETPC_CONFRONT_START2_FLD *)nmg;
	
	m_sCONFTING.RESET();

	m_cDamageLog.clear ();

	PGLCHAR pTAR = GLGaeaServer::GetInstance().GetChar(pNetMsg->dwTARID);
	if ( !pTAR )
	{
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emTYPE = EMCONFT_ONE;
		NetMsgFB.dwID = m_dwGaeaID;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	// ?????? ???? ????
	if( pTAR->IsDie() )
	{
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emTYPE = EMCONFT_ONE;
		NetMsgFB.dwID = m_dwGaeaID;
		NetMsgFB.emFB = EMCONFRONT_DIE_YOU;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	// ???? ???? ????
	if( IsDie() )
	{
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emTYPE = EMCONFT_ONE;
		NetMsgFB.dwID = m_dwGaeaID;
		NetMsgFB.emFB = EMCONFRONT_DIE_ME;
		GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	D3DXVECTOR3 vPosition = ( m_vPos + pTAR->m_vPos ) / 2.0f;

	//	Note : ?????????? ????.
	//
	DelPlayHostile();

	//	Note : ??? ???? ????.
	//
	m_sCONFTING.emTYPE = pNetMsg->emTYPE;
	m_sCONFTING.dwTAR_ID = pNetMsg->dwTARID;
	m_sCONFTING.vPosition = vPosition;
	m_sCONFTING.sOption = pNetMsg->sOption;

	//	Note : ??? ???? ????????? ???.
	GLMSG::SNETPC_CONFRONT_START2_CLT NetMsgClt;
	NetMsgClt.emTYPE = pNetMsg->emTYPE;
	NetMsgClt.dwTARID = pNetMsg->dwTARID;
	NetMsgClt.vPosition = vPosition;
	NetMsgClt.sOption = pNetMsg->sOption;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgClt);

	// ??? ????? ????? ????
	//GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID,true );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID_FLD[i] );

	//	Note : ??? ???.
	//
	DoConftStateBackup();

	return S_OK;
}

HRESULT GLChar::MsgReqConFrontEnd ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CONFRONT_END2_FLD *pNetMsg = (GLMSG::SNETPC_CONFRONT_END2_FLD *)nmg;

	EMCONFRONT_END emEND = pNetMsg->emEND;

	//	Note : ??? ???.
	//
	DoConftStateRestore();

	//	Note : ????????? ??? ???? ??.
	GLMSG::SNETPC_CONFRONT_END2_CLT NetMsgClt;
	NetMsgClt.emEND = emEND;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgClt);

	//	Note : ??? ???? ?????.
	GLMSG::SNETPC_CONFRONT_END2_CLT_BRD NetMsgTarBrd;
	NetMsgTarBrd.dwGaeaID = m_dwGaeaID;
	NetMsgTarBrd.emEND = emEND;

	switch ( m_sCONFTING.emTYPE )
	{
	case EMCONFT_PARTY:
		{
			//	????? ??? '???' ?????????? ????.
			GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty(m_dwPartyID);
			if ( pParty )
			{
				//	??? ????????? ????.
				pParty->MBR_CONFRONT_LEAVE(m_dwGaeaID);

				//	????????? ?????? ???? ?????? ???.
				GLGaeaServer::GetInstance().SENDTOPARTYCLIENT ( m_dwPartyID, &NetMsgTarBrd );
			}
		}
		break;

	case EMCONFT_GUILD:
		{
			GLClubMan &cClubMan = GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB *pCLUB = cClubMan.GetClub(m_dwGuild);
			if ( pCLUB )
			{
				pCLUB->DELCONFT_MEMBER ( m_dwCharID );

				//	????????? ?????? ?????????? ???.
				GLGaeaServer::GetInstance().SENDTOCLUBCLIENT ( m_dwGuild, &NetMsgTarBrd );
			}
		}
		break;
	};

	//	Note : ??? ????? ??????? ??.
	if ( emEND==EMCONFRONT_END_WIN || emEND==EMCONFRONT_END_LOSS )
	{
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgTarBrd );
	}


	// ??????? ????

	m_sCONFTING.RESET();

	//	Note : ??? ????, ???? ??? ???? (??? & ??)
	m_sCONFTING.SETPOWERFULTIME ( 10.0f );

	//	Note : ???? ??????.
	TurnAction ( GLAT_IDLE );

	return S_OK;
}

HRESULT GLChar::MsgActState ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_ACTSTATE *pNetMsg = (GLMSG::SNETPC_ACTSTATE *)nmg;

	const DWORD dwOldActState = m_dwActState;

	// ?????? ???????? ?????????? Visible ??? ????????????? ????? ???.

	if ( UserPrivilegeRank(m_dwUserLvl) >= USER_GM3 || GLCONST_CHAR::bBATTLEROYAL )
	{
		if ( pNetMsg->dwActState & EM_REQ_VISIBLENONE )	SetSTATE ( EM_REQ_VISIBLENONE );
		else											ReSetSTATE ( EM_REQ_VISIBLENONE );
		
		if ( pNetMsg->dwActState & EM_REQ_VISIBLEOFF )	SetSTATE ( EM_REQ_VISIBLEOFF );
		else											ReSetSTATE ( EM_REQ_VISIBLEOFF );
	}

	if ( pNetMsg->dwActState & EM_ACT_PEACEMODE )	SetSTATE ( EM_ACT_PEACEMODE );
	else											ReSetSTATE ( EM_ACT_PEACEMODE );

	/*vehicle booster system, Juver, 2017/08/12 */
	if ( pNetMsg->dwActState & EM_ACT_VEHICLE_BOOSTER )	
		SetSTATE ( EM_ACT_VEHICLE_BOOSTER );
	else										
		ReSetSTATE ( EM_ACT_VEHICLE_BOOSTER );

	if ( m_bPassenger ) SetSTATE ( EM_ACT_PEACEMODE );

	if ( dwOldActState != m_dwActState || GLCONST_CHAR::bBATTLEROYAL )
	{
		GLMSG::SNETPC_MOVESTATE_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;
		NetMsgBrd.dwActState = m_dwActState;
		
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqGesture ( NET_MSG_GENERIC* nmg )
{

	if ( m_bPassenger )  return S_OK;
	GLMSG::SNETPC_REQ_GESTURE *pNetMsg = (GLMSG::SNETPC_REQ_GESTURE *)nmg;

	// ?????? ???
	TurnAction ( GLAT_TALK );
	m_dwANISUBSELECT = pNetMsg->dwID;

	//	Note : ?????? ?????? ??? ??? ??????? ????.
	GLMSG::SNETPC_REQ_GESTURE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwID = pNetMsg->dwID;

	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	return S_OK;
}

///////////////////////////////////////////////////////////////////////////
// ????????
// 2005-12-27 Jgkim
// ???, ????????????? NpcTalk ?????? ??????? ????????????? ???????	
//
// pNetMsg->dwA_NID; // A:npc???? ?? ??????
// pNetMsg->dwB_NID; // b:npc???? ???? ??????
// pNetMsg->dwNpcID; // ????? ??? NPC ID
//
// 1. ????? NPC ?? ????? ???
// 2. A ???????? ?????? ?????? ????? ???
// 3. NPC ?? B ???????? ?? ?? ????? ???
// 4. NPC ?? B ???????? ?? ?? ????, ??????? A ???????? ????? B ???????? ????
///////////////////////////////////////////////////////////////////////////
// PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData(pNetMsg->dwNpcID);
// pCrowData->m_sNpcTalkDlg
///////////////////////////////////////////////////////////////////////////
HRESULT GLChar::MsgReqNpcItemTrade ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_NPC_ITEM_TRADE *pNetMsg = (GLMSG::SNETPC_REQ_NPC_ITEM_TRADE *) nmg;

	GLMSG::SNETPC_INVEN_DELETE NetMsgDelete;
	GLMSG::SNETPC_INVEN_INSERT NetMsgInsert;

	GLMSG::SNETPC_REQ_NPC_ITEM_TRADE_FB	MsgFB;
	MsgFB.emFB = EMNPC_ITEM_TRADE_FAIL;


	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );

	WORD wPosX[] = { 0, 0, 0, 0, 0 };
	WORD wPosY[] = { 0, 0, 0, 0, 0 };
	WORD wInsertX(0), wInsertY(0);

	BOOL bITEM[] = { FALSE, FALSE, FALSE, FALSE, FALSE };
	SINVENITEM *pDEL_ITEM(NULL);
	SITEMCUSTOM sDEL_CUSTOM;

	BOOL bOK(FALSE);
	SITEMCUSTOM sITEM_NEW;
	CTime cTIME;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( SNATIVEID(pNetMsg->dwB_NID) );
	if ( !pITEM )										goto _REQ_FAIL;

	if ( !pCrow )										goto _REQ_FAIL;
	if ( pCrow->GETCROW() != CROW_NPC )					goto _REQ_FAIL;

	SNpcTalk* pTalk = pCrow->m_pCrowData->m_sNpcTalkDlg.GetTalk( pNetMsg->dwGlobalID );

	if ( !pTalk )										goto _REQ_FAIL;

	// Need Add New Item Con.

	// NPC?? ????? ?????? ????? ????? ??
//	if ( pTalk->m_dwACTION_PARAM1 != pNetMsg->dwA_NID 
//		|| pTalk->m_dwACTION_PARAM2 != pNetMsg->dwB_NID ) goto _REQ_FAIL;

	//jdevtodo
	//pending num logic and vector logic
	if ( pTalk->m_sNeedItem[0].dwItemID != pNetMsg->dwA_NID[0] ||
		 pTalk->m_sNeedItem[1].dwItemID != pNetMsg->dwA_NID[1] ||
		 pTalk->m_sNeedItem[2].dwItemID != pNetMsg->dwA_NID[2] ||
		 pTalk->m_sNeedItem[3].dwItemID != pNetMsg->dwA_NID[3] ||
		 pTalk->m_sNeedItem[4].dwItemID != pNetMsg->dwA_NID[4] ||
		 pTalk->m_dwACTION_PARAM2 != pNetMsg->dwB_NID ) goto _REQ_FAIL;

	//	Note : char reset ?????? ??.
	//
	bITEM[0] = m_cInventory.GetPileItem ( SNATIVEID(pNetMsg->dwA_NID[0]), wPosX[0], wPosY[0] );
	BYTE i;
	// MAX_NEEDITEM_COUNT 5
	for( i = 1; i < MAX_NEEDITEM_COUNT; i++ )
	{
		if( pNetMsg->dwA_NID[i] == UINT_MAX )
			bITEM[i] = TRUE;
		else
			bITEM[i] = m_cInventory.GetPileItem ( SNATIVEID(pNetMsg->dwA_NID[i]), wPosX[i], wPosY[i] );
	}
	if( bITEM[0] == FALSE || bITEM[1] == FALSE || bITEM[2] == FALSE || bITEM[3] == FALSE || bITEM[4] == FALSE )
	{
		MsgFB.emFB = EMNPC_ITEM_TRADE_ITEM_FAIL;
		goto _REQ_FAIL;
	}

	//	?????? ?????? ???.
	// MAX_NEEDITEM_COUNT 5
	for( i = 0; i < MAX_NEEDITEM_COUNT; i++ )
	{
		if( pNetMsg->dwA_NID[i] == UINT_MAX ) continue;

		pDEL_ITEM = m_cInventory.GetItem ( wPosX[i], wPosY[i] );
		if ( !pDEL_ITEM )									goto _REQ_FAIL;
		sDEL_CUSTOM = pDEL_ITEM->sItemCustom;

		//	Note : ?????? ?????? ????.
		m_cInventory.DeleteItem ( wPosX[i], wPosY[i] );

		//	Note : ????? ?????? ????? ????????? ???.
		bOK = m_cInventory.FindInsrtable ( pITEM->sBasicOp.wInvenSizeX, pITEM->sBasicOp.wInvenSizeY, wInsertX, wInsertY );
		if ( !bOK )
		{
			//	Note : ????? ?????? ????? ?????? ??????, ????? ?????? ??? ???.
			m_cInventory.InsertItem ( sDEL_CUSTOM, wPosX[i], wPosY[i] );

			MsgFB.emFB = EMNPC_ITEM_TRADE_INSERT_FAIL;
			goto _REQ_FAIL;
		}
	}

	//	Note :???????? ???? ???? ??? ???.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sDEL_CUSTOM, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, sDEL_CUSTOM.wTurnNum );

	//	Note : ????? ?????? ????.
	//
	sITEM_NEW.sNativeID = SNATIVEID(pNetMsg->dwB_NID);
	cTIME = CTime::GetCurrentTime();
	sITEM_NEW.tBORNTIME = cTIME.GetTime();

	sITEM_NEW.wTurnNum = 1;
	sITEM_NEW.cGenType = EMGEN_NPC;
	sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
	sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
	sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, EMGEN_NPC );

	/*item color, Juver, 2018/01/08 */
	SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
	if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
	{
		sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
		sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
	}

	// ?????? ????????? ????? ???? ??? ???? ( ???? : NpcItem, ?????? ???? ???? )
	//sITEM_NEW.cDAMAGE = pITEM->sBasicOp.wGradeAttack;
	//sITEM_NEW.cDEFENSE = pITEM->sBasicOp.wGradeDefense;

	//	???? ??? ????.
	if( sITEM_NEW.GENERATE_RANDOM_OPT() )
	{
		GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
	}

	m_cInventory.InsertItem ( sITEM_NEW, wInsertX, wInsertY );
	SINVENITEM *pINVENITEM = m_cInventory.GetItem ( wInsertX, wInsertY );
	if ( !pINVENITEM ) return E_FAIL;

	//	Note :???????? ???? ???? ??? ???.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sITEM_NEW, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, sITEM_NEW.wTurnNum );

	//	Note : ?????? ????? ??? ????? ???? ????.
	//
	QuestStartFromGetITEM ( sITEM_NEW.sNativeID );



	//	[??????] ??? ?????? ????, ????? ?????? ?????.
	for( i = 0; i < 5; i++ )
	{
		if( pNetMsg->dwA_NID[i] == UINT_MAX ) 
		{
			continue;
		}
		NetMsgDelete.wPosX = wPosX[i];
		NetMsgDelete.wPosY = wPosY[i];
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgDelete);
	}

	//	??? ?????? ?????? ?????.
	
	NetMsgInsert.Data = *pINVENITEM;
	NetMsgInsert.bAllLine = true;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInsert);


	//	Note : ??? ????.
	//
	MsgFB.emFB = EMNPC_ITEM_TRADE_SUCCEED;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;

_REQ_FAIL:

	//	Note : ???? ???? ??????????? ???.
	//
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqPhoneNumber( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_PHONE_NUMBER *pNetMsg = (GLMSG::SNETPC_PHONE_NUMBER*) nmg;

	// DB?? ??????
	CSetChaPhoneNumber* pDBAction = new CSetChaPhoneNumber( m_dwClientID, m_dwCharID, pNetMsg->szPhoneNumber );

	if( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob( pDBAction );
	}

	return S_OK;
}

// *****************************************************
// Desc: ????? ???? ??? ???
// *****************************************************
HRESULT GLChar::MsgPhoneNumber( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_PHONE_NUMBER_FROM_DB *pNetMsg = (GLMSG::SNETPC_PHONE_NUMBER_FROM_DB *)nmg;

	// ????????? ??? ??? ????.
	GLMSG::SNETPC_PHONE_NUMBER_FB MsgFB;

	if ( pNetMsg->emFB == EMSMS_PHONE_NUMBER_FROM_DB_FAIL )
	{
		MsgFB.emFB = EMSMS_PHONE_NUMBER_FROM_DB_FAIL;
		StringCchCopy ( MsgFB.szPhoneNumber, SMS_RECEIVER, pNetMsg->szPhoneNumber );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return S_FALSE;
	}

	StringCchCopy ( MsgFB.szPhoneNumber, SMS_RECEIVER, pNetMsg->szPhoneNumber );
	MsgFB.emFB = EMSMS_PHONE_NUMBER_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	// ????? ?????? ?????????? ???
	GLMSG::SNETPC_PHONE_NUMBER_AGTBRD NetMsgAgt;
	NetMsgAgt.dwID = m_dwGaeaID;
	StringCchCopy ( NetMsgAgt.szName, CHAR_SZNAME, m_szName );
	StringCchCopy ( NetMsgAgt.szNewPhoneNumber, SMS_RECEIVER, pNetMsg->szPhoneNumber );
	GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAgt );

	GLGaeaServer::GetInstance().ChangeNameMap( this, pNetMsg->szPhoneNumber );

	return S_OK;
}

HRESULT	GLChar::MsgPetReviveInfo ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_PETREVIVEINFO* pNetMsg = ( GLMSG::SNETPET_REQ_PETREVIVEINFO* ) nmg;
	CGetRestorePetList *pDbAction = new CGetRestorePetList ( m_dwCharID, m_dwClientID );
	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDBMan ) pDBMan->AddJob ( pDbAction );

	return S_OK;
}

HRESULT GLChar::ActiveVehicle ( bool bActive, bool bMoveMap )
{
	/////////////////////////////////////////////////////////////////////////////
	//Fix Vehicle Card
	SITEM* pItem = GLItemMan::GetInstance().GetItem(m_PutOnItems[SLOT_VEHICLE].sNativeID);
	if (!pItem) return E_FAIL;

	if (IsCoolTime(m_PutOnItems[SLOT_VEHICLE].sNativeID))
		return E_FAIL;

	if (pItem->sBasicOp.IsCoolTime())
		SetCoolTime(m_PutOnItems[SLOT_VEHICLE].sNativeID, pItem->sBasicOp.emCoolType);
	/////////////////////////////////////////////////////////////////////////////

    // ????
	if ( bActive )
	{
		GLMSG::SNETPC_ACTIVE_VEHICLE_FB NetMsgFB;

		if ( m_bVehicle ) 
		{
			NetMsgFB.bActive = bActive;
			NetMsgFB.emFB = EMVEHICLE_SET_FB_RESET;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return E_FAIL;
		}

		m_bVehicle = TRUE;
		
		/*vehicle system, Juver, 2017/08/07 */
		int emType = m_sVehicle.m_emTYPE ;	
		if ( emType == VEHICLE_TYPE_BOARD )
		{
			m_emANISUBTYPE = (EMANI_SUBTYPE) ( AN_SUB_HOVERBOARD );
		}
		else if ( emType == VEHICLE_TYPE_SKATE )
		{
			m_emANISUBTYPE = (EMANI_SUBTYPE) ( AN_SUB_SKATEBOARD );
		}else{
			m_emANISUBTYPE = (EMANI_SUBTYPE) ( AN_SUB_NONE );
		}

		SetSTATE(EM_ACT_PEACEMODE);

		/*vehicle booster system, Juver, 2017/08/11 */
		VehicleBoosterStateReset();

		if ( m_sVehicle.m_bBooster )
			VehicleBoosterStateCharge( true );

		// ??????? ????
		for ( int i = 0; i < SKILLFACT_SIZE; ++i )
		{
			if ( m_sSKILLFACT[i].sNATIVEID == NATIVEID_NULL() ) continue;
			
			PGLSKILL pSkill = GLSkillMan::GetInstance().GetData( m_sSKILLFACT[i].sNATIVEID );

			if ( pSkill && pSkill->m_sBASIC.emIMPACT_SIDE != SIDE_ENEMY )
			{
				DISABLESKEFF( i );
			}	
		}

		// ??????? ???? 
		m_sQITEMFACT.RESET();
		m_sPKCOMBOCOUNT.RESET();

		// ??? ??? ????? ????
		//GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID,true );

		/*skill summon, Juver, 2017/10/09 */
		for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
			GLGaeaServer::GetInstance().DropOutSummon ( m_dwSummonGUID_FLD[i] );

		GLCHARLOGIC::INIT_DATA ( FALSE, FALSE );
		ReSelectAnimation();

		NetMsgFB.bActive = true;
		NetMsgFB.emFB = EMVEHICLE_SET_FB_OK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		
		// ????? ???
		GLMSG::SNETPC_ACTIVE_VEHICLE_BRD NetMsgBRD;

		NetMsgBRD.bActive = true;
		NetMsgBRD.dwGaeaID = m_dwGaeaID;

		SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBRD) );

		
	}
	// ??????
	else 
	{
		GLMSG::SNETPC_ACTIVE_VEHICLE_FB NetMsgFB;

		if ( !m_bVehicle ) 
		{
//			CDebugSet::ToLogFile ( "Current Active : %d, bActive : %d",m_bVehicle, bActive );
			NetMsgFB.bActive = bActive;
			NetMsgFB.emFB = EMVEHICLE_SET_FB_RESET;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return E_FAIL;
		}

		m_bVehicle = FALSE;		
		EMSLOT emRHand = GetCurRHand();
		EMSLOT emLHand = GetCurLHand();
		m_emANISUBTYPE = CHECK_ANISUB ( m_pITEMS[emRHand], m_pITEMS[emLHand]  );

		/*vehicle booster system, Juver, 2017/08/11 */
		VehicleBoosterStateReset();

        // ??????? ????
		for ( int i = 0; i < SKILLFACT_SIZE; ++i )
		{
			if ( m_sSKILLFACT[i].sNATIVEID == NATIVEID_NULL() ) continue;
			
			PGLSKILL pSkill = GLSkillMan::GetInstance().GetData( m_sSKILLFACT[i].sNATIVEID );

			if ( pSkill && pSkill->m_sBASIC.emIMPACT_SIDE != SIDE_ENEMY )
			{
				DISABLESKEFF( i );
			}	
		}

		// ??????? ???? 
		m_sQITEMFACT.RESET();
		m_sPKCOMBOCOUNT.RESET();
		
		GLCHARLOGIC::INIT_DATA ( FALSE, FALSE );
		ReSelectAnimation();

		NetMsgFB.bActive = false;
		NetMsgFB.emFB = EMVEHICLE_SET_FB_OK;
		NetMsgFB.bLeaveFieldServer = bMoveMap;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		
		// ????? ???
		GLMSG::SNETPC_ACTIVE_VEHICLE_BRD NetMsgBRD;

		NetMsgBRD.bActive = false;
		NetMsgBRD.dwGaeaID = m_dwGaeaID;

		SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBRD) );

		
		if ( !m_sPassenger.Valid() )				return S_OK;
		DWORD dwTargetID = GAEAID_NULL; //pMyChar->m_sPassenger.GetPassenger();
		PGLCHAR pTarChar = NULL;
		if ( m_bPassenger )
		{
			dwTargetID = m_sPassenger.GetDriver();
			pTarChar = GLGaeaServer::GetInstance().GetChar ( dwTargetID );
		}
		else
		{
			dwTargetID = m_sPassenger.GetPassenger();
			pTarChar = GLGaeaServer::GetInstance().GetChar ( dwTargetID );
		}

		if ( !pTarChar ) return FALSE;

		//	??? ???.
		m_sPassenger.Reset();
		pTarChar->m_sPassenger.Reset();

		{
			GLMSG::SNET_PASSENGER_CANCEL_TAR NetMsg;
			NetMsg.emCancel = EMPASSENGER_CANCEL_OTHER;
			GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg );
		}

		{
			GLMSG::SNET_PASSENGER_CANCEL_TAR NetMsg;
			NetMsg.emCancel = EMPASSENGER_CANCEL_OTHER;
			GLGaeaServer::GetInstance().SENDTOAGENT ( pTarChar->m_dwClientID, &NetMsg );
		}

		if ( m_bPassenger )
		{
			m_bPassenger = false;
			GLMSG::SNET_PASSENGER_BRD NetMsgBRD;
			NetMsgBRD.dwGaeaID = m_dwGaeaID;
			NetMsgBRD.bActive = false;
			NetMsgBRD.dwDriverID = GAEAID_NULL;
			NetMsgBRD.dwPassengerID = GAEAID_NULL;
			NetMsgBRD.emTYPE = VEHICLE_TYPE_NONE;
			NetMsgBRD.sVehicleID = NATIVEID_NULL();
			SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
		}

		if ( pTarChar->m_bPassenger )
		{
			pTarChar->m_bPassenger = false;
			GLMSG::SNET_PASSENGER_BRD NetMsgBRD;
			NetMsgBRD.dwGaeaID = pTarChar->m_dwGaeaID;
			NetMsgBRD.bActive = false;
			NetMsgBRD.dwDriverID = GAEAID_NULL;
			NetMsgBRD.dwPassengerID = GAEAID_NULL;
			NetMsgBRD.emTYPE = VEHICLE_TYPE_NONE;
			NetMsgBRD.sVehicleID = NATIVEID_NULL();
			pTarChar->SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
		}

	}

	return S_OK;
}

HRESULT GLChar::MsgVehicleSlotExHold( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD* )nmg;
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_FB NetMsgFB;

	/*packet attack crash fix - ufdev*/
	if (!pNetMsg) return E_FAIL;
	if (pNetMsg->emSuit >= VEHICLE_ACCETYPE_SIZE)
	{
		CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "MsgVehicleSlotExHold: Invalid emSuit: %u, CharID: %d", pNetMsg->emSuit, m_dwCharID);
		return E_FAIL;
	}

	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	//	Note : ????????? ??? ???? ??? ???? ?????? ???? ?? ?? ????? ??.

	SITEMCUSTOM sHoldItemCustom = GET_HOLD_ITEM ();
	SITEMCUSTOM	sSlotItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem ( sHoldItemCustom.sNativeID );
	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );

	if ( !pHoldItem || !pSlotItem ) 
	{
		// ??????
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHoldItem->sBasicOp.emItemType != ITEM_SUIT )						return E_FAIL;

	if ( pHoldItem->sSuitOp.emSuit < SUIT_VEHICLE_SKIN && pHoldItem->sSuitOp.emSuit > SUIT_VEHICLE_PARTS_C )
	{
		// ???? ???????? ????
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// ???? ??? ??????
	if ( pHoldItem->sSuitOp.emSuit != pSlotItem->sSuitOp.emSuit )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_NOMATCH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL; 
	}

	if ( !m_sVehicle.CheckSlotItem( pHoldItem->sBasicOp.sNativeID, pNetMsg->emSuit ) ) return E_FAIL;

	// ????? ???????? ???? ?????????
	m_sVehicle.SetSlotItem ( pNetMsg->emSuit, sHoldItemCustom );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	// ??????? ???????? ??? ???
	HOLD_ITEM ( sSlotItemCustom );

	// ?????? ???
	NetMsgFB.emFB		 = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	NetMsgFB.sItemCustom = m_sVehicle.m_PutOnItems[pNetMsg->emSuit];
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);


	// ??? ??????? ??? ???????? ??? ???? ?????? ???
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID	  = m_dwGaeaID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB????
	
	return S_OK;
}

HRESULT GLChar::MsgVehicleHoldToSlot( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_HOLD_TO_SLOT* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_HOLD_TO_SLOT* )nmg;
	GLMSG::SNET_VEHICLE_REQ_HOLD_TO_SLOT_FB NetMsgFB;

	/*packet attack crash fix - ufdev*/
	if (!pNetMsg) return E_FAIL;
	if (pNetMsg->emSuit >= VEHICLE_ACCETYPE_SIZE)
	{
		CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "MsgVehicleHoldToSlot: Invalid emSuit: %u, CharID: %d", pNetMsg->emSuit, m_dwCharID);
		return E_FAIL;
	}

	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	SITEMCUSTOM sHoldItemCustom = GET_HOLD_ITEM ();

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem ( sHoldItemCustom.sNativeID );

	if ( !pHoldItem ) 
	{
		// ??????
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHoldItem->sBasicOp.emItemType != ITEM_SUIT )						return E_FAIL;

	if ( pHoldItem->sSuitOp.emSuit < SUIT_VEHICLE_SKIN && pHoldItem->sSuitOp.emSuit > SUIT_VEHICLE_PARTS_C )
	{
		// ???? ???????? ????
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// ???? ??? ??????
	if ( pHoldItem->sSuitOp.emSuit != pNetMsg->emSuit )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_NOMATCH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL; 
	}

	if ( !m_sVehicle.CheckSlotItem( pHoldItem->sBasicOp.sNativeID, pNetMsg->emSuit ) ) return E_FAIL;

	// ????? ???????? ????? ?????????
	m_sVehicle.SetSlotItem ( pNetMsg->emSuit, sHoldItemCustom );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	// ????? ???????? ???????
	RELEASE_HOLD_ITEM ();

	// ?????? ???
	NetMsgFB.emFB		 = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	NetMsgFB.sItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	// ??? ??????? ??? ???????? ??? ???? ?????? ???
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID	  = m_dwGaeaID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB????
	
	return S_OK;
}

HRESULT GLChar::MsgVehicleSlotToHold( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_SLOT_TO_HOLD* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_SLOT_TO_HOLD* )nmg;
	GLMSG::SNET_VEHICLE_REQ_SLOT_TO_HOLD_FB NetMsgFB;

	/*packet attack crash fix - ufdev*/
	if (!pNetMsg) return E_FAIL;
	if (pNetMsg->emSuit >= VEHICLE_ACCETYPE_SIZE)
	{
		CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "MsgVehicleSlotToHold: Invalid emSuit: %u, CharID: %d", pNetMsg->emSuit, m_dwCharID);
		return E_FAIL;
	}

	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	SITEMCUSTOM	sSlotItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );
	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );

	if ( !pSlotItem ) 
	{
		// ??????
		NetMsgFB.emFB = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// ?????? ???????? ??? ???
	HOLD_ITEM ( sSlotItemCustom );

	// ?????? ???????? ???????.
	m_sVehicle.ReSetSlotItem ( pNetMsg->emSuit );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	// ?????? ???
	NetMsgFB.emFB		 = EMVEHICLE_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	// ??? ??????? ??? ???????? ??? ???? ?????? ???
	GLMSG::SNET_VEHICLE_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID	  = m_dwGaeaID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = SITEMCUSTOM ( NATIVEID_NULL() );
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB????
	
	return S_OK;
}


HRESULT GLChar::MsgVehicleRemoveSlot( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM* )nmg;
	
	/*packet attack crash fix - ufdev*/
	if (!pNetMsg) return E_FAIL;
	if (pNetMsg->emSuit >= VEHICLE_ACCETYPE_SIZE)
	{
		CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "MsgVehicleRemoveSlot: Invalid emSuit: %u, CharID: %d", pNetMsg->emSuit, m_dwCharID);
		return E_FAIL;
	}

	/* vehicle no accessory, Juver, 2018/02/14 */
	SITEM* pitem_vehicle = GLItemMan::GetInstance().GetItem( m_sVehicle.m_sVehicleID );
	if ( pitem_vehicle && pitem_vehicle->sVehicle.bNoAcc )	return E_FAIL;

	WORD wPosX(0), wPosY(0);
	SITEMCUSTOM	sSlotItemCustom = m_sVehicle.GetSlotitembySuittype ( pNetMsg->emSuit );

	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );
	if ( !pSlotItem ) 
	{
		// ??? ????
		return E_FAIL;
	}

	BOOL bOk = m_cInventory.FindInsrtable ( pSlotItem->sBasicOp.wInvenSizeX, pSlotItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
	if ( !bOk )
	{
		//	????? ????????.
		return E_FAIL;
	}

	// ????? ???
	m_cInventory.InsertItem ( sSlotItemCustom, wPosX, wPosY );

	// ????????? ????
	m_sVehicle.ReSetSlotItem ( pNetMsg->emSuit );
	m_fVehicleSpeedRate = m_sVehicle.GetSpeedRate();
	m_fVehicleSpeedVol = m_sVehicle.GetSpeedVol();
	INIT_DATA( FALSE, FALSE );

	GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM_FB NetMsgFB;
	NetMsgFB.emSuit = pNetMsg->emSuit;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	// ????????? ????? ???
	GLMSG::SNET_VEHICLE_REQ_REMOVE_SLOTITEM_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID = m_dwGaeaID;
	NetMsgBRD.emSuit = pNetMsg->emSuit;
	SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	return S_OK;
}

HRESULT GLChar::MsgVehicleGiveBattery( NET_MSG_GENERIC* nmg )
{

	GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY* ) nmg;
	
	/*packet attack crash fix - ufdev*/
	if (!pNetMsg) return E_FAIL;
	const WORD MAX_INVEN_X = 255;
	const WORD MAX_INVEN_Y = 255;
	if (pNetMsg->wPosX >= MAX_INVEN_X || pNetMsg->wPosY >= MAX_INVEN_Y)
	{
		CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "MsgVehicleGiveBattery: Invalid position Name: %s, CharID: %d, PosX: %u, PosY: %u", m_szName, m_dwCharID, pNetMsg->wPosX, pNetMsg->wPosY);
		return E_FAIL;
	}

	GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY_FB NetMsgFB;
	SNATIVEID sNativeID;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDITEM;
		return E_FAIL;
	}

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDITEM;
		return E_FAIL;
	}

	// ??? ???? ??
	if ( pItem->sBasicOp.emItemType != ITEM_VEHICLE )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDITEM;
		return E_FAIL;
	}

	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDBATTERY;
		return E_FAIL;
	}

	// ????? ???? ??
	if ( pHold->sBasicOp.emItemType != ITEM_VEHICLE_OIL )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDBATTERY;
		return E_FAIL;
	}

	// ?????? ?????? ???? ????? ???????? ????.
	SITEM* pPutOnItem = GLItemMan::GetInstance().GetItem ( m_PutOnItems[SLOT_HOLD].sNativeID );
	if( pHold != pPutOnItem )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_GIVE_BATTERY_FB_INVALIDBATTERY;
		return E_FAIL;
	}

	sNativeID = pHold->sBasicOp.sNativeID;

	switch ( pHold->sDrugOp.emDrug )
	{
	case ITEM_DRUG_HP:
		{
			if ( pInvenItem->sItemCustom.dwVehicleID == 0 ) return E_FAIL;

			CGetVehicleBattery* pDbAction = new CGetVehicleBattery ( m_dwClientID,
														m_dwCharID,
														pInvenItem->sItemCustom.dwVehicleID,
														pInvenItem->sItemCustom.sNativeID,
														pHold->sDrugOp.wCureVolume, 
														pHold->sDrugOp.bRatio,
														sNativeID,
														pHold->sVehicle.emVehicleType );													   ;

			GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
			if ( pDBMan ) pDBMan->AddJob ( pDbAction );
		}
		break;

	default:
		break;
	}

	return S_OK;

}

HRESULT	GLChar::MsgGetVehicleFullFromDB ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_GET_BATTERY_FROMDB_FB* pIntMsg = ( GLMSG::SNET_VEHICLE_REQ_GET_BATTERY_FROMDB_FB* ) nmg;
	
	/*packet attack crash fix - ufdev*/
	if (!pIntMsg) return E_FAIL;

	switch ( pIntMsg->emFB )
	{
	case EMVEHICLE_REQ_GET_BATTERY_FROMDB_FAIL:
		{
			GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY_FB NetMsgFB;
			NetMsgFB.emFB = EMVEHICLE_REQ_GET_BATTERY_FROMDB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		}
		break;

	case EMVEHICLE_REQ_GET_BATTERY_FROMDB_OK:
		{
			// ?? ?????? ???? ???
			GLITEMLMT::GetInstance().ReqVehicleAction( pIntMsg->dwVehicleID, 
													pIntMsg->sBatteryID,
													EMVEHICLE_ACTION_BATTERY_BEFORE, 
													pIntMsg->nFull );

			/*dmk14 vehicle fix*/
			if ( pIntMsg->emType >= VEHICLE_TYPE_SIZE )	break;

			int nFull = pIntMsg->nFull;
			int nMaxFull = GLCONST_VEHICLE::pGLVEHICLE[pIntMsg->emType]->m_nFull;
			if ( nFull >= nMaxFull ) break;

			if ( pIntMsg->bRatio )
			{
				nFull += ( nMaxFull*pIntMsg->wCureVolume )/100;
				if ( nFull > nMaxFull ) nFull = nMaxFull;
			}
			else
			{
				nFull += pIntMsg->wCureVolume;
				if ( nFull > nMaxFull ) nFull = nMaxFull;
			}

			CSetVehicleBattery* pDbAction = new CSetVehicleBattery( m_dwClientID, m_dwCharID, pIntMsg->dwVehicleID, nFull );
			GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
			if ( pDbMan ) pDbMan->AddJob ( pDbAction );
			DoDrugSlotItem ( SLOT_HOLD );

			// ?? ?????? ???? ???
			GLITEMLMT::GetInstance().ReqVehicleAction(	pIntMsg->dwVehicleID,
													pIntMsg->sBatteryID,
													EMVEHICLE_ACTION_BATTERY_AFTER,
													nFull );

			// ???? ?????? ???? ???? ????????? ?????? ?????????.
			// ?????? ?????? ????????? ????? ??? ?????? ???? ????
			if ( m_sVehicle.m_dwGUID == pIntMsg->dwVehicleID )	
				m_sVehicle.IncreaseFull ( pIntMsg->wCureVolume, pIntMsg->bRatio );


			GLMSG::SNET_VEHICLE_REQ_GIVE_BATTERY_FB NetMsgFB;
			NetMsgFB.emFB	   = EMVEHICLE_REQ_GIVE_BATTERY_FB_OK;
			NetMsgFB.dwVehicleID = pIntMsg->dwVehicleID;
			NetMsgFB.sItemID	= pIntMsg->sItemID;
			NetMsgFB.sBatteryID = pIntMsg->sBatteryID;
			NetMsgFB.nFull	   = nFull;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		}
	}

	return S_OK;
}

/*vehicle booster system, Juver, 2017/08/10 */
HRESULT GLChar::MsgVehicleEnableBooster( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_VEHICLE_REQ_ENABLE_BOOSTER* pNetMsg = ( GLMSG::SNET_VEHICLE_REQ_ENABLE_BOOSTER* ) nmg;

	/*packet attack crash fix - ufdev*/
	if (!pNetMsg) return E_FAIL;
	const WORD MAX_INVEN_X = 255;
	const WORD MAX_INVEN_Y = 255;
	if (pNetMsg->wPosX >= MAX_INVEN_X || pNetMsg->wPosY >= MAX_INVEN_Y)
	{
		CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "MsgVehicleEnableBooster: Invalid position Name: %s, CharID: %d, PosX: %u, PosY: %u", m_szName, m_dwCharID, pNetMsg->wPosX, pNetMsg->wPosY);
		return E_FAIL;
	}

	GLMSG::SNET_VEHICLE_REQ_ENABLE_BOOSTER_FB NetMsgFB;
	SNATIVEID sNativeID;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pItem->sBasicOp.emItemType != ITEM_VEHICLE )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold ) 
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_CARD;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHold->sBasicOp.emItemType != ITEM_CARD_BIKEBOOST )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_CARD;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pPutOnItem = GLItemMan::GetInstance().GetItem ( m_PutOnItems[SLOT_HOLD].sNativeID );
	if( pHold != pPutOnItem )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_CARD;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHold->sVehicle.emVehicleType != pItem->sVehicle.emVehicleType )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_TYPE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHold->sVehicle.emVehicleSubType != pItem->sVehicle.emVehicleSubType )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_TYPE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	DWORD dwVehicleID = pInvenItem->sItemCustom.dwVehicleID;
	if (  dwVehicleID == 0 )
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_INVALID_ITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_sVehicle.m_dwGUID == dwVehicleID && m_sVehicle.IsBooster() )	
	{
		NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_ALREADY_ENABLED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	CSetVehicleBooster* pDbAction = new CSetVehicleBooster( m_dwClientID, m_dwCharID, dwVehicleID, TRUE );
	GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDbMan ) pDbMan->AddJob ( pDbAction );

	DoDrugSlotItem ( SLOT_HOLD );

	if ( m_sVehicle.m_dwGUID == dwVehicleID )	
	{
		m_sVehicle.SetBooster( TRUE );
	}

	GLITEMLMT::GetInstance().ReqVehicleAction( dwVehicleID, pHold->sBasicOp.sNativeID, EMVEHICLE_ACTION_BOOSTER_ENABLE, m_sVehicle.m_bBooster );


	NetMsgFB.emFB = EMVEHICLE_REQ_ENABLE_BOOSTER_FB_OK;
	NetMsgFB.dwVehicleID = dwVehicleID;
	NetMsgFB.sCardID = pHold->sBasicOp.sNativeID;
	NetMsgFB.sItemID = pItem->sBasicOp.sNativeID;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;

}

HRESULT GLChar::MsgReqVietnamGainType ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_VIETNAM_TIME_REQ_FB NetMsgFB;
	NetMsgFB.gameTime  = m_sVietnamSystem.gameTime;
	NetMsgFB.loginTime = m_sVietnamSystem.loginTime;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	GLMSG::SNETPC_VIETNAM_GAINTYPE NetMsg;
	NetMsg.dwGainType = (BYTE)m_dwVietnamGainType;
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );
	return S_OK;
}

HRESULT GLChar::MsgItemShopOpen( NET_MSG_GENERIC* nmg ) // ItemShopOpen
{
#if defined ( JP_PARAM ) || defined ( _RELEASED)	// JAPAN Item Shop
	
	GLMSG::SNETPC_OPEN_ITEMSHOP* NetMsg = ( GLMSG::SNETPC_OPEN_ITEMSHOP* ) nmg;

	if ( m_bItemShopOpen == NetMsg->bOpen ) return E_FAIL;

	m_bItemShopOpen = NetMsg->bOpen;

	GLMSG::SNETPC_OPEN_ITEMSHOP_BRD NetMsgBrd;
	NetMsgBrd.bOpen = m_bItemShopOpen;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsgBrd) );

#endif
	
	return S_OK;
}

HRESULT GLChar::MsgAttendReward ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_ATTEND_REWARD_FLD* NetMsg = ( GLMSG::SNETPC_REQ_ATTEND_REWARD_FLD* ) nmg;

	GLMSG::SNETPC_REQ_ATTEND_REWARD_CLT	NetMsgFb;

	if ( NetMsg->idAttendReward == NATIVEID_NULL() )
	{
		NetMsgFb.idAttendReward = NetMsg->idAttendReward;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFb );
		return S_OK;
	}

	NetMsgFb.idAttendReward = NetMsg->idAttendReward;
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFb );	

	CString strPurKey;
	CString strUserID = m_szUID;
	CTime cCurTime ( CTime::GetCurrentTime() );
	strPurKey.Format( "%04d%02d%02d%s", cCurTime.GetYear(), cCurTime.GetMonth(), cCurTime.GetDay(), strUserID.GetString() );

	CInsertAttendItem* pDbAction = new CInsertAttendItem( strPurKey, strUserID, NetMsg->idAttendReward.wMainID, NetMsg->idAttendReward.wSubID );
	GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDbMan ) pDbMan->AddJob ( pDbAction );

	return S_OK;
}

HRESULT	GLChar::MsgGathering( NET_MSG_GENERIC* nmg )
{
	if ( !m_pLandMan )	return E_FAIL;

	GLMSG::SNETPC_REQ_GATHERING *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_GATHERING*> ( nmg );

	

	PGLMATERIAL pMaterial = m_pLandMan->GetMaterial ( pNetMsg->dwTargetID );

	if ( !pMaterial )
	{
		//	???????? ??????????.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_NOCROW;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	if ( pMaterial->GetCrow() != CROW_MATERIAL )
	{
		//	???????? ??????????.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_NOTTYPE;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	if ( !pMaterial->IsValidBody()  )
	{
		//	???????? ??????????.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_NOCROW;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	// ??????
	if ( !IsValidBody() )	return E_FAIL;
	if ( IsACTION( GLAT_GATHERING ) )
	{
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_GATHERING;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	//	??? ??
	D3DXVECTOR3 vPos;
	vPos = m_vPos;

	const D3DXVECTOR3 &vTarPos = pMaterial->GetPosition();

	D3DXVECTOR3 vDistance = vPos - vTarPos;
	float fDistance = D3DXVec3Length ( &vDistance );

	WORD wTarBodyRadius = 4;
	WORD wGatherRange = wTarBodyRadius + GETBODYRADIUS() + 2;
	WORD wGatherAbleDis = wGatherRange + 15;

	if ( fDistance>wGatherAbleDis )
	{
		//	????? ????.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_DISTANCE;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

		return E_FAIL;
	}


	// ??? ???????? ????????????

	if ( pMaterial->m_dwGatherCharID != GAEAID_NULL )
	{
		//	????? ????.
		GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
		NetMsg.emFB = EMREQ_GATHER_FB_USE;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	int nTime = RandomNumber( pMaterial->m_pCrowData->m_wGatherTimeLow, pMaterial->m_pCrowData->m_wGatherTimeHigh );
	// crow?? ????
	pMaterial->m_dwGatherCharID = m_dwGaeaID;
	pMaterial->m_fGatherTime = (float)nTime;

	// random ??? ??????? ??? ??

	//	User?? ????
	TurnAction ( GLAT_GATHERING );

	m_dwANISUBSELECT = pMaterial->m_pCrowData->m_wGatherAnimation;

	//	????? ????.
	GLMSG::SNETPC_REQ_GATHERING_FB NetMsg;
	NetMsg.emFB = EMREQ_GATHER_FB_OK;
	NetMsg.dwTime = nTime; // pCrow->dwTime;
	NetMsg.dwAniSel = m_dwANISUBSELECT;
	NetMsg.dwGaeaID = pMaterial->m_dwGlobID;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

	GLMSG::SNETPC_REQ_GATHERING_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwAniSel = m_dwANISUBSELECT;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	return S_OK;
}

/*dmk14 topup generator*/
HRESULT GLChar::MsgGenTopup ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_GEN_TOPUP_PIN *pNetMsg = (GLMSG::SNETPC_GEN_TOPUP_PIN *) nmg;

	if ( UserPrivilegeRank(m_dwUserLvl) <= (USER_MASTER+1) )	return E_FAIL;

	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if( !pDBMan )					return E_FAIL;

	CGenerateTopUpCode* pDbAction = new CGenerateTopUpCode( pNetMsg->dwEpValue , pNetMsg->dwCpValue, pNetMsg->dwPrice, m_dwUserID, m_dwClientID );
	if( pDBMan )	pDBMan->AddJob ( pDbAction );
	else			TEXTCONSOLEMSG_WRITE("ODBC Failed MsgGenTopup");

	return S_OK;
}

HRESULT GLChar::MsgViewTopup ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_VIEW_TOPUP *pNetMsg = (GLMSG::SNETPC_VIEW_TOPUP *) nmg;

	if ( UserPrivilegeRank(m_dwUserLvl) < USER_MASTER )	return E_FAIL;

	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if( !pDBMan )					return E_FAIL;

	CString strUser;
	GLMSG::SNETPC_VIEW_TOPUP_FB NetMsgFB;	
	pDBMan->ViewTopUpCode( NetMsgFB.wStatus, NetMsgFB.wValue, strUser, pNetMsg->szCode );
	::StringCchCopy(NetMsgFB.szCode, TOPUP_CODE_LENGTH+1, pNetMsg->szCode);
	::StringCchCopy(NetMsgFB.szUser, 21, strUser.GetString());

    GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;
}
/*9-7-23, total gold - ufdev */
HRESULT GLChar::MsgViewTotalGold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_VIEW_TOTALGOLD *pNetMsg = (GLMSG::SNETPC_VIEW_TOTALGOLD *) nmg;

	if ( UserPrivilegeRank(m_dwUserLvl) < USER_MASTER )	return E_FAIL;

	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if( !pDBMan )					return E_FAIL;

	GLMSG::SNETPC_VIEW_TOTALGOLD_FB NetMsgFB;	
	pDBMan->ViewTotalGold( NetMsgFB.lnTotalGold, pNetMsg->wType );

	if ( pNetMsg->wType == 1)
		NetMsgFB.bLocker = true;

	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;
}


HRESULT GLChar::MsgHPCheck( NET_MSG_GENERIC* nmg)
{
	if ( !IsValidBody() )					return S_OK;
	if ( m_wLevel < 350 )	return S_OK;
	if ( m_sCONFTING.IsCONFRONTING() )		return S_OK;
	if ( m_bVehicle )						return S_OK;
	if ( m_sHP.wNow == m_sHP.wMax )			return S_OK;
	if ( m_sHP.wNow == 0 )					return S_OK;
	if ( m_sMapID.wMainID == 222 )			return S_OK;
	
	GLMSG::SNETPC_HP_CHECK *pNetMsg = (GLMSG::SNETPC_HP_CHECK *) nmg;
	
	int wMaxHPDiff = abs((int)pNetMsg->m_sClientHP.wMax - (int)m_sHP.wMax);
	int wNowHPDiff = abs((int)pNetMsg->m_sClientHP.wNow - (int)m_sHP.wNow);
	
	bool bObviousCheaterHP(false);
	bool bObviousCheaterNowHP(false);
	if ( wMaxHPDiff > 1750 ) bObviousCheaterHP = true;
	if ( wNowHPDiff > 1750 ) m_wObviousCount++;
	
	if( m_sFreezeCheckHP.wNow == pNetMsg->m_sClientHP.wNow 
		&& bObviousCheaterHP ) m_wFreezeCount++; 

	if( m_wLevel >= 350 )
	{
		if( m_wObviousCount > 10 && bObviousCheaterNowHP ){
			CDebugSet::ToTracingFile(  "GerberSec-HP_ObviousDiff",
				"[wMaxC > wMaxS], [%d][%s], wNowC[%d], wMaxC[%d], wNowS[%d], wMaxS[%d], Frozen Value [%d]", 
				m_dwCharID, m_szName, pNetMsg->m_sClientHP.wNow, pNetMsg->m_sClientHP.wMax, m_sHP.wNow, m_sHP.wMax, m_sFreezeCheckHP.wNow  );
			GLMSG::SNETPC_DROPCHAR_TOAGENT DropMsg;
			DropMsg.dwCHARID  = GetCharID();
			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &DropMsg );
		}

		if( m_wFreezeCount > 10 && !bObviousCheaterNowHP && ( m_sMapID.wMainID == 23 || /*m_sMapID.wMainID == 222 ||*/ m_sMapID.wMainID == 231 || m_sMapID.wMainID == 214 ) )
		{
			bool bDontKick(false);
			if( pNetMsg->m_sClientHP.wNow == m_sHP.wNow ) bDontKick = true;
			if( pNetMsg->m_sClientHP.wMax == m_sHP.wMax ) bDontKick = true;
			if( !bDontKick )
			{
				CDebugSet::ToTracingFile(  "GerberSec-HP_MonitorFreeze",
					"[wMaxC > wMaxS], [%d][%s], wNowC[%d], wMaxC[%d], wNowS[%d], wMaxS[%d], Frozen Value [%d]", 
					m_dwCharID, m_szName, pNetMsg->m_sClientHP.wNow, pNetMsg->m_sClientHP.wMax, m_sHP.wNow, m_sHP.wMax, m_sFreezeCheckHP.wNow  );
				
				GLMSG::SNETPC_DROPCHAR_TOAGENT DropMsg;
				DropMsg.dwCHARID  = GetCharID();
				m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &DropMsg );
			}
		}
	
		if( pNetMsg->m_sClientHP.wNow > 200000 )
		{
			CDebugSet::ToTracingFile(  "GerberSec-HP_MonitorDC",
				"[wMaxC > wMaxS], [%d][%s], wNowC[%d], wMaxC[%d], wNowS[%d], wMaxS[%d]", 
				m_dwCharID, m_szName, pNetMsg->m_sClientHP.wNow, pNetMsg->m_sClientHP.wMax, m_sHP.wNow, m_sHP.wMax  );
			GLMSG::SNETPC_DROPCHAR_TOAGENT DropMsg;
			DropMsg.dwCHARID  = GetCharID();
			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &DropMsg );
		}

		if( pNetMsg->m_sClientHP.wMax > 200000 )
		{
			CDebugSet::ToTracingFile(  "GerberSec-HP_MonitorDC",
				"[wMaxC > wMaxS], [%d][%s], wNowC[%d], wMaxC[%d], wNowS[%d], wMaxS[%d]", 
				m_dwCharID, m_szName, pNetMsg->m_sClientHP.wNow, pNetMsg->m_sClientHP.wMax, m_sHP.wNow, m_sHP.wMax  );

			GLMSG::SNETPC_DROPCHAR_TOAGENT DropMsg;
			DropMsg.dwCHARID  = GetCharID();
			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &DropMsg );
		}

		if ( (m_sHP.wMax == pNetMsg->m_sClientHP.wMax) && (pNetMsg->m_sClientHP.wNow > m_sHP.wMax) )
		{
			CDebugSet::ToTracingFile(  "GerberSec-HP_MonitorNM",
				"[wNowC > wMaxS], [%d][%s], wNowC[%d], wMaxC[%d], wNowS[%d], wMaxS[%d]", 
				m_dwCharID, m_szName, pNetMsg->m_sClientHP.wNow, pNetMsg->m_sClientHP.wMax, m_sHP.wNow, m_sHP.wMax  );

			GLMSG::SNETPC_DROPCHAR_TOAGENT DropMsg;
			DropMsg.dwCHARID  = GetCharID();
			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &DropMsg );
		}
	}

	m_sFreezeCheckHP = pNetMsg->m_sClientHP;

	return S_OK;
}

#include "UFRebirthServer.inl"

HRESULT GLChar::MsgProcess ( NET_MSG_GENERIC* nmg )
{
	/*ufdev anti wpe 15-06-69*/
	if ( !nmg )							return E_FAIL;
	if ( nmg->dwSize > NET_DATA_BUFSIZE ) return E_FAIL;
    if (m_paidRebirth.uncertain) return E_FAIL;

	switch ( nmg->nType )
	{
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 AutoSystem
	case NET_MSG_GCTRL_REQ_AUTOSYSTEM:		MsgReqAutoSystem(nmg);			break;
	/*ufdev afk zone*/
	case NET_MSG_GCTRL_REQ_START_AFK_C2F:	MsgReqStartAFK(nmg);			break;
	case NET_MSG_GCTRL_REQ_CANCEL_AFK_C2F:	MsgReqCancelAFK(nmg);			break;
	/////////////////////////////////////////////////////////////////////////////

	case NET_MSG_GCTRL_REQ_READY:			MsgReady(nmg);					break;
	case NET_MSG_GCTRL_ACTSTATE:			MsgActState(nmg);				break;
	case NET_MSG_GCTRL_MOVESTATE:			MsgMoveState(nmg);				break;

	case NET_MSG_GCTRL_GOTO:				MsgGoto(nmg);					break;

	case NET_MSG_GCTRL_ATTACK:				MsgAttack(nmg);					break;

	case NET_MSG_GCTRL_ATTACK_CANCEL:		MsgAttackCancel(nmg);			break;

	case NET_MSG_GCTRL_REQ_FIELD_TO_INVEN:	MsgReqFieldToInven(nmg);		break;
	case NET_MSG_GCTRL_REQ_FIELD_TO_HOLD:	MsgReqFieldToHold(nmg);			break;

	case NET_MSG_GCTRL_REQ_INVEN_TO_HOLD:	MsgReqInvenToHold(nmg); 		break;
	case NET_MSG_GCTRL_REQ_HOLD_ARRAY:		MsgReqHoldArray(nmg);			break;
	case NET_MSG_GCTRL_REQ_INVEN_EX_HOLD:	MsgReqInvenExHold(nmg); 		break;
	case NET_MSG_GCTRL_REQ_INVEN_TO_SLOT:	MsgReqInvenToSlot(nmg);			break;
	case NET_MSG_GCTRL_REQ_INVEN_SORT:		MsgReqInvenSort(nmg);			break;

	case NET_MSG_GCTRL_REQ_VNGAIN_TO_HOLD:  MsgReqVNGainToHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_VNGAIN_EX_HOLD:  MsgReqVNGainExHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_VNGAIN:	MsgReqHoldToVNGain(nmg);		break;
	case NET_MSG_GCTRL_REQ_VNINVEN_TO_INVEN: MsgReqVNInvenToInven(nmg);		break;

	case NET_MSG_GCTRL_REQ_VNGAIN_INVEN_RESET: MsgReqVNGainInvenReset(nmg);		break;

	case NET_MSG_GCTRL_REQ_SLOT_TO_HOLD:	MsgReqSlotToHold(nmg);			break;
	case NET_MSG_GCTRL_REQ_SLOT_EX_HOLD:	MsgReqSlotExHold(nmg);			break;


	case NET_MSG_GCTRL_REQ_INVEN_SPLIT:		MsgReqInvenSplit(nmg);			break;


	case NET_MSG_GCTRL_REQ_HOLD_TO_FIELD:	MsgReqHoldToField(nmg); 		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_INVEN:	MsgReqHoldToInven(nmg); 		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_SLOT:	MsgReqHoldToSlot(nmg);			break;
	case NET_MSG_GCTRL_REQ_SLOT_CHANGE:		MsgReqSlotChange(nmg);			break;

	case NET_MSG_GCTRL_REQ_BUY_FROM_NPC:	MsgReqBuyFromNpc(nmg);			break;
	case NET_MSG_GCTRL_REQ_SALE_TO_NPC:		MsgReqSaleToNpc(nmg);			break;

	case NET_MSG_GCTRL_REQ_REBIRTH:			MsgReqReBirth(nmg);				break;
	case UFRebirth::RequestType: return MsgPaidRebirth(nmg);
	case NET_MSG_GCTRL_REQ_LEVELUP:			MsgReqLevelUp(nmg);				break;
	case NET_MSG_GCTRL_REQ_STATSUP:			MsgReqStatsUp(nmg);				break;
	case NET_MSG_GCTRL_REQ_STATSUP_OLD:		MsgReqStatsUpOld(nmg);			break;

	/*dmk14 add stats*/
	case NET_MSG_GCTRL_REQ_STATSUPCMD:		MsgReqStatsUpCmd(nmg);			break;

	case NET_MSG_GCTRL_REQ_LEARNSKILL:		MsgReqLearnSkill(nmg);			break;
	case NET_MSG_GCTRL_REQ_SKILLUP:			MsgReqSkillUp(nmg);				break;

	case NET_MSG_GCTRL_FIRECRACKER:			MsgReqFireCracker(nmg);			break;

	/* 4-23-23 Emoji System - ufdev */
	case NET_MSG_GCTRL_EMOJI:				MsgReqEmoji(nmg);			break;

	case NET_MSG_GCTRL_REQ_INVENDRUG:		MsgReqInvenDrug(nmg);			break;
	case NET_MSG_GCTRL_REQ_DAMAGE_OVERLAP:	MsgReqDamageOverlap(nmg);		break;
	case NET_MSG_GCTRL_REQ_SUICIDE_CMD:		MsgReqSuicideCmd(nmg);			break;
	case NET_MSG_GCTRL_INVEN_BOXOPEN:		MsgReqInvenBoxOpen(nmg);		break;
	case NET_MSG_GCTRL_REGISTER_CODEX:		MsgReqRegisterCodex(nmg);		break;
	case NET_MSG_GCTRL_INVEN_GMITEM:		MsgReqInvenGMItem(nmg);			break; //add itemcmd
	case NET_MSG_GCTRL_REQ_LEARNSKILL_NONINVEN:		MsgReqLearnSkillNonInven(nmg); break;//LearnSkill

/*11-3-25, ItemShop Ingame  Gift */
	case NET_MSG_GCTRL_GET_ITEMSHOP_FROMDB: MsgReqInvenItemShopInfo(nmg);		break;

	case NET_MSG_GCTRL_GET_CHARGEDITEM_FROMDB: MsgReqInvenBoxInfo(nmg);		break;
	case NET_MSG_GCTRL_INVEN_DISGUISE:		MsgReqInvenDisguise(nmg);		break;
	case NET_MSG_GCTRL_INVEN_CLEANSER:		MsgReqInvenCleanser(nmg);		break;
	case NET_MSG_GCTRL_CHARGED_ITEM_GET:	MsgReqInvenChargedItem(nmg);	break;

/*11-3-25, ItemShop Ingame  Gift */
	case NET_MSG_GCTRL_BUY_ITEMSHOP:		MsgReqInvenItemShop(nmg);		break;

/*11-3-25, ItemShop Ingame  Gift */
	case NET_MSG_ITEMSHOP_C2F_BUY_REQ:		MsgReqInvenItemShopCart(nmg);		break;

	case NET_MSG_GCTRL_INVEN_RANDOMBOXOPEN:	MsgReqInvenRandomBoxOpen(nmg);	break;
	/* Gacha System, ufdev 7/10/24 */
	case NET_MSG_GCTRL_OPEN_GACHA:			MsgReqOpenGacha(nmg);			break;

	case NET_MSG_GCTRL_INVEN_DISJUNCTION:	MsgReqInvenDisJunction(nmg);	break;

	case NET_MSG_GCTRL_REQ_SKILL:			MsgReqSkill(nmg);				break;
	case NET_MSG_GCTRL_SKILL_CANCEL:		MsgReqSkillCancel(nmg);			break;

	case NET_MSG_GCTRL_REQ_SKILLQ_ACTIVE:	MsgReqSkillQSetActive(nmg);		break;
	case NET_MSG_GCTRL_REQ_SKILLQ_SET:		MsgReqSkillQSet(nmg);			break;
	case NET_MSG_GCTRL_REQ_SKILLQ_RESET:	MsgReqSkillQReSet(nmg);			break;

	case NET_MSG_GCTRL_REQ_ACTIONQ_SET:		MsgReqActionQSet(nmg);			break;
	case NET_MSG_GCTRL_REQ_ACTIONQ_RESET:	MsgReqActionQReSet(nmg);		break;

	case NET_MSG_GCTRL_REQ_GETSTORAGE:		MsgReqGetStorage(nmg);			break;
	case NET_MSG_GCTRL_REQ_STORAGEDRUG:		MsgReqStorageDrug(nmg);			break;
	case NET_MSG_GCTRL_REQ_STORAGESKILL:	MsgReqStorageSkill(nmg);		break;

	case NET_MSG_GCTRL_REQ_STORAGE_TO_HOLD:	MsgReqStorageToHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_STORAGE_EX_HOLD:	MsgReqStorageExHold(nmg);		break;
	case NET_MSG_GCTRL_REQ_HOLD_TO_STORAGE:	MsgReqHoldToStorage(nmg);		break;

	case NET_MSG_GCTRL_STORAGE_SAVE_MONEY:	MsgReqStorageSaveMoney(nmg);	break;
	case NET_MSG_GCTRL_STORAGE_DRAW_MONEY:	MsgReqStorageDrawMoney(nmg);	break;


	case NET_MSG_GCTRL_REQ_STORAGE_SPLIT:	MsgReqStorageSplit(nmg);		break;


	case NET_MSG_GCTRL_REQ_MONEY_TO_FIELD:	MsgReqMoneyToField(nmg);		break;
	case NET_MSG_GCTRL_INVEN_GRINDING:		MsgReqInvenGrinding(nmg);		break;
	case NET_MSG_GCTRL_INVEN_RESET_SKST:	MsgReqInvenResetSkSt(nmg);		break;

	case NET_MSG_GCTRL_REGEN_GATE:			MsgReqReGenGate(nmg);			break;
	case NET_MSG_GCTRL_CURE:				MsgReqCure(nmg);				break;
	case NET_MSG_GCTRL_REVIVE:				MsgReqRevive(nmg);				break;
	case NET_MSG_GCTRL_2_FRIEND_FLD:		MsgReqFriendFld(nmg);			break;
	case NET_MSG_GM_MOVE2CHAR_FLD:			MsgReqMove2CharFld(nmg);		break;

	case NET_MSG_GCTRL_GETEXP_RECOVERY:		MsgReqGetExpRecovery(nmg);		break;
	case NET_MSG_GCTRL_RECOVERY:			MsgReqRecovery(nmg);			break;
	case NET_MSG_GCTRL_GETEXP_RECOVERY_NPC:	MsgReqGetExpRecoveryNpc(nmg);	break;
	case NET_MSG_GCTRL_RECOVERY_NPC:		MsgReqRecoveryNpc(nmg);			break;

	/* Ep Card, A.a Dev 7/21/2022 */
	case NET_MSG_GCTRL_INVEN_EP_CARD:		MsgReqEPCard(nmg);				break;

	case NET_MSG_GCTRL_CHARRESET:			MsgReqCharReset(nmg);			break;
	case NET_MSG_GCTRL_INVEN_CHARCARD:		MsgReqCharCard(nmg);			break;


	case NET_MSG_GCTRL_INVEN_STORAGECARD:	MsgReqStorageCard(nmg);			break;
	case NET_MSG_GCTRL_INVEN_INVENLINE:		MsgReqInvenLine(nmg);			break;
	case NET_MSG_GCTRL_INVEN_STORAGEOPEN:	MsgReqInvenStorageOpen(nmg);	break;
	case NET_MSG_GCTRL_INVEN_REMODELOPEN:	MsgReqInvenRemodelOpen(nmg);	break;
	case NET_MSG_GCTRL_INVEN_GARBAGEOPEN:	MsgReqInvenGarbageOpen(nmg);	break;
	case NET_MSG_GCTRL_INVEN_STORAGECLOSE:	MsgReqInvenStorageClose(nmg);	break;
	case NET_MSG_GCTRL_INVEN_PREMIUMSET:	MsgReqInvenPremiumSet(nmg);		break;

	case NET_MSG_GCTRL_INVEN_HAIR_CHANGE:	MsgReqInvenHairChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_FACE_CHANGE:	MsgReqInvenFaceChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_HAIRSTYLE_CHANGE: MsgReqInvenHairStyleChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_HAIRCOLOR_CHANGE: MsgReqInvenHairColorChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_FACESTYLE_CHANGE: MsgReqInvenFaceStyleChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_GENDER_CHANGE:	MsgReqInvenGenderChange(nmg);	break;
	case NET_MSG_GCTRL_INVEN_RENAME:		MsgReqInvenRename(nmg);			break;
	case NET_MSG_GCTRL_INVEN_RENAME_FROM_DB: MsgInvenRename(nmg);			break;

	case NET_MSG_GCTRL_INVEN_VIETNAM_INVENGET: MsgInvenVietnamGet(nmg);		break;

	case NET_MSG_GCTRL_CONFRONT_START2_FLD:	MsgReqConFrontStart(nmg);		break;
	case NET_MSG_GCTRL_CONFRONT_END2_FLD:	MsgReqConFrontEnd(nmg);			break;

	case NET_MSG_GCTRL_NPC_ITEM_TRADE:		MsgReqNpcItemTrade(nmg);		break;

	case NET_MSG_GCTRL_REQ_QUEST_START:		MsgReqNpcQuestStart(nmg);		break;
	case NET_MSG_GCTRL_QUEST_PROG_NPCTALK:	MsgReqNpcQuestTalk(nmg);		break;

	case NET_MSG_GCTRL_QUEST_PROG_GIVEUP:	MsgReqQuestGiveUp(nmg);			break;
	case NET_MSG_GCTRL_QUEST_PROG_READ:		MsgReqQuestReadReset(nmg);		break;
	case NET_MSG_GCTRL_REQ_QUEST_COMPLETE:	MsgReqQuestComplete(nmg);		break;

	case NET_MSG_GCTRL_REQ_GESTURE:			MsgReqGesture ( nmg );			break;

	case NET_MSG_CHAT_LOUDSPEAKER:			MsgLoudSpeaker(nmg);			break;

	case NET_MSG_GCTRL_PMARKET_TITLE:		MsgPMarketTitle(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_REGITEM:		MsgPMarketReqItem(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_DISITEM:		MsgPMarketDisItem(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_OPEN:		MsgPMarketOpen(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_CLOSE:		MsgPMarketClose(nmg);			break;
	case NET_MSG_GCTRL_PMARKET_ITEM_INFO:	MsgPMarketItemInfo(nmg);		break;
	case NET_MSG_GCTRL_PMARKET_BUY:			MsgPMarketBuy(nmg);				break;

	case NET_MSG_GCTRL_CLUB_NEW:			MsgClubNew(nmg);				break;
	case NET_MSG_GCTRL_CLUB_RANK:			MsgClubRank(nmg);				break;
	case NET_MSG_GCTRL_CLUB_NEW_2FLD:		MsgClubNew2FLD(nmg);			break;
	case NET_MSG_GCTRL_CLUB_MEMBER_REQ:		MsgClubMemberReq(nmg);			break;
	case NET_MSG_GCTRL_CLUB_MEMBER_REQ_ANS:	MsgClubMemberAns(nmg);			break;
	case NET_MSG_GCTRL_CLUB_MEMBER_NICK:	MsgClubMemberNick(nmg);			break;

	case NET_MSG_GCTRL_CLUB_CD_CERTIFY:		MsgClubCDCertify(nmg);			break;
	case NET_MSG_GCTRL_CLUB_GETSTORAGE:		MsgReqClubGetStorage(nmg);		break;

	case NET_MSG_GCTRL_CLUB_STORAGE_TO_HOLD:	MsgReqClubStorageToHold(nmg);	break;
	case NET_MSG_GCTRL_CLUB_STORAGE_EX_HOLD:	MsgReqClubStorageExHold(nmg);	break;
	case NET_MSG_GCTRL_CLUB_HOLD_TO_STORAGE:	MsgReqClubHoldToStorage(nmg);	break;
	case NET_MSG_GCTRL_CLUB_STORAGE_SPLIT:		MsgReqClubStorageSplit(nmg);	break;
	case NET_MSG_GCTRL_CLUB_STORAGE_SAVE_MONEY:	MsgReqClubStorageSaveMoney(nmg);break;
	case NET_MSG_GCTRL_CLUB_STORAGE_DRAW_MONEY:	MsgReqClubStorageDrawMoney(nmg);break;

	case NET_MSG_GCTRL_CLUB_INCOME_RENEW:	MsgReqClubInComeReNew(nmg);		break;

	case NET_MSG_REBUILD_RESULT:			MsgReqRebuildResult(nmg);		break;	// ITEMREBUILD_MARK
	case NET_MSG_REBUILD_MOVE_ITEM:			MsgReqRebuildMoveItem(nmg);		break;
		/*dmk14 reform*/
	case NET_MSG_REBUILD_MOVE_ITEMSEALED:	MsgReqRebuildMoveItemSealed(nmg); break;
	case NET_MSG_REBUILD_INPUT_MONEY:		MsgReqRebuildInputMoney(nmg);	break;

	case NET_MSG_GCTRL_GARBAGE_RESULT:		MsgReqGarbageResult(nmg);		break;

	case NET_MSG_SMS_PHONE_NUMBER:			MsgReqPhoneNumber(nmg);			break;
	case NET_MSG_SMS_PHONE_NUMBER_FROM_DB:	MsgPhoneNumber(nmg);			break;
	case NET_MSG_SMS_SEND:					MsgReqSendSMS(nmg);				break;
	case NET_MSG_SMS_SEND_FROM_DB:			MsgSendSMS(nmg);				break;

	case NET_MSG_MGAME_ODDEVEN:				MsgReqMGameOddEvenEvent(nmg);	break; // ?????? - ??

	case NET_MSG_GCTRL_ITEMSHOPOPEN:		MsgItemShopOpen ( nmg );		break;
	
	case NET_MSG_GCTRL_INVEN_ITEM_MIX:		MsgReqItemMix( nmg );			break;

		// PET
		/*dual pet skill, Juver, 2017/12/28 */
	case NET_MSG_PET_GETRIGHTOFITEM_A:		MsgReqGetRightOfItem_A ( nmg );	break;
	case NET_MSG_PET_GETRIGHTOFITEM_B:		MsgReqGetRightOfItem_B ( nmg );	break;
	case NET_MSG_PET_GETRIGHTOFITEM_C:		MsgReqGetRightOfItem_C ( nmg );	break;

	case NET_MSG_PET_REQ_GIVEFOOD:			MsgGiveFood ( nmg );			break;
	case NET_MSG_PET_REQ_GETFULL_FROMDB_FB: MsgGetPetFullFromDB ( nmg );    break;
	case NET_MSG_PET_REQ_PETREVIVEINFO:     MsgPetReviveInfo ( nmg );       break;

		/*dual pet skill, Juver, 2017/12/29 */
	case NET_MSG_PET_REQ_ENABLE_DUAL_SKILL:	MsgEnableDualSkill ( nmg );		break;

	// vehicle
	case NET_MSG_VEHICLE_REQ_SLOT_EX_HOLD:	MsgVehicleSlotExHold ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_HOLD_TO_SLOT:	MsgVehicleHoldToSlot ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_SLOT_TO_HOLD:	MsgVehicleSlotToHold ( nmg );	break;
	case NET_MSG_VEHICLE_REMOVE_SLOTITEM:	MsgVehicleRemoveSlot ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_GIVE_BATTERY:	MsgVehicleGiveBattery ( nmg );	break;
	case NET_MSG_VEHICLE_REQ_GET_BATTERY_FROMDB_FB:	MsgGetVehicleFullFromDB ( nmg );	break;

	/*vehicle booster system, Juver, 2017/08/10 */
	case NET_MSG_VEHICLE_REQ_ENABLE_BOOSTER:	MsgVehicleEnableBooster ( nmg );	break; 
	case NET_MSG_GCTRL_REQ_VEHICLE_BOOSTER:		MsgReqVehicleBooster ( nmg );		break; 

	// vietNam GainType System
	case NET_MSG_VIETNAM_TIME_REQ:				MsgReqVietnamGainType ( nmg );  break;

	case NET_MSG_REQ_ATTEND_REWARD_FLD:			MsgAttendReward( nmg );	break;
	
	case NET_MSG_REQ_GATHERING:					MsgGathering(nmg);	break;
	case NET_MSG_REQ_GATHERING_CANCEL:			MsgGatheringCancel(nmg);			break;

/*11-3-25, ItemShop Ingame  Gift */
	case NET_MSG_GCTRL_RETRIEVE_POINTS_FB:			MsgGetPoints ( nmg ); break;
	case NET_MSG_GCTRL_RETRIEVE_POINTS:				MsgRetrievePoints ( nmg ); break;
	case NET_MSG_GCTRL_BUY_ITEMSHOP_ITEM:			MsgBuyItemShop ( nmg ); break;

	/*itemfood system, Juver, 2017/05/25 */
	case NET_MSG_GCTRL_INVEN_CONSUME_FOOD:		MsgReqConsumeFood( nmg );			break;
	case NET_MSG_GCTRL_INVEN_UNLOCK_FOOD:		MsgReqUnlockFood( nmg );			break;

	/*game stats, Juver, 2017/06/21 */
	case NET_MSG_GCTRL_PING_PACKET:				MsgReplyPing( nmg );			break;

	/*rightclick wear/unwear, Juver, 2017/06/24 */
	case NET_MSG_GCTRL_REQ_INVEN_TO_WEAR:		MsgReqInvenToWear( nmg );		break;
	case NET_MSG_GCTRL_REQ_WEAR_TO_INVEN:		MsgReqWearToInven( nmg );		break;

	/*npc shop, Juver, 2017/07/27 */
	case NET_MSG_GCTRL_NPCSHOP_PURCHASE_MONEY:	ReqNpcShopPurchaseMoney( nmg );		break;

	/*item exchange, Juver, 2017/10/13 */
	case NET_MSG_GCTRL_NPC_ITEM_EXCHANGE_TRADE: ReqNpcItemExchangeTrade( nmg );		break;

	/*product item, Juver, 2017/10/18 */
	case NET_MSG_GCTRL_ITEM_COMPOUND_START:		ReqItemCompoundStart( nmg );		break;
	case NET_MSG_GCTRL_ITEM_COMPOUND_CANCEL:	ReqItemCompoundCancel( nmg );		break;

	/*activity system, Juver, 2017/11/05 */
	case NET_MSG_GCTRL_CHARACTER_BADGE_CHANGE:	ReqCharacterBadgeChange( nmg );		break;

	/*charinfoview , Juver, 2017/11/11 */
	case NET_MSG_GCTRL_REQ_CHARINFO:			MsgReqCharInfo( nmg );				break;

	//case NET_MSG_HP_CHECK:						MsgHPCheck(nmg); break;

	/*bike color , Juver, 2017/11/13 */
	case NET_MSG_VEHICLE_REQ_CHANGE_COLOR:		MsgVehicleChangeColor ( nmg );	break;

	/*rv card, Juver, 2017/11/25 */
	case NET_MSG_GCTRL_INVEN_RANDOM_OPTION_CHANGE:	MsgRandomOptionChange( nmg );	break;

	/*nondrop card, Juver, 2017/11/26 */
	case NET_MSG_GCTRL_INVEN_NONDROP_CARD:		MsgNonDropCard( nmg );	break;

	/*regional chat, Juver, 2017/12/06 */
	case NET_MSG_GCTRL_REGIONAL_CHAT_PAY:		MsgRegionalChatPay( nmg );	break;

	/*change scale card, Juver, 2018/01/04 */
	case NET_MSG_GCTRL_INVEN_SCALE_CHANGE:		MsgChangeScale( nmg );	break;

	/*item color, Juver, 2018/01/10 */
	case NET_MSG_GCTRL_INVEN_ITEMCOLOR_CHANGE:	MsgReqInvenItemColorChange( nmg );	break;

		/*item wrapper, Juver, 2018/01/11 */
	case NET_MSG_GCTRL_INVEN_WRAP:				MsgReqInvenItemWrap( nmg );		break;
	case NET_MSG_GCTRL_INVEN_UNWRAP:			MsgReqInvenItemUnWrap( nmg );	break;

		/*change school card, Juver, 2018/01/12 */
	case NET_MSG_GCTRL_INVEN_CHANGE_SCHOOL:		MsgReqInvenChangeSchool( nmg );	break;

		/* 5-15-23 Change Color Name Card - ufdev */
	case NET_MSG_GCTRL_INVEN_CHANGE_COLOR_NAME:		MsgReqInvenChangeColorName( nmg );	break;

		/* 8-5-23 Change Feed Style - ufdev */
	case NET_MSG_GCTRL_INVEN_CHANGE_FEED_STYLE:		MsgReqInvenChangeFeedStyle( nmg );	break;

		/*equipment lock, Juver, 2018/01/13 */
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_ENABLE:					MsgReqInvenEnableEquipmentLock( nmg );	break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_ENABLE_FROM_DB:			MsgReqInvenEnableEquipmentLockDB(nmg);	break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_INPUT:					MsgReqInvenInputEquipmentLock( nmg );	break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_INPUT_FROM_DB:			MsgReqInvenInputEquipmentLockDB(nmg);	break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER:				MsgReqInvenRecoverEquipmentLock(nmg);	break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_FROM_DB:		MsgReqInvenRecoverEquipmentLockDB(nmg);	break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE:			MsgReqInvenRecoverEquipmentLockChange(nmg);		break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE_FROM_DB:	MsgReqInvenRecoverEquipmentLockChangeDB(nmg);	break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE:			MsgReqInvenRecoverEquipmentLockDelete(nmg);		break;
	case NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE_FROM_DB:	MsgReqInvenRecoverEquipmentLockDeleteDB(nmg);	break;

		

		/*item transfer card, Juver, 2018/01/18 */
	case NET_MSG_GCTRL_INVEN_ITEM_TRANSFER:		MsgReqInvenItemTransfer( nmg );	break;

		/* car, cart color, Juver, 2018/02/14 */
	case NET_MSG_VEHICLE_REQ_CHANGE_CAR_COLOR:	MsgCarChangeColor ( nmg );	break;

		/* booster all vehicle, Juver, 2018/02/14 */
	case NET_MSG_ALLVEHICLE_REQ_ENABLE_BOOSTER:	MsgAllVehicleEnableBooster ( nmg );	break;

		/*dmk14 topup generator*/
	case NET_MSG_GCTRL_GEN_TOPUP_PIN:		MsgGenTopup(nmg);				break;
	case NET_MSG_GCTRL_VIEW_TOPUP:			MsgViewTopup(nmg);				break;

		/*9-7-23, total gold - ufdev */
	case NET_MSG_GCTRL_VIEW_TOTALGOLD:		MsgViewTotalGold(nmg);			break;	

	case NET_MSG_GCTRL_HS_CALLBACK:		hs_client_callback( nmg );	break;
	case NET_MSG_GCTRL_HS_HEARTBEAT:	hs_client_hearbeat( nmg );	break;

		/*dmk14 remove active buff selection*/
	case NET_MSG_GCTRL_REQ_DISABLESKILLEFF: MsgReqDisableSkillEff(nmg);		break;
	case NET_MSG_GCTRL_REQ_DISABLEITEMFACT: MsgReqDisableItemFact(nmg);		break;

		/* 8-7-23 MMR System - ufdev */
	case NET_MSG_GCTRL_CHARACTER_MMR_BADGE:	ReqCharacterMMRBadge( nmg );		break;
	/* Buff Card - Jxyyy */
	case NET_MSG_GCTRL_SELFBUFF_BA_ONLY:		MsgReqSelfBuffBAOnly(nmg);				break;
	case NET_MSG_GCTRL_SELFBUFF_FULL:			MsgReqSelfBuffFull(nmg);				break;
	case NET_MSG_GCTRL_SELFBUFF_FULL_NO_BA:		MsgReqSelfBuffFullNoBA(nmg);			break;

	/* Boss View ufdev */
	case NET_MSG_GCTRL_BOSS_DETAIL_REQ:				MsgBossDetailsReq ( nmg ); break;
	case NET_MSG_GCTRL_BOSS_DETAIL_DROP_REQ:		MsgBossDetailsDropReq ( nmg ); break;

	/*ufdev gm camera*/
	case NET_MSG_GM_CAMERA_ONOFF:
	{
		if ( UserPrivilegeRank(m_dwUserLvl) >= USER_GM4 )
		{
			m_bGMCamera = !m_bGMCamera;
			/*ufdev gm camera*/ UpdateViewAround ();
		}
	}
	break;

	default:
		{
			/*ufdev anti wpe 15-06-69*/
			if ( IsSpam() && UserPrivilegeRank(m_dwUserLvl) < USER_GM3 ) return E_FAIL;
			DEBUGMSG_WRITE(_T("[WARNING] GLCharMsg::MsgProcess illigal message (%d)"),
				nmg->nType );
			if ( UserPrivilegeRank(m_dwUserLvl) < USER_GM3 )
				SetSpam();
			return E_FAIL;
		}
		break;
	}

	return S_OK;
}

/* Boss View ufdev */
HRESULT GLChar::MsgBossDetailsReq( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )					return E_FAIL;

	GLMSG::SNETPC_BOSS_DETAILS_REQ* pNetMsg = (GLMSG::SNETPC_BOSS_DETAILS_REQ*) nmg;

	GLMSG::SNETPC_BOSS_DETAILS_FB pNetMsgFB;
	
	
	GLMapList::FIELDMAP MapsList = GLGaeaServer::GetInstance().GetMapList();
	GLMapList::FIELDMAP_ITER iter = MapsList.find ( pNetMsg->sMapID.dwID );
	if ( iter==MapsList.end() ) return FALSE;	

	const SMAPNODE *pMapNode = &(*iter).second;

	if( !pMapNode->bBossMap ) return FALSE;

	GLLandMan* pland = GLGaeaServer::GetInstance().GetByMapID ( pMapNode->sNativeID );
	if ( !pland )	return E_FAIL;
	
	
	MOBSCHEDULELIST * GLMobSchList =  pland->GetMobSchMan()->GetMobSchList();
	SGLNODE<GLMobSchedule*>* pCur = GLMobSchList->m_pHead;

	while ( pCur )
	{
		GLMobSchedule* pMobSch = pCur->Data;

		SCROWDATA* pcrow_data = GLCrowDataMan::GetInstance().GetCrowData( pMobSch->m_CrowID );

		if ( pcrow_data )
		{
			if ( pcrow_data->m_sAction.m_dwActFlag&EMCROWACT_BOSS )
			{
				if ( pMobSch->m_bALive || pMobSch->m_fTimer > 0.0f )
				{
					if ( pMobSch->m_fReGenTime != pMobSch->m_fTimer ) //dead timer not moving
					{
						pNetMsgFB.bIsAlive = pMobSch->m_bALive;
						pNetMsgFB.fTimer = pMobSch->m_fTimer;
						pNetMsgFB.sMobID = pMobSch->m_CrowID;

						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &pNetMsgFB);
					}
				}
			}
		}

		pCur = pCur->pNext;
	}

	return S_OK;
}

HRESULT GLChar::MsgBossDetailsDropReq( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )					return E_FAIL;

	GLMSG::SNETPC_BOSS_DETAILS_DROP_REQ* pNetMsg = (GLMSG::SNETPC_BOSS_DETAILS_DROP_REQ*) nmg;

	SCROWDATA* pcrow_data = GLCrowDataMan::GetInstance().GetCrowData( pNetMsg->sMobID );
	if ( !pcrow_data )
	{
		GLMSG::SNETPC_BOSS_DETAILS_DROP_FB NetMsgFB;
		NetMsgFB.sMobID = pNetMsg->sMobID;
		NetMsgFB.wDropCount = 0;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFB );
		return S_OK;
	}

	pcrow_data->EnsureMobDropSpecMap();

	std::map<DWORD, SNATIVEID> mapReward;

	MOB_DROP_SPECID_MAP_ITER iter_MDSID = pcrow_data->m_mapMobDropSpecID.begin();
	MOB_DROP_SPECID_MAP_ITER iter_MDSID_end = pcrow_data->m_mapMobDropSpecID.end();

	for ( ; iter_MDSID != iter_MDSID_end; ++iter_MDSID )
	{
		ITEMDBDROP_RANGE sRANGE = GLItemMan::GetInstance().m_mapItemDBDropKey.equal_range( iter_MDSID->second );

		ITEMDBDROP_KEYMAP_ITER iter_RANGE = sRANGE.first;
		ITEMDBDROP_KEYMAP_ITER iter_RANGE_end = sRANGE.second;

		for ( ; iter_RANGE != iter_RANGE_end; ++iter_RANGE )
		{
			SITEM* pItem = GLItemMan::GetInstance().GetItem( iter_RANGE->second.sItemID );
			if ( !pItem )						continue;

			if ( mapReward.find( pItem->sBasicOp.sNativeID.dwID ) != mapReward.end() )	continue;

			mapReward.insert( std::make_pair( pItem->sBasicOp.sNativeID.dwID, pItem->sBasicOp.sNativeID ) );
		}
	}

	GLMSG::SNETPC_BOSS_DETAILS_DROP_FB NetMsgFB;
	NetMsgFB.sMobID = pNetMsg->sMobID;

	WORD wCount = 0;
	for ( std::map<DWORD, SNATIVEID>::iterator it = mapReward.begin(); it != mapReward.end(); ++it )
	{
		if ( wCount >= GLMSG::SNETPC_BOSS_DETAILS_DROP_FB::MAX_DROPS )
			break;
		NetMsgFB.sDropItems[wCount++] = it->second;
	}
	NetMsgFB.wDropCount = wCount;

	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFB );

	return S_OK;
}

/*ufdev afk zone*/
// Persistent per-account quota. Positive reserve result is a claim ID.
int GLChar::CheckAFKDailyQuota(bool bReserve)
{
	DWORD limit=GLAFKData::GetInstance().m_dwMaxRoundsPerDay;
	if (!limit) return 1;
	GLDBMan* db=GLGaeaServer::GetInstance().GetDBMan();
	int result=db ? db->AFKDailyQuota(bReserve ? 1 : 0,GetUserID(),m_dwCharID,limit,0) : -1;
	if (result>0 && (bReserve || (DWORD)(result-1)<limit))
	{
		if (!bReserve)
		{
			CString text;
			text.Format("\x41\x46\x4B\x20\xBA\xD1\xAD\xAA\xD5\xB9\xD5\xE9\xC3\xD1\xBA\xE1\xC5\xE9\xC7\x20\x25\x64\x2F\x25\x75\x20\xC3\xCD\xBA\xC7\xD1\xB9\xB9\xD5\xE9",result-1,limit);
			GLMSG::SNET_SERVER_GENERALCHAT msg;
			msg.SETTEXT(text.GetString()); msg.bNotify=true; msg.iColor=5;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&msg);
		}
		return result;
	}
	m_bIsAFK=false;
	m_fAFKTimer=0.0f;
	GLMSG::SNETPC_REQ_CANCEL_AFK_F2C cancel;
	cancel.emFB=EMREQ_CANCEL_AFK_F2C_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&cancel);
	GLMSG::SNET_SERVER_GENERALCHAT msg;
	msg.bNotify=true; msg.iColor=5;
	if (result>=0 && (bReserve || result>0))
		msg.SETTEXT("\xBA\xD1\xAD\xAA\xD5\xB9\xD5\xE9\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5\x20\x41\x46\x4B\x20\xA4\xC3\xBA\xE2\xA4\xC7\xB5\xD2\xC7\xD1\xB9\xB9\xD5\xE9\xE1\xC5\xE9\xC7\x20\xE0\xC3\xD4\xE8\xC1\xC3\xD1\xBA\xE3\xCB\xC1\xE8\xE4\xB4\xE9\xCB\xC5\xD1\xA7\xE0\xB7\xD5\xE8\xC2\xA7\xA4\xD7\xB9");
	else
		msg.SETTEXT("\xB5\xC3\xC7\xA8\xCA\xCD\xBA\xE2\xA4\xC7\xB5\xD2\x20\x41\x46\x4B\x20\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\xA1\xC3\xD8\xB3\xD2\xC5\xCD\xA7\xE3\xCB\xC1\xE8\xC0\xD2\xC2\xCB\xC5\xD1\xA7");
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&msg);
	CDebugSet::ToFileWithTime("_afk_daily_quota.txt","AFK quota stop user:%u char:%u mode:%d result:%d limit:%u",GetUserID(),m_dwCharID,bReserve?1:0,result,limit);
	return 0;
}

void GLChar::RefundAFKDailyQuota(int nClaim)
{
	DWORD limit=GLAFKData::GetInstance().m_dwMaxRoundsPerDay;
	if (!limit || nClaim<=0) return;
	GLDBMan* db=GLGaeaServer::GetInstance().GetDBMan();
	int result=db ? db->AFKDailyQuota(2,GetUserID(),m_dwCharID,limit,nClaim) : -1;
	CDebugSet::ToFileWithTime("_afk_daily_quota.txt","AFK refund user:%u char:%u claim:%d result:%d",GetUserID(),m_dwCharID,nClaim,result);
}
HRESULT GLChar::MsgReqStartAFK( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_START_AFK_C2F* pNetMsg = ( GLMSG::SNETPC_REQ_START_AFK_C2F* ) nmg;
	GLMSG::SNETPC_REQ_START_AFK_F2C NetMsgFB;

	// Admin-controlled server AI uses AFK as a status only; never grant AFK rewards.
	if ( m_bServerAI )
	{
		if ( m_bIsAFK ) return E_FAIL;
		m_bIsAFK = true;
		m_fAFKTimer = 0.0f;
		NetMsgFB.emFB = EMREQ_START_AFK_F2C_SUCCESS;
		NetMsgFB.fTimer = 0.0f;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_OK;
	}

	if ( !m_bAFKZone )
	{
		NetMsgFB.emFB = EMREQ_START_AFK_F2C_NOT_ZONE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_bIsAFK )
	{
		NetMsgFB.emFB = EMREQ_START_AFK_F2C_AFK_ALREADY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SAFK_REWARD* pReward = GLAFKData::GetInstance().GetAFKReward(m_dwAFKValue);
	if (!pReward)
	{
		NetMsgFB.emFB = EMREQ_START_AFK_F2C_NOT_SAME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if (pReward->bMarket && !m_sPMarket.IsOpen())
	{
		NetMsgFB.emFB = EMREQ_START_AFK_F2C_NOT_VEND;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_llContributionPoint < (LONGLONG)pReward->dwReqContribution )
	{
		NetMsgFB.emFB = EMREQ_START_AFK_F2C_NOT_CONTRIB;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if (m_wLevel < pReward->dwMinLevel || m_wLevel > pReward->dwMaxLevel)
	{
		NetMsgFB.emFB = EMREQ_START_AFK_F2C_NOT_LEVEL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
		return E_FAIL;
	}

	if (!m_bServerAI && !CheckAFKDailyQuota(false)) return E_FAIL;
	m_bIsAFK = true;
	m_fAFKTimer = pReward->fTime;
	CDebugSet::ToFileWithTime("_offline_player_reward.txt",
		"AFK start user:%u char:%u zone:%u reward:%u,%u seconds:%.1f",
		GetUserID(),m_dwCharID,m_dwAFKValue,pReward->sRewardID.wMainID,
		pReward->sRewardID.wSubID,pReward->fTime);

	NetMsgFB.emFB = EMREQ_START_AFK_F2C_SUCCESS;
	NetMsgFB.fTimer = pReward->fTime;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
	return S_OK;
}

/*ufdev afk zone*/
void GLChar::IsAFK(bool* roundSucceeded)
{
	if (roundSucceeded) *roundSucceeded=false;
	GLMSG::SNETPC_REQ_START_AFK_REWARD_F2C NetMsgFB;

	if ( !m_bAFKZone )
	{
		NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_NOT_ZONE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return;
	}

	if ( !m_bIsAFK )
	{
		NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_NOT_AFK;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return;
	}

	SAFK_REWARD* pReward = GLAFKData::GetInstance().GetAFKReward(m_dwAFKValue);
	if (!pReward)
	{
		NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_FAILED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
		return;
	}

	if (pReward->bMarket && !m_sPMarket.IsOpen())
	{
		NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_NOT_VEND;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
		return;
	}
	if (m_llContributionPoint < (LONGLONG)pReward->dwReqContribution)
	{
		NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_NOT_CONTRIB;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
		return;
	}
	if (m_wLevel < pReward->dwMinLevel || m_wLevel > pReward->dwMaxLevel)
	{
		NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_NOT_LEVEL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
		return;
	}

	SNATIVEID sRewardID = pReward->sRewardID;
	BOOL bGuildBonusUsed = FALSE;

	SAFK_GUILD_BONUS* pGuildBonus = GLAFKData::GetInstance().GetAFKGuildBonus(m_dwAFKValue);
	if (pGuildBonus && pGuildBonus->dwNeedGuildCount > 0 && m_dwGuild != CLUB_NULL)
	{
		DWORD dwGuildCountInZone = 0;
		GLCLUB* pClub = GLGaeaServer::GetInstance().GetClubMan().GetClub(m_dwGuild);
		if (pClub)
		{
			CLUBMEMBERS_ITER it = pClub->m_mapMembers.begin();
			CLUBMEMBERS_ITER itEnd = pClub->m_mapMembers.end();
			for (; it != itEnd; ++it)
			{
				PGLCHAR pMember = GLGaeaServer::GetInstance().GetCharID((*it).second.dwID);
				if (!pMember) continue;
				if (pMember->m_dwGuild != m_dwGuild) continue;
				if (!pMember->m_bAFKZone) continue;
				if (pMember->m_dwAFKValue != m_dwAFKValue) continue;
				if (pMember->m_sMapID.wMainID != m_sMapID.wMainID || pMember->m_sMapID.wSubID != m_sMapID.wSubID) continue;

				++dwGuildCountInZone;
			}
		}

		if (dwGuildCountInZone >= pGuildBonus->dwNeedGuildCount)
		{
			sRewardID = pGuildBonus->sBonusRewardID;
			bGuildBonusUsed = TRUE;
		}
	}

	SITEM* pItemReward = GLItemMan::GetInstance().GetItem(sRewardID);
	if (!pItemReward)
	{
		NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_FAILED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
		return;
	}

	WORD winvensizex = pItemReward->sBasicOp.wInvenSizeX;
	WORD winvensizey = pItemReward->sBasicOp.wInvenSizeY;
	BOOL bITEM_SPACE = FALSE;

	if (pItemReward->ISPILE())
	{
		WORD wPILENUM = pItemReward->sDrugOp.wPileNum;
		SNATIVEID sNID = pItemReward->sBasicOp.sNativeID;
		WORD wREQINSRTNUM = 1 * pItemReward->GETAPPLYNUM();

		bITEM_SPACE = m_cInventory.ValidPileInsrt(wREQINSRTNUM, sNID, wPILENUM, winvensizex, winvensizey);

		if (!bITEM_SPACE)
		{
			NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_FAILED;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
			return;
		}

		int nDailyClaim=CheckAFKDailyQuota(true);
		if (!nDailyClaim) return;

		SITEMCUSTOM snew_item(sNID);
		snew_item.cGenType = EMGEN_SHOP;
		snew_item.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
		snew_item.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
		snew_item.wTurnNum = wREQINSRTNUM;
		snew_item.tBORNTIME = CTime::GetCurrentTime().GetTime();

		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem(snew_item.sNativeID);
		if (pitem_data_check && pitem_data_check->sBasicOp.bItemColor)
		{
			snew_item.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			snew_item.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}

		DWORD dwBeforeReward=m_cInventory.CountTurnItem(sNID);
		if (!InsertPileItem(snew_item, wREQINSRTNUM))
		{
			// InsertPileItem may have partially inserted before returning false.
			// Retain the claim rather than permit duplicate rewards; log for review.
			if (m_cInventory.CountTurnItem(sNID)==dwBeforeReward) RefundAFKDailyQuota(nDailyClaim);
			CDebugSet::ToFileWithTime("_afk_daily_quota.txt","AFK partial insertion user:%u char:%u claim:%d",GetUserID(),m_dwCharID,nDailyClaim);
			m_bIsAFK=false; m_fAFKTimer=0.0f;
			GLMSG::SNETPC_REQ_CANCEL_AFK_F2C cancel;
			cancel.emFB=EMREQ_CANCEL_AFK_F2C_SUCCESS;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&cancel);
			return;
		}

	}
	else
	{
		WORD wInsertPosX = 0, wInsertPosY = 0;
		bITEM_SPACE = m_cInventory.FindInsrtable(winvensizex, winvensizey, wInsertPosX, wInsertPosY);

		if (!bITEM_SPACE)
		{
			NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_FAILED;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgFB);
			return;
		}

		int nDailyClaim=CheckAFKDailyQuota(true);
		if (!nDailyClaim) return;

		SITEMCUSTOM snew_item(pItemReward->sBasicOp.sNativeID);
		snew_item.tBORNTIME = CTime::GetCurrentTime().GetTime();
		snew_item.wTurnNum = 1;
		snew_item.cGenType = (BYTE)EMGEN_SHOP;
		snew_item.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
		snew_item.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
		snew_item.lnGenNum = GLITEMLMT::GetInstance().RegItemGen(pItemReward->sBasicOp.sNativeID, (EMITEMGEN)snew_item.cGenType);

		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem(snew_item.sNativeID);
		if (pitem_data_check && pitem_data_check->sBasicOp.bItemColor)
		{
			snew_item.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			snew_item.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}

		BOOL bOK = m_cInventory.InsertItem(snew_item, wInsertPosX, wInsertPosY);
		if (!bOK) { RefundAFKDailyQuota(nDailyClaim); return; }

		GLITEMLMT::GetInstance().ReqItemRoute(snew_item, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, snew_item.wTurnNum);

		GLMSG::SNETPC_INVEN_INSERT NetMsgInven;
		NetMsgInven.Data = *m_cInventory.GetItem(wInsertPosX, wInsertPosY);
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &NetMsgInven);
	}

	m_bIsAFK = false;
	m_fAFKTimer = 0.0f;

	NetMsgFB.emFB = EMREQ_START_AFK_REWARD_F2C_SUCCESS;
	if (roundSucceeded) *roundSucceeded=true;
	NetMsgFB.sRewardID = sRewardID;
	NetMsgFB.bGuildBonus = (BYTE)(bGuildBonusUsed ? 1 : 0);
	CDebugSet::ToFileWithTime("_offline_player_reward.txt",
		"AFK reward success user:%u char:%u zone:%u reward:%u,%u guild:%u",
		GetUserID(),m_dwCharID,m_dwAFKValue,sRewardID.wMainID,sRewardID.wSubID,
		(DWORD)(bGuildBonusUsed ? 1 : 0));
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
}

HRESULT GLChar::MsgReqCancelAFK( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_CANCEL_AFK_C2F* pNetMsg = ( GLMSG::SNETPC_REQ_CANCEL_AFK_C2F* ) nmg;
	GLMSG::SNETPC_REQ_CANCEL_AFK_F2C NetMsgFB;

	if ( !m_bIsAFK )
	{
		NetMsgFB.emFB = EMREQ_CANCEL_AFK_F2C_NOT_AFK;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	m_bIsAFK = false;
	m_fAFKTimer = 0.0f;
	m_dwAFKValue = 0;

	NetMsgFB.emFB = EMREQ_CANCEL_AFK_F2C_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
	return S_OK;
}

/*hackshield implementation, Juver, 2018/06/21 */
void GLChar::hs_client_callback( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_HS_CALLBACK *pnetmsg = (GLMSG::SNETPC_HS_CALLBACK *) nmg;

	CDebugSet::ToFileWithTime( "hsdetected.txt", "char %s detected:%x  %s %s", m_szName, pnetmsg->type, pnetmsg->info, pnetmsg->file );

	GLMSG::SNETPC_HS_CLOSE_CLIENT netmsg;
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &netmsg);
}

/*hackshield implementation, Juver, 2018/06/21 */
void GLChar::hs_client_hearbeat( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_HS_HEARTBEAT *pnetmsg = (GLMSG::SNETPC_HS_HEARTBEAT *) nmg;

	if ( pnetmsg->hs_sdk_version != 1462346344 )
	{
		CDebugSet::ToFileWithTime( "hsheartbeat.txt", "char %s heartbeat incorrect rc:%u ex:%u", m_szName, pnetmsg->hs_sdk_version, 1462346344 );
		return;
	}

	hs_heartbeat_timer = 0.0f;
	hs_disconnect_num = 0;
	hs_heartbeat_num ++;
}

/* 8-7-23 MMR System - ufdev */
HRESULT GLChar::ReqCharacterMMRBadge( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CHARACTER_MMR_BADGE* pnet_msg_client = (GLMSG::SNETPC_CHARACTER_MMR_BADGE*)nmg;

	ShowMMRBadge ( pnet_msg_client->bMMRBadge );

	GLMSG::SNETPC_CHARACTER_MMR_BADGE_FB NetMsg;
	NetMsg.bMMRBadge = pnet_msg_client->bMMRBadge;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	GLMSG::SNETPC_CHARACTER_MMR_BADGE_BRD net_msg_client_brd;
	net_msg_client_brd.dwGaeaID = m_dwGaeaID;
	net_msg_client_brd.bMMRBadge = m_bMMRBadge;
	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&net_msg_client_brd) );

	return S_OK;
}

/*dmk14 add stats*/
inline HRESULT GLChar::MsgReqStatsUpCmd ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STATSUPCMD *pNetMsg = (GLMSG::SNETPC_REQ_STATSUPCMD *) nmg;
	if ( m_wStatsPoint < pNetMsg->dwValue )	return S_FALSE;

	STATSUP_CMD(pNetMsg->emStats,pNetMsg->dwValue);

	GLMSG::SNETPC_REQ_STATSUPCMD_FB NetMsg;
	NetMsg.emStats = pNetMsg->emStats;
	NetMsg.dwValue = pNetMsg->dwValue;
	NetMsg.wStatsPoint = m_wStatsPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	MsgSendUpdateState();

	return S_OK;
}

// LG-7 AutoSystem
#include "NameAppearanceServer.inl"
#include "GLBotSystem/GLBotSystem.h"
void GLChar::UpdateBotStatus( bool bUsingBot )
{
	if ( m_bUsingBot && !bUsingBot )
		FlushBotTimeUsage();
    m_bUsingBot = bUsingBot;
    UpdateNameStatus();
}

int GLChar::QueryBotTime()
{
	GLDBMan* pDB = GLGaeaServer::GetInstance().GetDBMan();
	if ( !pDB ) return -1;
	return pDB->BotAccountTime( 0, GetUserID(), 0, BOT_DAILY_FREE_SECONDS );
}

int GLChar::QueryPremiumBotTime()
{
	GLDBMan* pDB = GLGaeaServer::GetInstance().GetDBMan();
	const int remaining = pDB ? pDB->BotAccountTime( 3, GetUserID(), 0, BOT_DAILY_FREE_SECONDS ) : -1;
	m_dwPremiumBotTimeRemaining = remaining > 0 ? (DWORD)remaining : 0;
	m_dwPremiumBotExpiresAt = (DWORD)time(NULL) + m_dwPremiumBotTimeRemaining;
	return remaining;
}

bool GLChar::ConsumeBotTime( DWORD dwSeconds )
{
	if ( !dwSeconds ) return true;
	int offlineRemaining=-1;
	if (OfflinePlayer::HumanDebitUsage(*this,dwSeconds,offlineRemaining))
	{
		if (offlineRemaining<0) return false;
		m_dwBotTimeRemaining=DWORD(offlineRemaining);
		return true;
	}
	GLDBMan* pDB = GLGaeaServer::GetInstance().GetDBMan();
	if ( !pDB ) return false;
	int nRemain = pDB->BotAccountTime( 1, GetUserID(), dwSeconds, BOT_DAILY_FREE_SECONDS );
	if ( nRemain < 0 ) return false;
	m_dwBotTimeRemaining = (DWORD)nRemain;
	return true;
}

void GLChar::FlushBotTimeUsage()
{
	if ( !m_dwBotTimePending ) return;
	const DWORD dwPending = m_dwBotTimePending;
	if ( ConsumeBotTime( dwPending ) )
		m_dwBotTimePending = 0;
	else
	{
		if (!OfflinePlayer::ManagedHuman(*this)) m_dwBotTimePending = 0;
		m_dwBotTimeRemaining = 0;
	}
}

void GLChar::SendBotTime( int nReq, BOOL bAllowed )
{
	GLMSG::SNETPC_REQ_AUTOSYSTEM_FB NetMsg;
	NetMsg.emTYPE = AUTOSYSTEM_TYPE_SKILL;
	NetMsg.emREQ = (EMREQ)nReq;
	NetMsg.bBotAllowed = bAllowed;
	NetMsg.dwBotTimeRemaining = m_dwBotTimeRemaining;
	const DWORD now = (DWORD)time(NULL);
	m_dwPremiumBotTimeRemaining = m_dwPremiumBotExpiresAt > now ? m_dwPremiumBotExpiresAt - now : 0;
	NetMsg.dwPremiumBotTimeRemaining = m_dwPremiumBotTimeRemaining;
	NetMsg.bPremiumBot = m_bUsingPremiumBot ? TRUE : FALSE;
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );
}

void GLChar::UpdateBotTime( float fElapsedTime )
{
	if ( !m_bUsingBot ) return;
	if ( m_bUsingPremiumBot )
	{
		const DWORD now = (DWORD)time(NULL);
		m_dwPremiumBotTimeRemaining = m_dwPremiumBotExpiresAt > now ? m_dwPremiumBotExpiresAt - now : 0;
		m_fBotTimeSync += fElapsedTime;
		if ( m_fBotTimeSync >= (float)BOT_TIME_SAVE_INTERVAL )
		{
			m_fBotTimeSync = 0.0f;
			QueryPremiumBotTime(); // Refresh shared-account extensions and fail closed on DB errors.
			if ( m_dwPremiumBotTimeRemaining ) SendBotTime( EMREQ_BOT_TIME_SYNC, TRUE );
		}
		if ( !m_dwPremiumBotTimeRemaining )
		{
			UpdateBotStatus( false );
			SendBotTime( EMREQ_BOT_TIME_SYNC, FALSE );
		}
		return; // Premium modes never consume the separate normal bot budget.
	}

	m_fBotTimeSecond += fElapsedTime;
	m_fBotTimeSync += fElapsedTime;
	while ( m_fBotTimeSecond >= 1.0f && m_dwBotTimeRemaining > 0 )
	{
		m_fBotTimeSecond -= 1.0f;
		--m_dwBotTimeRemaining;
		++m_dwBotTimePending;
	}

	if ( m_dwBotTimePending >= BOT_TIME_SAVE_INTERVAL || m_dwBotTimeRemaining == 0 )
	{
		FlushBotTimeUsage();
		if ( m_dwBotTimeRemaining == 0 )
		{
			UpdateBotStatus( false );
			SendBotTime( EMREQ_BOT_TIME_SYNC, FALSE );
			return;
		}
	}

	if ( m_fBotTimeSync >= (float)BOT_TIME_SAVE_INTERVAL )
	{
		m_fBotTimeSync = 0.0f;
		SendBotTime( EMREQ_BOT_TIME_SYNC, TRUE );
	}
}

HRESULT GLChar::MsgReqAutoSystem(NET_MSG_GENERIC* nmg)
{
	if ( !nmg || nmg->dwSize != sizeof(GLMSG::SNETPC_REQ_AUTOSYSTEM) ) return E_FAIL;
	GLMSG::SNETPC_REQ_AUTOSYSTEM* NetMsg = (GLMSG::SNETPC_REQ_AUTOSYSTEM*) nmg;

	if ( NetMsg->emTYPE == AUTOSYSTEM_TYPE_SKILL && NetMsg->emREQ == EMREQ_BOT_TIME_QUERY )
	{
		FlushBotTimeUsage();
		int nRemain = QueryBotTime();
		if ( nRemain < 0 )
		{
			CDebugSet::ToFileWithTime( "_bot_time.txt",
				"Query failed user:%u freeLimit:%u", GetUserID(), (DWORD)BOT_DAILY_FREE_SECONDS );
		}
		m_dwBotTimeRemaining = nRemain > 0 ? (DWORD)nRemain : 0;
		QueryPremiumBotTime();
		SendBotTime( EMREQ_BOT_TIME_QUERY, nRemain >= 0 ? TRUE : FALSE );
		return S_OK;
	}

	if ( NetMsg->emTYPE == AUTOSYSTEM_TYPE_SKILL &&
		(NetMsg->emREQ == EMREQ_BOT_TIME_CARD || NetMsg->emREQ == EMREQ_BOT_PREMIUM_CARD) )
	{
		const bool premium = NetMsg->emREQ == EMREQ_BOT_PREMIUM_CARD;
		SINVENITEM* pInvenItem = m_cInventory.FindPosItem( NetMsg->wPosX, NetMsg->wPosY );
		SITEM* pItem = pInvenItem ? GLItemMan::GetInstance().GetItem( pInvenItem->sItemCustom.sNativeID ) : NULL;
		if ( !pInvenItem || !pItem ||
			pItem->sBasicOp.emItemType != (premium ? ITEM_BOT_PREMIUM_CARD : ITEM_BOT_CARD) ||
			!BOTCARD::HasUsableCount(pInvenItem->sItemCustom.wTurnNum,pItem->sDrugOp.wPileNum) ||
			IsCoolTime(pInvenItem->sItemCustom.sNativeID) )
		{
			CDebugSet::ToFileWithTime("_bot_card.txt","Invalid card user:%u req:%d pos:%u,%u type:%d instance:%d count:%u",
				GetUserID(),NetMsg->emREQ,NetMsg->wPosX,NetMsg->wPosY,
				pItem ? (int)pItem->sBasicOp.emItemType : -1,pItem ? (int)pItem->sDrugOp.bInstance : 0,
				pInvenItem ? (unsigned int)pInvenItem->sItemCustom.wTurnNum : 0);
			SendBotTime( EMREQ_BOT_CARD_INVALID, FALSE );
			return E_FAIL;
		}

		FlushBotTimeUsage();
		DWORD dwMinutes = BOTCARD::Minutes(premium,pItem->sDrugOp.wCureVolume,BOT_CARD_DEFAULT_MINUTES);
		GLDBMan* pDB = GLGaeaServer::GetInstance().GetDBMan();
		int nRemain = pDB ? pDB->BotAccountTime( premium ? 4 : 2, GetUserID(), dwMinutes * 60, BOT_DAILY_FREE_SECONDS ) : -1;
		if ( nRemain < 0 )
		{
			CDebugSet::ToFileWithTime("_bot_card.txt","Time grant failed user:%u req:%d minutes:%u result:%d",
				GetUserID(),NetMsg->emREQ,dwMinutes,nRemain);
			SendBotTime( EMREQ_BOT_CARD_DATABASE_ERROR, FALSE );
			return E_FAIL; // Never consume the card when its time could not be saved.
		}
		if ( !DoDrugInvenItem( pInvenItem->wPosX, pInvenItem->wPosY ) )
		{
			CDebugSet::ToFileWithTime("_bot_card.txt","Card consume failed after grant user:%u req:%d minutes:%u remaining:%d",
				GetUserID(),NetMsg->emREQ,dwMinutes,nRemain);
			SendBotTime( EMREQ_BOT_CARD_CONSUME_ERROR, FALSE );
			return E_FAIL;
		}

		if ( premium )
		{
			m_dwPremiumBotTimeRemaining = (DWORD)nRemain;
			m_dwPremiumBotExpiresAt = (DWORD)time(NULL) + (DWORD)nRemain;
		}
		else
		{
			m_dwBotTimeRemaining = (DWORD)nRemain;
			QueryPremiumBotTime();
		}
		SendBotTime( NetMsg->emREQ, TRUE );
		return S_OK;
	}

	/*ufdev new bot system2026 - server-authoritative start/stop and (BOT) tag */
	if ( NetMsg->emTYPE == AUTOSYSTEM_TYPE_SKILL && NetMsg->emREQ == EMREQ_BOT_STATUS_UPDATE )
	{
		if ( NetMsg->bPotionActive )
		{
			FlushBotTimeUsage();
			int nRemain = QueryBotTime();
			m_dwBotTimeRemaining = nRemain > 0 ? (DWORD)nRemain : 0;
			QueryPremiumBotTime();
			m_bUsingPremiumBot = NetMsg->bPremiumBot != FALSE;
			if ( BOTPREMIUM::Allowed(m_bUsingPremiumBot,m_dwBotTimeRemaining,m_dwPremiumBotTimeRemaining) )
			{
				m_dwBotTimePending = 0;
				m_fBotTimeSecond = 0.0f;
				m_fBotTimeSync = 0.0f;
				UpdateBotStatus( true );
				SendBotTime( EMREQ_BOT_STATUS_UPDATE, TRUE );
			}
			else
			{
				UpdateBotStatus( false );
				SendBotTime( EMREQ_BOT_STATUS_UPDATE, FALSE );
			}
		}
		else
		{
			UpdateBotStatus( false );
			m_bUsingPremiumBot = false;
			SendBotTime( EMREQ_BOT_STATUS_UPDATE, TRUE );
		}
		return S_OK;
	}

	/*dmk14 add control LG-7 System*/
	if( !RANPARAM::bAutoSystem )	return S_OK;

	switch (NetMsg->emTYPE)
	{
	case AUTOSYSTEM_TYPE_POTION:
	{
		if (NetMsg->emREQ == EMREQ_POTION_DELAY && UserPrivilegeRank(m_dwUserLvl) >= USER_GM3)
		{
			GLGaeaServer::GetInstance().SetAutoPotionDelay(NetMsg->fAutoPotDelay);

			GLMSG::SNETPC_REQ_AUTOSYSTEM_FB netMsgFB;
			netMsgFB.emTYPE			= AUTOSYSTEM_TYPE_POTION;
			netMsgFB.emREQ			= EMREQ_POTION_DELAY;
			netMsgFB.fAutoPotDelay	= GLGaeaServer::GetInstance().GetAutoPotionDelay();
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &netMsgFB);

			return S_OK;
		}

		m_pAutoPotion.m_bActive	= NetMsg->bPotionActive;
		m_pAutoPotion.m_nTab	= NetMsg->nPotionTab == 1 ? 1 : 0;
		m_pAutoPotion.m_nHPSet	= max( 1, min( 100, NetMsg->nHPSet ) );
		m_pAutoPotion.m_nMPSet	= max( 1, min( 100, NetMsg->nMPSet ) );
		m_pAutoPotion.m_nSPSet	= max( 1, min( 100, NetMsg->nSPSet ) );
	}
	break;

	// LG-7 Disabled
	/*case AUTOSYSTEM_TYPE_FOLLOW:
	{
		switch (NetMsg->emREQ)
		{
		case EMREQ_FOLLOW:
		{
			m_pAutoFollow.RESET();

			PGLCHAR pTarChar = GLGaeaServer::GetInstance().GetChar((std::string)NetMsg->sAutoFollow.m_szName);
			if (pTarChar)
			{
				StringCchCopy(m_pAutoFollow.m_szName, CHAR_SZNAME, NetMsg->sAutoFollow.m_szName);
				m_pAutoFollow.m_sTarID.dwID		= pTarChar->m_dwGaeaID;
				m_pAutoFollow.m_sTarID.vPos		= pTarChar->m_vPos;
				m_pAutoFollow.m_sTarID.emCrow	= CROW_PC;
				m_pAutoFollow.m_bFound			= TRUE;
				m_pAutoFollow.m_bActive			= TRUE;

				GLMSG::SNETPC_REQ_AUTOSYSTEM_FB netMsgFB;
				netMsgFB.emTYPE			= AUTOSYSTEM_TYPE_FOLLOW;
				netMsgFB.emREQ			= EMREQ_FOLLOW_START;
				netMsgFB.sAutoFollow	= m_pAutoFollow;

				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &netMsgFB);
				return S_OK;
			}
		}
		break;

		case EMREQ_FOLLOW_STOP:
		{
			m_pAutoFollow.RESET();
		}
		break;
		}
	}
	break;*/
	}

	return S_OK;
}

void GLChar::AutoPotionReaction(int nIndex)
{
	if ( OfflinePlayer::HumanF6PotionOwner(*this) )
	{
#include "GLBotSystem/OfflineF6PotionUse.inl"
		return;
	}
	if ( nIndex < 0 || nIndex >= EMACTIONQUICK_SIZE || !IsValidBody() || m_bProhibitPotion ) return;
	/*dmk14 add control LG-7 System*/
	if( !RANPARAM::bAutoSystem )												return;

	if (!m_sACTIONQUICK[nIndex].VALID())										return;

	SITEM* pITEM = GLItemMan::GetInstance().GetItem(m_sACTIONQUICK[nIndex].sNID);
	if (!pITEM)																	return;

	if (pITEM->sBasicOp.emItemType != ITEM_CURE)								return;
	const EMITEM_DRUG drug=pITEM->sDrugOp.emDrug;
	const bool curesHP = drug==ITEM_DRUG_HP || drug==ITEM_DRUG_HP_MP || drug==ITEM_DRUG_HP_MP_SP ||
		drug==ITEM_DRUG_HP_CURE || drug==ITEM_DRUG_HP_MP_SP_CURE;
	if ( curesHP && m_pLandMan && m_pLandMan->IsBlockHPPotion() ) return;

	if (IsCoolTime(m_sACTIONQUICK[nIndex].sNID))								return;

	SINVENITEM* pInvenItem = m_cInventory.FindItem(m_sACTIONQUICK[nIndex].sNID);
	if (!pInvenItem)															return;

	float fPercent_HP	= m_sHP.wMax ? (float(m_sHP.wNow) / (float)m_sHP.wMax) * 100 : 100;
	float fPercent_MP	= m_sMP.wMax ? (float(m_sMP.wNow) / (float)m_sMP.wMax) * 100 : 100;
	float fPercent_SP	= m_sSP.wMax ? (float(m_sSP.wNow) / (float)m_sSP.wMax) * 100 : 100;
	BOOL bSTATEBLOW		= ISSTATEBLOW();
	BOOL bUse			= FALSE;

	switch(pITEM->sDrugOp.emDrug)
	{
	case ITEM_DRUG_HP:
	{
		if (fPercent_HP < (float)m_pAutoPotion.m_nHPSet)
		{
			if (m_pLandMan->m_bPVPTyrannyMap) return;
	
			if (m_fAutoPotDelay_[0] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sHP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[0]	= 0.0f;
				bUse				= TRUE;
			}
		}
	}
	break;

	case ITEM_DRUG_MP:
	{
		if (fPercent_MP < (float)m_pAutoPotion.m_nMPSet)
		{
			if (m_fAutoPotDelay_[1] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sMP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[1]	= 0.0f;
				bUse				= TRUE;
			}
		}
	}
	break;

	case ITEM_DRUG_SP:
	{
		if (fPercent_SP < (float)m_pAutoPotion.m_nSPSet)
		{
			if (m_fAutoPotDelay_[2] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sSP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[2]	= 0.0f;
				bUse				= TRUE;
			}
		}
	}
	break;

	case ITEM_DRUG_HP_MP:
	{
		if (fPercent_HP < (float)m_pAutoPotion.m_nHPSet)
		{
			if (m_pLandMan->m_bPVPTyrannyMap) return;

			if (m_fAutoPotDelay_[0] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sHP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[0]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if (fPercent_MP < (float)m_pAutoPotion.m_nMPSet)
		{
			if (m_fAutoPotDelay_[1] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sMP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[1]	= 0.0f;
				bUse				= TRUE;
			}
		}
	}
	break;

	case ITEM_DRUG_MP_SP:
	{
		if (fPercent_MP < (float)m_pAutoPotion.m_nMPSet)
		{
			if (m_fAutoPotDelay_[1] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sMP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[1]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if (fPercent_SP < (float)m_pAutoPotion.m_nSPSet)
		{
			if (m_fAutoPotDelay_[2] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sSP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[2]	= 0.0f;
				bUse				= TRUE;
			}
		}
	}
	break;

	case ITEM_DRUG_HP_MP_SP:
	{
		if (fPercent_HP < (float)m_pAutoPotion.m_nHPSet)
		{
			if (m_pLandMan->m_bPVPTyrannyMap) return;

			if (m_fAutoPotDelay_[0] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sHP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[0]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if (fPercent_MP < (float)m_pAutoPotion.m_nMPSet)
		{
			if (m_fAutoPotDelay_[1] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sMP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[1]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if (fPercent_SP < (float)m_pAutoPotion.m_nSPSet)
		{
			if (m_fAutoPotDelay_[2] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sSP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[2]	= 0.0f;
				bUse				= TRUE;
			}
		}
	}
	break;

	case ITEM_DRUG_CURE:
	{
		if(bSTATEBLOW)
		{
			GLMSG::SNETPC_CURESTATEBLOW_BRD	NetMsgBrd;
			for ( int i=0; i<EMBLOW_MULTI; ++i )
			{
				if ( m_sSTATEBLOWS[i].emBLOW==EMBLOW_NONE )		continue;

				EMDISORDER emDIS = STATE_TO_DISORDER(m_sSTATEBLOWS[i].emBLOW);
				if ( !(pITEM->sDrugOp.dwCureDISORDER&emDIS) )	continue;

				m_sSTATEBLOWS[i].fAGE = 0.0f;
			}

			NetMsgBrd.emCrow		= CROW_PC;
			NetMsgBrd.dwID			= m_dwGaeaID;
			NetMsgBrd.dwCUREFLAG	= pITEM->sDrugOp.dwCureDISORDER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgBrd);
			SNDMSGAROUND ( (NET_MSG_GENERIC*)&NetMsgBrd );

			bUse = TRUE;
		}
	}
	break;

	case ITEM_DRUG_HP_CURE:
	{
		if (fPercent_HP < (float)m_pAutoPotion.m_nHPSet)
		{
			if (m_pLandMan->m_bPVPTyrannyMap) return;

			if (m_fAutoPotDelay_[0] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sHP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[0]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if(bSTATEBLOW)
		{
			GLMSG::SNETPC_CURESTATEBLOW_BRD	NetMsgBrd;
			for ( int i=0; i<EMBLOW_MULTI; ++i )
			{
				if ( m_sSTATEBLOWS[i].emBLOW==EMBLOW_NONE )		continue;

				EMDISORDER emDIS = STATE_TO_DISORDER(m_sSTATEBLOWS[i].emBLOW);
				if ( !(pITEM->sDrugOp.dwCureDISORDER&emDIS) )	continue;

				m_sSTATEBLOWS[i].fAGE = 0.0f;
			}

			NetMsgBrd.emCrow		= CROW_PC;
			NetMsgBrd.dwID			= m_dwGaeaID;
			NetMsgBrd.dwCUREFLAG	= pITEM->sDrugOp.dwCureDISORDER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgBrd);
			SNDMSGAROUND ( (NET_MSG_GENERIC*)&NetMsgBrd );

			bUse = TRUE;
		}
	}
	break;

	case ITEM_DRUG_HP_MP_SP_CURE:
	{
		if (fPercent_HP < (float)m_pAutoPotion.m_nHPSet)
		{
			if (m_pLandMan->m_bPVPTyrannyMap) return;

			if (m_fAutoPotDelay_[0] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sHP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[0]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if (fPercent_MP < (float)m_pAutoPotion.m_nMPSet)
		{
			if (m_fAutoPotDelay_[1] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sMP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[1]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if (fPercent_SP < (float)m_pAutoPotion.m_nSPSet)
		{
			if (m_fAutoPotDelay_[2] >= GLGaeaServer::GetInstance().GetAutoPotionDelay())
			{
				m_sSP.INCREASE(pITEM->sDrugOp.wCureVolume, pITEM->sDrugOp.bRatio);
				m_fAutoPotDelay_[2]	= 0.0f;
				bUse				= TRUE;
			}
		}

		if(bSTATEBLOW)
		{
			GLMSG::SNETPC_CURESTATEBLOW_BRD	NetMsgBrd;
			for ( int i=0; i<EMBLOW_MULTI; ++i )
			{
				if ( m_sSTATEBLOWS[i].emBLOW==EMBLOW_NONE )		continue;

				EMDISORDER emDIS = STATE_TO_DISORDER(m_sSTATEBLOWS[i].emBLOW);
				if ( !(pITEM->sDrugOp.dwCureDISORDER&emDIS) )	continue;

				m_sSTATEBLOWS[i].fAGE = 0.0f;
			}

			NetMsgBrd.emCrow		= CROW_PC;
			NetMsgBrd.dwID			= m_dwGaeaID;
			NetMsgBrd.dwCUREFLAG	= pITEM->sDrugOp.dwCureDISORDER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgBrd);
			SNDMSGAROUND ( (NET_MSG_GENERIC*)&NetMsgBrd );

			bUse = TRUE;
		}
	}
	break;
	}

	if(bUse) DoDrugInvenItem(pInvenItem->wPosX, pInvenItem->wPosY);

	MsgSendUpdateState();
}


namespace
{
	bool HasConfiguredSelfBuff( EMITEM_TYPE type )
	{
		const int count=type==ITEM_BUFFCARD_BA ? 1 : type==ITEM_BUFFCARD_FULL ? MAX_NPC_SELFBUFF :
			type==ITEM_BUFFCARD_NO_BA ? MAX_NPC_SELFBUFF-1 : 0;
		for ( int i=0; i<count; ++i )
		{
			const SNATIVEID id=type==ITEM_BUFFCARD_BA ? GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill :
				type==ITEM_BUFFCARD_FULL ? GLCONST_CHAR::m_sSelfBuffFull[i].sidSkill : GLCONST_CHAR::m_sSelfBuffFullNoBA[i].sidSkill;
			if ( id!=NATIVEID_NULL() && GLSkillMan::GetInstance().GetData(id) ) return true;
		}
		return false; // reject before charging for a card with no usable effects
	}
}

/* Buff Card - Jxyyy */
HRESULT GLChar::MsgReqSelfBuffBAOnly ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SELFBUFF_BA_ONLY *pNetMsg = (GLMSG::SNETPC_REQ_SELFBUFF_BA_ONLY *)nmg;

	GLMSG::SNETPC_REQ_SELFBUFF_BA_ONLY_FB	MsgFB;
	SINVENITEM* card = m_cInventory.FindPosItem(pNetMsg->wPosX,pNetMsg->wPosY);
	SITEM* cardData = card ? GLItemMan::GetInstance().GetItem(card->sItemCustom.sNativeID) : NULL;
	if ( m_bVehicle || m_bPassenger || !IsValidBody() || !cardData ||
		cardData->sBasicOp.emItemType != ITEM_BUFFCARD_BA ||
		!HasConfiguredSelfBuff(ITEM_BUFFCARD_BA) ||
		IsCoolTime(card->sItemCustom.sNativeID) ||
		!DoDrugInvenItem(pNetMsg->wPosX,pNetMsg->wPosY) )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &MsgFB );
		return S_FALSE;
	}
	
	DWORD dwSELSLOT(0);
	RECEIVE_SKILLFACT ( GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill, GLCONST_CHAR::m_sSelfBuffBAOnly.wLevel, dwSELSLOT, GETCROW(), m_dwGaeaID );

	if ( dwSELSLOT != SKILLFACT_SIZE )
	{
		//	Note : ??? ?? ? MSG.
		//
		GLMSG::SNETPC_SKILLHOLD_BRD NetMsgBRD;
		NetMsgBRD.emCrow = GETCROW();
		NetMsgBRD.dwID = m_dwGaeaID;

		NetMsgBRD.skill_id = GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill;
		NetMsgBRD.wLEVEL = GLCONST_CHAR::m_sSelfBuffBAOnly.wLevel;
		NetMsgBRD.wSELSLOT = static_cast<WORD>(dwSELSLOT);

		NetMsgBRD.wCasterCrow = GETCROW();
		NetMsgBRD.dwCasterID = m_dwGaeaID;

		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgBRD);
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
	}	

	MsgFB.emFB = EM_SELFBUFF_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

/* Buff Card - Jxyyy */
HRESULT GLChar::MsgReqSelfBuffFull ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SELFBUFF_FULL *pNetMsg = (GLMSG::SNETPC_REQ_SELFBUFF_FULL *)nmg;

	GLMSG::SNETPC_REQ_SELFBUFF_FULL_FB	MsgFB;
	SINVENITEM* card = m_cInventory.FindPosItem(pNetMsg->wPosX,pNetMsg->wPosY);
	SITEM* cardData = card ? GLItemMan::GetInstance().GetItem(card->sItemCustom.sNativeID) : NULL;
	if ( m_bVehicle || m_bPassenger || !IsValidBody() || !cardData ||
		cardData->sBasicOp.emItemType != ITEM_BUFFCARD_FULL ||
		!HasConfiguredSelfBuff(ITEM_BUFFCARD_FULL) ||
		IsCoolTime(card->sItemCustom.sNativeID) ||
		!DoDrugInvenItem(pNetMsg->wPosX,pNetMsg->wPosY) )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	DWORD dwSELSLOT(0);
	for( int i=0; i<MAX_NPC_SELFBUFF; ++i )
	{
		RECEIVE_SKILLFACT ( GLCONST_CHAR::m_sSelfBuffFull[i].sidSkill, GLCONST_CHAR::m_sSelfBuffFull[i].wLevel, dwSELSLOT, GETCROW(), m_dwGaeaID );

		if ( dwSELSLOT != SKILLFACT_SIZE )
		{
			//	Note : ??? ?? ? MSG.
			//
			GLMSG::SNETPC_SKILLHOLD_BRD NetMsgBRD;
			NetMsgBRD.emCrow = GETCROW();
			NetMsgBRD.dwID = m_dwGaeaID;

			NetMsgBRD.skill_id = GLCONST_CHAR::m_sSelfBuffFull[i].sidSkill;
			NetMsgBRD.wLEVEL = GLCONST_CHAR::m_sSelfBuffFull[i].wLevel;
			NetMsgBRD.wSELSLOT = static_cast<WORD>(dwSELSLOT);

			NetMsgBRD.wCasterCrow = GETCROW();
			NetMsgBRD.dwCasterID = m_dwGaeaID;

			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgBRD);
			SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
		}
	}

	MsgFB.emFB = EM_SELFBUFF_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}
/* Buff Card - Jxyyy */
HRESULT GLChar::MsgReqSelfBuffFullNoBA ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SELFBUFF_FULL_NO_BA *pNetMsg = (GLMSG::SNETPC_REQ_SELFBUFF_FULL_NO_BA *)nmg;

	GLMSG::SNETPC_REQ_SELFBUFF_FULL_NO_BA_FB	MsgFB;
	SINVENITEM* card = m_cInventory.FindPosItem(pNetMsg->wPosX,pNetMsg->wPosY);
	SITEM* cardData = card ? GLItemMan::GetInstance().GetItem(card->sItemCustom.sNativeID) : NULL;
	if ( m_bVehicle || m_bPassenger || !IsValidBody() || !cardData ||
		cardData->sBasicOp.emItemType != ITEM_BUFFCARD_NO_BA ||
		!HasConfiguredSelfBuff(ITEM_BUFFCARD_NO_BA) ||
		IsCoolTime(card->sItemCustom.sNativeID) ||
		!DoDrugInvenItem(pNetMsg->wPosX,pNetMsg->wPosY) )
	{
		MsgFB.emFB = EM_SELFBUFF_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &MsgFB );
		return S_FALSE;
	}

	DWORD dwSELSLOT(0);
	for( int i=0; i<MAX_NPC_SELFBUFF-1; ++i )
	{
		RECEIVE_SKILLFACT ( GLCONST_CHAR::m_sSelfBuffFullNoBA[i].sidSkill, GLCONST_CHAR::m_sSelfBuffFullNoBA[i].wLevel, dwSELSLOT, GETCROW(), m_dwGaeaID );

		if ( dwSELSLOT != SKILLFACT_SIZE )
		{
			//	Note : ??? ?? ? MSG.
			//
			GLMSG::SNETPC_SKILLHOLD_BRD NetMsgBRD;
			NetMsgBRD.emCrow = GETCROW();
			NetMsgBRD.dwID = m_dwGaeaID;

			NetMsgBRD.skill_id = GLCONST_CHAR::m_sSelfBuffFullNoBA[i].sidSkill;
			NetMsgBRD.wLEVEL = GLCONST_CHAR::m_sSelfBuffFullNoBA[i].wLevel;
			NetMsgBRD.wSELSLOT = static_cast<WORD>(dwSELSLOT);

			NetMsgBRD.wCasterCrow = GETCROW();
			NetMsgBRD.dwCasterID = m_dwGaeaID;

			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgBRD);
			SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );
		}
	}

	MsgFB.emFB = EM_SELFBUFF_SUCCESS;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

#include "stdafx.h"

#include "GLCharacter.h"
#include "GLCharClient.h"
#include "GLPartyClient.h"
#include "GLCrowClient.h"
#include "GLItemMan.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "GLGaeaClient.h"
#include "GLLandManClient.h"

#include "RANPARAM.h"

#include "glcrowrenlist.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#include "NameAppearanceColor.inl"

bool CROWREN::DIFFERENT ( const CROWREN &sINFO )
{
	//m_emCROW;	//	key �̹Ƿ� �ٸ� ��찡 ����.
	//m_dwID;

	if ( m_wSCHOOL!=sINFO.m_wSCHOOL )					return true;
	if ( m_dwCOLOR!=sINFO.m_dwCOLOR )					return true;
	if ( m_emPARTY!=sINFO.m_emPARTY )					return true;
	if ( m_dwTYPE!=sINFO.m_dwTYPE )						return true;
	if ( m_bPMARKET!=sINFO.m_bPMARKET )					return true;

	if ( strcmp(m_szNAME,sINFO.m_szNAME) )				return true;
	if ( strcmp(m_szPMARKET,sINFO.m_szPMARKET) )		return true;
	if ( strcmp(m_szNICK,sINFO.m_szNICK) )				return true;

	if ( m_dwCLUB!=sINFO.m_dwCLUB )						return true;
	if ( m_dwCLUB_MARK_VER!=sINFO.m_dwCLUB_MARK_VER )	return true;

	/*activity system, Juver, 2017/11/04 */
	if ( strcmp(m_szBADGE,sINFO.m_szBADGE) )			return true;

	/*hide gm info, Juver, 2017/11/26 */
	if ( m_bHideGMInfo!=sINFO.m_bHideGMInfo )			return true;

	/*pvp capture the flag, Juver, 2018/01/30 */
	if ( m_wCaptureTheFlagTeam != sINFO.m_wCaptureTheFlagTeam )	return true;

	/* 8-7-23 MMR System - ufdev */
	if ( m_bMMRBadge != sINFO.m_bMMRBadge )			return true;
	if ( m_dwMMR != sINFO.m_dwMMR )					return true;

	//m_vPOS;		//	�׻� ���ϴ� �ڷ�.
	// Bot card functionality - UF bot card #2025
	if ( m_bUsingBot != sINFO.m_bUsingBot )			return true;
	if ( m_bNameAFK != sINFO.m_bNameAFK || m_bMerchant != sINFO.m_bMerchant ) return true;
	//m_dwCOUNT;

	return false;
}

void CROWREN::INIT ( GLCharacter *pMYCHAR )
{
	m_emCROW = CROW_PC;
	m_dwID = pMYCHAR->GetCtrlID();
	m_wSCHOOL = pMYCHAR->m_wSchool;

		/*GM Logo*/
	m_wUserlvl = pMYCHAR->m_dwUserLvl;

	if ( UserPrivilegeRank(m_wUserlvl) >= USER_GM3)
		m_wSCHOOL = 3;
	else
		m_wSCHOOL = pMYCHAR->m_wSchool;
	/////////////////////////////////////////


	StringCchCopy ( m_szNAME, CHAR_SZNAME, pMYCHAR->m_szName );

	/*hide gm info, Juver, 2017/11/26 */
	m_bHideGMInfo = BOOL( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_GM3 );

	/*pvp capture the flag, Juver, 2018/01/31 */
	m_wCaptureTheFlagTeam = pMYCHAR->m_wCaptureTheFlagTeam;
	//if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_COMMON )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_SPECIAL )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_MASTER )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;

	m_bMMRBadge = RANPARAM::bShowMMRBadge;
	m_dwMMR		= pMYCHAR->m_dwMMR;
	// Bot card functionality - UF bot card #2025
	m_bUsingBot = pMYCHAR->IsBotAutomationActive();
    m_bNameAFK = (pMYCHAR->m_dwNameStatus & 2) != 0;
    m_bMerchant = (pMYCHAR->m_dwNameStatus & 4) != 0;
    if ( m_bMerchant ) m_dwCOLOR = MerchantNameColor();
    if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_GM3 ) m_dwCOLOR = D3DCOLOR_XRGB(255,0,0);
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR )
{
	m_emPARTY = OTHER_PLAYER;
	if ( pMYCHAR->IsPartyMaster() )				m_emPARTY = PARTY_MASTER;
	else if ( pMYCHAR->IsPartyMem() )			m_emPARTY = PARTY_MEMBER;

	m_dwTYPE = TYPE_NORMAL;
	if ( m_emPARTY==PARTY_MASTER || m_emPARTY==PARTY_MEMBER )		m_dwTYPE |= TYPE_OURS;

	PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
	if ( pLAND )
	{
		if ( pLAND->m_bClubBattle || pLAND->m_bClubBattleHall )
		{
			if ( pMYCHAR->IsCDCertify() )									m_dwTYPE |= TYPE_CLUBCD;
		}
	}

	m_bPMARKET = pMYCHAR->m_sPMarket.IsOpen();
	StringCchCopy ( m_szPMARKET, CHAT_MSG_SIZE+1, pMYCHAR->m_sPMarket.GetTitle().c_str() );
	StringCchCopy ( m_szNICK, CHAR_SZNAME, pMYCHAR->m_szNick );

	// Note : �̸�ǥ�� ��������
	m_vPOS = pMYCHAR->GetPosBodyHeight();

	m_dwCLUB = pMYCHAR->m_sCLUB.m_dwID;
	m_dwCLUB_MARK_VER = pMYCHAR->m_sCLUB.m_dwMarkVER;

	//	Note : �̸� ��.
	if ( m_dwTYPE&TYPE_OURS )
	{
		m_dwCOLOR = NS_UITEXTCOLOR::GREENYELLOW;
	}
	else
	{
		if ( !pMYCHAR->IsSafeTime() )
		{
			m_dwCOLOR = pMYCHAR->GET_PK_COLOR();

		}
		else
		{
			m_dwCOLOR = RANPARAM::dwSafeTimeColor;
		}
	}

	/*activity system, Juver, 2017/11/05 */
	StringCchCopy ( m_szBADGE, CHAR_SZNAME, pMYCHAR->m_szBadge );

	/*hide gm info, Juver, 2017/11/26 */
	m_bHideGMInfo = BOOL( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_GM3 );

	/*pvp capture the flag, Juver, 2018/01/31 */
	m_wCaptureTheFlagTeam = pMYCHAR->m_wCaptureTheFlagTeam;
	//if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_COMMON )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_SPECIAL )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_MASTER )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;

    m_bMMRBadge = RANPARAM::bShowMMRBadge;
    if ( m_bMerchant ) m_dwCOLOR = MerchantNameColor();
    if ( UserPrivilegeRank(pMYCHAR->m_dwUserLvl) >= USER_GM3 ) m_dwCOLOR = D3DCOLOR_XRGB(255,0,0);
}

void CROWREN::INIT ( GLCharClient *pCHAR )
{
	m_emCROW = CROW_PC;
	m_dwID = pCHAR->GetCtrlID();
	m_wSCHOOL = pCHAR->GetCharData().wSchool;
	m_wUserlvl = pCHAR->GetCharData().dwUserLevel;/*GM Logo*/


	StringCchCopy ( m_szNAME, CHAR_SZNAME, pCHAR->GetCharData().szName );
			////////////////////////////////////////
	/*GM Logo*/
	if ( UserPrivilegeRank(m_wUserlvl) >= USER_GM3)
		m_wSCHOOL = 3;
	else
		m_wSCHOOL = pCHAR->GetCharData().wSchool;
	////////////////////////////////////////	


	/*hide gm info, Juver, 2017/11/26 */
	m_bHideGMInfo = BOOL( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_GM3 );

	/*pvp capture the flag, Juver, 2018/01/31 */
	m_wCaptureTheFlagTeam = pCHAR->GetCharData().m_wCaptureTheFlagTeam;
	//if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_COMMON )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_SPECIAL )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_SPECIAL )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;

	/* 8-7-23 MMR System - ufdev */
	m_dwMMR	= pCHAR->GetCharData().m_dwMMR;
	m_bMMRBadge = pCHAR->GetCharData().m_bMMRBadge;
	// Bot card functionality - UF bot card #2025
	m_bUsingBot = ( pCHAR->GetCharData().dwFLAGS & SDROP_CHAR::CHAR_BOT ) ? true : false;
    m_bNameAFK = (pCHAR->GetCharData().dwFLAGS & SDROP_CHAR::CHAR_AFK) != 0;
    m_bMerchant = (pCHAR->GetCharData().dwFLAGS & SDROP_CHAR::CHAR_MERCHANT) != 0;
    if ( m_bMerchant ) m_dwCOLOR = MerchantNameColor();
    if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_GM3 ) m_dwCOLOR = D3DCOLOR_XRGB(255,0,0);
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, GLCharClient *pCHAR )
{
	m_dwTYPE = TYPE_NORMAL;

	//	Note : ��� �˻�.
	const EMCONFT_TYPE& emTYPE = pMYCHAR->GetConfting().emTYPE;
	BOOL bCONFT_TAR = pMYCHAR->ISCONFRONT_TAR ( STARGETID(CROW_PC,pCHAR->GetCtrlID()) );
	if ( bCONFT_TAR )
	{
		m_dwTYPE |= TYPE_TARGET;

		if ( pCHAR->IsPartyMaster () )		m_dwTYPE |= TYPE_PARTYMASTER;
		else if ( pCHAR->IsPartyMem () )	m_dwTYPE |= TYPE_PARTYMEMBER;

		if ( emTYPE==EMCONFT_GUILD )
		{
			if ( pCHAR->IsClubMaster () )	m_dwTYPE |= TYPE_CLUBMASTER;
			else							m_dwTYPE |= TYPE_CLUBMEMBER;
		}
	}
	else
	{
		//if ( emTYPE == EMCONFT_GUILD )
		//{
		//	const DWORD& dwCharID = pCHAR->GetCharID();
		//	if ( pMYCHAR->m_sCLUB.ISCONFT_MEMBER ( dwCharID ) )
		//	{
		//		m_dwTYPE |= TYPE_CLUBMEMBER;
		//	}
		//}

		//	Note : ���� ��Ƽ������ �˻�.
		//
		DWORD dwPARTYID = GLPartyClient::GetInstance().GetPartyID();
		if ( dwPARTYID!=PARTY_NULL && dwPARTYID==pCHAR->GETPARTYID() )
		{
			if ( pCHAR->IsPartyMaster() )		m_dwTYPE |= TYPE_OURS | TYPE_PARTYMASTER;
			else								m_dwTYPE |= TYPE_OURS | TYPE_PARTYMEMBER;
		}
		
		//	��Ƽ �������� ���
		if ( pCHAR->IsPartyMaster () )			m_dwTYPE |= TYPE_PARTYMASTER;
		else if ( pCHAR->IsPartyMem() )			m_dwTYPE |= TYPE_PARTYMEMBER;

		//	Ŭ�� �������� ���.
		if ( pCHAR->IsClubMaster () )			m_dwTYPE |= TYPE_CLUBMASTER;

		//	
		PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pLAND )
		{
			if ( pLAND->m_bClubBattle || pLAND->m_bClubBattleHall )
			{
				if ( pCHAR->IsCDCertify() )				m_dwTYPE |= TYPE_CLUBCD;
			}
		}
	}

	//	Note : ���� ������.
	if ( pMYCHAR->IsPK_TAR(pCHAR,false) )
	{
		if ( pMYCHAR->IsClubBattle_TAR(pCHAR) )	m_dwTYPE |= TYPE_CLUBBATTLE;			
		else m_dwTYPE |= TYPE_TARGET;
	}

	//	Note : PARTY �Ӽ�.
	m_emPARTY = OTHER_PLAYER;
	if ( m_dwTYPE&TYPE_PARTYMASTER )			m_emPARTY = PARTY_MASTER_GENERAL;
	if ( m_dwTYPE&TYPE_TARGET )
	{
		if ( m_dwTYPE&TYPE_PARTYMASTER )		m_emPARTY = PARTY_MASTER_TARGET;
		else if ( m_dwTYPE&TYPE_PARTYMEMBER )	m_emPARTY = PARTY_MEMBER_TARGET;
		else									m_emPARTY = SOLO_TARGET;
	}
	else  if ( m_dwTYPE&TYPE_OURS )
	{
		if ( m_dwTYPE&TYPE_PARTYMASTER )		m_emPARTY = PARTY_MASTER;
		if ( m_dwTYPE&TYPE_PARTYMEMBER )		m_emPARTY = PARTY_MEMBER;
	}

	//	Note : �̸� ��.
	if ( m_dwTYPE&TYPE_OURS )
	{
		m_dwCOLOR = NS_UITEXTCOLOR::GREENYELLOW;
	}
	else if ( m_dwTYPE&TYPE_CLUBBATTLE )
	{
		DWORD dwClubCnt = pMYCHAR->GetClubColorIndex( pCHAR );
		m_dwCOLOR = NS_UITEXTCOLOR::CLUB_BATTLE_COLOR[dwClubCnt];
	}
	else if ( m_dwTYPE&TYPE_TARGET )
	{
		m_dwCOLOR = NS_UITEXTCOLOR::RED;
	}
	else
	{
		if ( pCHAR->IsSafeTime() )
		{
			m_dwCOLOR = RANPARAM::dwSafeTimeColor;
		}
		else
		{
			m_dwCOLOR = NS_UITEXTCOLOR::DEFAULT;
			m_dwCOLOR = pCHAR->GET_PK_COLOR();
		}
	}

	//	Note : �̸� ���..
	m_bPMARKET = pCHAR->m_sPMarket.IsOpen();
	StringCchCopy ( m_szPMARKET, CHAT_MSG_SIZE+1, pCHAR->m_sPMarket.GetTitle().c_str() );

	StringCchCopy ( m_szNICK, CHAR_SZNAME, pCHAR->GetCharData().szNick );

	// Note : �̸�ǥ�� ��������
	m_vPOS = pCHAR->GetPosBodyHeight();

	m_dwCLUB = pCHAR->GetCharData().dwGuild;
	m_dwCLUB_MARK_VER = pCHAR->GetCharData().dwGuildMarkVer;

	/*activity system, Juver, 2017/11/05 */
	StringCchCopy ( m_szBADGE, CHAR_SZNAME, pCHAR->GetCharData().szBadge );

	/*hide gm info, Juver, 2017/11/26 */
	m_bHideGMInfo = BOOL( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_GM3 );

	/*pvp capture the flag, Juver, 2018/01/31 */
	m_wCaptureTheFlagTeam = pCHAR->GetCharData().m_wCaptureTheFlagTeam;
//if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_COMMON )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_SPECIAL  )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;
	if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_MASTER )	m_dwCOLOR = NS_UITEXTCOLOR::GREEN;


	m_bMMRBadge = pCHAR->GetCharData().m_bMMRBadge;

	/*ufdev new bot system2026*/
	m_bUsingBot = ( pCHAR->GetCharData().dwFLAGS & SDROP_CHAR::CHAR_BOT ) ? true : false;
    m_bNameAFK = (pCHAR->GetCharData().dwFLAGS & SDROP_CHAR::CHAR_AFK) != 0;
    m_bMerchant = (pCHAR->GetCharData().dwFLAGS & SDROP_CHAR::CHAR_MERCHANT) != 0;
    if ( m_bMerchant ) m_dwCOLOR = MerchantNameColor();
    if ( UserPrivilegeRank(pCHAR->GetCharData().dwUserLevel) >= USER_GM3 ) m_dwCOLOR = D3DCOLOR_XRGB(255,0,0);
}

void CROWREN::INIT ( GLCrowClient *pCROW )
{
	m_emCROW = pCROW->GETCROW();
	m_dwID = pCROW->GetCtrlID();

	StringCchCopy ( m_szNAME, CHAR_SZNAME, pCROW->m_pCrowData->GetName() );

	/*hide crow name, Juver, 2017/09/01 */
	m_bHideName = pCROW->m_pCrowData->m_sBasic.m_bHideName;
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, GLCrowClient *pCROW )
{
	EMCROW emCROW = pCROW->GETCROW();
	
	if ( emCROW == CROW_NPC )	m_dwCOLOR = NS_UITEXTCOLOR::ORANGE;
	else
	{
		WORD wMY_LEVEL = pMYCHAR->GETLEVEL();
		WORD wMOB_LEVEL = pCROW->m_pCrowData->m_wLevel;
		float fEXP_RATE = GLCONST_CHAR::GETEXP_RATE ( wMY_LEVEL, wMOB_LEVEL );

		if ( fEXP_RATE==0 )		m_dwCOLOR = CROWCOLOR::MOB_COLOR_GRAY;
		else					m_dwCOLOR = CROWCOLOR::MOB_COLOR_RED;
	}

	// Note : �̸�ǥ�� ��������
	m_vPOS = pCROW->GetPosBodyHeight();
}

void CROWREN::INIT ( GLMaterialClient *pMaterial )
{
	m_emCROW = pMaterial->GetCrow();
	m_dwID = pMaterial->GetCtrlID();

	StringCchCopy ( m_szNAME, CHAR_SZNAME, pMaterial->m_pCrowData->GetName() );
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, GLMaterialClient *pMaterial )
{
	WORD wMY_LEVEL = pMYCHAR->GETLEVEL();
	WORD wMOB_LEVEL = pMaterial->m_pCrowData->m_wLevel;
	float fEXP_RATE = GLCONST_CHAR::GETEXP_RATE ( wMY_LEVEL, wMOB_LEVEL );

	if ( fEXP_RATE==0 )		m_dwCOLOR = CROWCOLOR::MOB_COLOR_GRAY;
	else					m_dwCOLOR = CROWCOLOR::MOB_COLOR_RED;

	// Note : �̸�ǥ�� ��������
	m_vPOS = pMaterial->GetPosBodyHeight();
}

void CROWREN::INIT ( CItemClientDrop *pITEM )
{
	m_emCROW = CROW_ITEM;
	m_dwID = pITEM->dwGlobID;

	SITEM *pITEM_DATA = GLItemMan::GetInstance().GetItem ( pITEM->sItemClient.sNativeID );

	if ( !pITEM_DATA )
	{
		m_vPOS = pITEM->vPos;
		StringCchCopy( m_szNAME, CHAR_SZNAME, "unknown item" );
		return;
	}

	/*item wrapper, Juver, 2018/01/12 */
	SITEM* pitem_disguise = GLItemMan::GetInstance().GetItem( pITEM->sItemClient.nidDISGUISE );
	if ( pitem_disguise && pITEM_DATA->sBasicOp.emItemType == ITEM_WRAPPER_BOX )
	{
		CString strItemName;
		strItemName.Format( "%s %s", pITEM_DATA->GetName(), pitem_disguise->GetName() );
		StringCchCopy( m_szNAME, CHAR_SZNAME, strItemName.GetString() );
	}
	else
	{
		StringCchCopy( m_szNAME, CHAR_SZNAME, pITEM_DATA->GetName() );
	}

	/*// ����� �������� ��ħ �������� ��� ���� ǥ�� ( ���� )
	// ��ȹ������ �� �ʿ� ���ٰ� �ؼ� �ּ� ó���� �Ѥ�;
	#ifdef DAUMTESTPARAM
	{
		if( pITEM->sItemClient.wTurnNum > 1 )
		{
			CString strDescText = ID2GAMEWORD( "ITEM_TURN_INFO", 0 );
			CString strName;
			strName.Format( "%s [%s:%d]", pITEM_DATA->GetName(), strDescText.GetString(), pITEM->sItemClient.wTurnNum );
			StringCchCopy( m_szNAME, CHAR_SZNAME, strName.GetString() );
		}
		else
		{
			StringCchCopy( m_szNAME, CHAR_SZNAME, pITEM_DATA->GetName() );
		}
	}
	#else
	*/
	//{
	//	StringCchCopy( m_szNAME, CHAR_SZNAME, pITEM_DATA->GetName() );
	//}
	//#endif

	m_vPOS = pITEM->vPos;
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, CItemClientDrop *pITEM )
{
	m_dwCOLOR = NS_UITEXTCOLOR::ITEMMONEY;
}

void CROWREN::INIT ( CMoneyClientDrop *pMONEY )
{
	m_emCROW = CROW_MONEY;
	m_dwID = pMONEY->dwGlobID;

	// ����� ���� �ڸ��� ���� ǥ�� ( ���� )
	//#if defined(KR_PARAM) || defined(KRT_PARAM)
	//{
		CString strMoney = NS_UITEXTUTIL::MAKE_MONEY_FORMAT( pMONEY->lnAmount, 3, "," );
		StringCchCopy( m_szNAME, CHAR_SZNAME, strMoney.GetString() );
	//}
	//#else
	//{
	//	//std::strstream strSTEAM;
	//	//strSTEAM << pMONEY->lnAmount << std::ends;

	//	TCHAR szMoney[128] = {0};
	//	_snprintf( szMoney, 128, "%I64d", pMONEY->lnAmount );

	//	StringCchCopy ( m_szNAME, CHAR_SZNAME, szMoney );
	//	//strSTEAM.freeze( false );
	//}
	//#endif
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, CMoneyClientDrop *pMONEY )
{
	m_dwCOLOR = NS_UITEXTCOLOR::ITEMMONEY;
	m_vPOS = pMONEY->vPos;
}

void CROWREN::UPDATE ( DWORD _COUNT, D3DXVECTOR3 _vPOS )
{
	m_vPOS = _vPOS;
	m_dwCOUNT = _COUNT;
}

void CROWREN::INIT ( PGLPETCLIENT pMyPet )
{
	m_emCROW = CROW_PET;
	m_dwID = pMyPet->m_dwGUID;

	StringCchCopy ( m_szNAME, PETNAMESIZE+1, pMyPet->m_szName );
}

void CROWREN::INIT ( PGLANYPET pAnyPet )
{
	m_emCROW = CROW_PET;
	m_dwID = pAnyPet->m_dwGUID;

	StringCchCopy ( m_szNAME, PETNAMESIZE+1, pAnyPet->m_szName );
}


void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, PGLPETCLIENT pMyPet )
{
	// Note : �̸�ǥ�� ��������
	m_vPOS = pMyPet->GetPosition();
	m_vPOS.y += pMyPet->m_fHeight;

	// ����
	m_dwCOLOR = NS_UITEXTCOLOR::GREENYELLOW;
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, PGLANYPET pAnyPet )
{
	// Note : �̸�ǥ�� ��������
	m_vPOS = pAnyPet->GetPosition();
	m_vPOS.y += pAnyPet->m_fHeight;

	// ����
	m_dwCOLOR = NS_UITEXTCOLOR::GREENYELLOW;
}


void CROWREN::INIT ( PGLSUMMONCLIENT pMySummon )
{
	m_emCROW = CROW_SUMMON;
	m_dwID = pMySummon->m_dwGUID;

	StringCchCopy ( m_szNAME, CHAR_SZNAME+1, pMySummon->GETNAME() );
}
void CROWREN::INIT ( PGLANYSUMMON pAnySummon )
{
	m_emCROW = CROW_SUMMON;
	m_dwID = pAnySummon->m_dwGUID;

	StringCchCopy ( m_szNAME, CHAR_SZNAME+1, pAnySummon->GETNAME() );
}


void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, PGLSUMMONCLIENT pMySummon )
{
	// Note : �̸�ǥ�� ��������
	m_vPOS = pMySummon->GetPosition();
	m_vPOS.y += pMySummon->GetBodyHeight();

	// ����
	m_dwCOLOR = NS_UITEXTCOLOR::ORANGE;
}

void CROWREN::SETTYPEFLAG ( GLCharacter *pMYCHAR, PGLANYSUMMON pAnySummon )
{
	// Note : �̸�ǥ�� ��������
	m_vPOS = pAnySummon->GetPosition();
	m_vPOS.y += pAnySummon->GetBodyHeight();

	// ����
	m_dwCOLOR = NS_UITEXTCOLOR::ORANGE;
}

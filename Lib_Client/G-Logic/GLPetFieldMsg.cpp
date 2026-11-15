#include "stdafx.h"
#include "./GLPetField.h"
#include "./GLGaeaserver.h"
#include "../Lib_Engine/Common/StringUtils.h"

#include "RanFilter.h"

static void RefreshPetItemProtection(GLChar* owner)
{
	if ( !owner ) return;
	const SSKILLFACT* facts[3] = { &owner->m_sPETSKILLFACT_A,
		&owner->m_sPETSKILLFACT_B, &owner->m_sPETSKILLFACT_C };
	bool enabled = false;
	for ( int i = 0; i < 3; ++i )
		if ( facts[i]->sNATIVEID != NATIVEID_NULL() &&
			facts[i]->emTYPE == SKILL::EMFOR_PET_PROTECTITEMS ) enabled = true;
	owner->m_bProtectPutOnItem = enabled;
}

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

HRESULT	GLPetField::MsgGoto ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_GOTO* pNetMsg = ( GLMSG::SNETPET_REQ_GOTO* ) nmg;

	// ?????? ????????? ??????? ???? ???? ?????? ????? ???????
	D3DXVECTOR3 vDist = m_vPos - pNetMsg->vCurPos;
	float fDist = D3DXVec3Length(&vDist);
	if ( fDist > 60.0f )
	{
		// ?????? ????? ??????

		// ????? ???
	}

	m_vTarPos = pNetMsg->vTarPos;

	// ??????
	BOOL bGoto = m_actorMove.GotoLocation ( m_vTarPos+D3DXVECTOR3(0,+10,0),
							                m_vTarPos+D3DXVECTOR3(0,-10,0) );

	if ( !bGoto )	return E_FAIL;

	m_dwActionFlag = pNetMsg->dwFlag;

	if ( IsSTATE ( EM_PETACT_RUN ) ) m_actorMove.SetMaxSpeed ( m_fRunSpeed );
	else						     m_actorMove.SetMaxSpeed ( m_fWalkSpeed );
	
	// ????? ???
	GLMSG::SNETPET_GOTO_BRD NetMsgBrd;
	NetMsgBrd.dwGUID =  m_dwGUID;
	NetMsgBrd.vCurPos = pNetMsg->vCurPos;
	NetMsgBrd.vTarPos = m_vTarPos;
	NetMsgBrd.dwFlag  = m_dwActionFlag;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBrd );

	return S_OK;
}

HRESULT	GLPetField::MsgStop ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_STOP* pNetMsg = ( GLMSG::SNETPET_REQ_STOP* ) nmg;

	// ????????? ???? ??????? ???? ?????? ????? ??? ????????? ????? ???????.
	m_dwActionFlag = pNetMsg->dwFlag;
	m_vPos		   = pNetMsg->vPos;
	m_actorMove.Stop ();
	m_actorMove.SetPosition ( m_vPos, -1 );

	// ????? ???
	GLMSG::SNETPET_STOP_BRD NetMsgBrd;
	NetMsgBrd.dwGUID = m_dwGUID;
	NetMsgBrd.dwFlag = pNetMsg->dwFlag;
	NetMsgBrd.vPos	 = pNetMsg->vPos;
	NetMsgBrd.bStopAttack = pNetMsg->bStopAttack;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBrd );

	return S_OK;
}

HRESULT	GLPetField::MsgUpdateMoveState ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_UPDATE_MOVESTATE* pNetMsg = 
		( GLMSG::SNETPET_REQ_UPDATE_MOVESTATE* ) nmg;

	m_dwActionFlag = pNetMsg->dwFlag;

	if ( IsSTATE ( EM_PETACT_RUN ) )	m_actorMove.SetMaxSpeed ( m_fRunSpeed );
	else								m_actorMove.SetMaxSpeed ( m_fWalkSpeed );
	
	// ????? ???
	GLMSG::SNETPET_REQ_UPDATE_MOVESTATE_BRD NetMsgBrd;
	NetMsgBrd.dwGUID = m_dwGUID;
	NetMsgBrd.dwFlag = pNetMsg->dwFlag;

	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBrd );

	return S_OK;
}

HRESULT GLPetField::MsgRename ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_RENAME *pNetMsg = (GLMSG::SNETPET_REQ_RENAME*) nmg;

	GLMSG::SNETPET_REQ_RENAME_FB NetMsgFB;

	SINVENITEM* pINVENITEM = m_pOwner->m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_pOwner->CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return S_FALSE;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType != ITEM_PET_RENAME )
	{
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}
	
	CString strChaName(pNetMsg->szName);
	//strChaName.Trim(_T(" ")); // ??? ????????

	// ??????? ???, ��??????? 4???? ???? ????, ��???? ???? ?? ????.
	if ((strChaName.FindOneOf(" ") != -1) || (strChaName.GetLength() < 4)) 
	{
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FB_LENGTH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	BOOL bFILTER0 = STRUTIL::CheckString( strChaName );
	BOOL bFILTER1 = CRanFilter::GetInstance().NameFilter( strChaName );
	if ( bFILTER0 || bFILTER1 )
	{
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_BAD_NAME;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_pOwner->m_dwClientID, &NetMsgFB );
		return S_FALSE;			
	}


#ifdef TH_PARAM	
	// ?��??? ???? ???? ??
	if ( !m_pCheckString ) return E_FAIL;

	if ( !m_pCheckString(strChaName) )
	{
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FB_THAICHAR_ERROR;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}
#endif

#ifdef VN_PARAM
	// ????? ???? ???? ?? 
	if( STRUTIL::CheckVietnamString( strChaName ) )
	{
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FB_VNCHAR_ERROR;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

#endif 


	if ( GLGaeaServer::GetInstance().IsEmulatorMode() )
	{
		// ????????? ??? ??? ????.
		StringCchCopy ( NetMsgFB.szName, PETNAMESIZE+1, pNetMsg->szName );
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FB_OK;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

		//	[??????] ?��Z ?????? ????.
		m_pOwner->DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	}

	// ??????? ????
	StringCchCopy( m_szName, PETNAMESIZE+1, strChaName.GetString() );

	// ?? ??? ?��?
	GLITEMLMT::GetInstance().ReqPetAction( m_dwPetID, pINVENITEM->sItemCustom.sNativeID, EMPET_ACTION_RENAME, 0 );

	// DB?? ??????	
	CRenamePet* pDBAction = new CRenamePet ( m_pOwner->m_dwClientID, m_pOwner->m_dwCharID, m_dwPetID, m_szName, pNetMsg->wPosX, pNetMsg->wPosY );
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDBAction );
	}

	return S_OK;
}

HRESULT GLPetField::RenameFeedBack ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_RENAME_FROMDB_FB *pNetMsg = (GLMSG::SNETPET_REQ_RENAME_FROMDB_FB *)nmg;
	
	// ????????? ??? ??? ????.
	GLMSG::SNETPET_REQ_RENAME_FB NetMsgFB;

	if ( pNetMsg->emFB == EMPET_REQ_RENAME_FB_FROM_DB_FAIL )
	{
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FROM_DB_FAIL;
		StringCchCopy ( NetMsgFB.szName, PETNAMESIZE+1, pNetMsg->szName );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}
	else if ( pNetMsg->emFB == EMPET_REQ_RENAME_FB_FROM_DB_OK )
	{
		StringCchCopy ( NetMsgFB.szName, PETNAMESIZE+1, pNetMsg->szName );
		NetMsgFB.emFB = EMPET_REQ_RENAME_FB_FB_OK;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

		// ????? ????????? ???.
		GLMSG::SNETPET_REQ_RENAME_BRD NetMsgBrd;
		NetMsgBrd.dwGUID = m_dwGUID;
		StringCchCopy ( NetMsgBrd.szName, PETNAMESIZE+1, pNetMsg->szName );
		m_pOwner->SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

		//	[??????] ?��Z ?????? ????.
		m_pOwner->DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	}

	return S_OK;
}

HRESULT	GLPetField::MsgChangeColor ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_CHANGE_COLOR *pNetMsg = (GLMSG::SNETPET_REQ_CHANGE_COLOR*) nmg;

	GLMSG::SNETPET_REQ_CHANGE_COLOR_FB NetMsgFB;

	if ( !GLCONST_PET::IsChangeablePetColor ( m_emTYPE ) )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_UNCHANGEABLE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SINVENITEM* pINVENITEM = m_pOwner->m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_pOwner->CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType != ITEM_PET_COLOR )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( IsUsePetSkinPack() )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_SKINPACK;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	/*ufdev anti wpe - reject forged/non-canonical wColor from packet*/
	if ( !GLCONST_PET::IsValidPetColor( pNetMsg->wColor ) )
	{
		m_pOwner->SetSpam();
		GLGaeaServer::GetInstance().WriteWpeListLog( m_pOwner->m_dwClientID, m_pOwner->m_dwGaeaID, WPE_REASON_PET_COLOR_INVALID );
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	m_wColor = pNetMsg->wColor;

	CSetPetColor* pDbAction = new CSetPetColor ( m_pOwner->m_dwCharID, m_dwPetID, m_wColor );
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	m_pOwner->DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	// ?? ??? ?��?
	GLITEMLMT::GetInstance().ReqPetAction( m_dwPetID, pINVENITEM->sItemCustom.sNativeID, EMPET_ACTION_COLOR, 0 );

	NetMsgFB.emFB   = EMPET_REQ_COLOR_CHANGE_FB_OK;
	NetMsgFB.wColor = pNetMsg->wColor;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	GLMSG::SNETPET_REQ_CHANGE_COLOR_BRD NetMsgBRD;
	NetMsgBRD.dwGUID = m_dwGUID;
	NetMsgBRD.wColor = pNetMsg->wColor;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

	return S_OK;
}
HRESULT	GLPetField::MsgChangeStyle ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_CHANGE_STYLE *pNetMsg = (GLMSG::SNETPET_REQ_CHANGE_STYLE*) nmg;

	GLMSG::SNETPET_REQ_CHANGE_STYLE_FB NetMsgFB;

	SINVENITEM* pINVENITEM = m_pOwner->m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_pOwner->CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType != ITEM_PET_STYLE )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( IsUsePetSkinPack() )
	{
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_SKINPACK;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_emTYPE < 0 || m_emTYPE >= PET_TYPE_SIZE ||
		 pNetMsg->wStyle >= GLCONST_PET::sPETSTYLE[m_emTYPE].wSTYLENum )
	{
		m_pOwner->SetSpam();
		GLGaeaServer::GetInstance().WriteWpeListLog( m_pOwner->m_dwClientID, m_pOwner->m_dwGaeaID, WPE_REASON_PET_COLOR_INVALID );
		NetMsgFB.emFB = EMPET_REQ_STYLECOLOR_CHANGE_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_wColor == GLCONST_PET::sPETSTYLE[m_emTYPE].wSTYLE_COLOR[m_wStyle] )
	{
		m_wColor = GLCONST_PET::sPETSTYLE[m_emTYPE].wSTYLE_COLOR[pNetMsg->wStyle];

		CSetPetColor* pDbAction = new CSetPetColor ( m_pOwner->m_dwCharID, m_dwPetID, m_wColor );
		if ( GLGaeaServer::GetInstance().GetDBMan() )
		{
			GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
		}
	}

	m_wStyle = pNetMsg->wStyle;

	CSetPetStyle* pDbAction = new CSetPetStyle ( m_pOwner->m_dwCharID, m_dwPetID, m_wStyle );
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	m_pOwner->DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	// ?? ??? ?��?
	GLITEMLMT::GetInstance().ReqPetAction( m_dwPetID, pINVENITEM->sItemCustom.sNativeID, EMPET_ACTION_STYLE, 0 );
	
	NetMsgFB.emFB   = EMPET_REQ_STYLE_CHANGE_FB_OK;
	NetMsgFB.wStyle = pNetMsg->wStyle;
	NetMsgFB.wColor = m_wColor;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	GLMSG::SNETPET_REQ_CHANGE_STYLE_BRD NetMsgBRD;
	NetMsgBRD.dwGUID = m_dwGUID;
	NetMsgBRD.wStyle = pNetMsg->wStyle;
	NetMsgBRD.wColor = m_wColor;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );
	
	return S_OK;
}

HRESULT GLPetField::MsgChangeActiveSkill_A ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_SKILLCHANGE_A* pNetMsg = ( GLMSG::SNETPET_REQ_SKILLCHANGE_A* ) nmg;
	if ( !m_pOwner || !IsValid() ) return E_FAIL;
	if ( pNetMsg->sSkillID != NATIVEID_NULL() && (pNetMsg->sSkillID == m_sActiveSkillID_B || pNetMsg->sSkillID == m_sActiveSkillID_C) ) return E_FAIL;

	if ( !CheckSkill ( pNetMsg->sSkillID ) && pNetMsg->sSkillID != NATIVEID_NULL() ) return E_FAIL;

	/* pet skill bug Juver 2017/06/27 */
	if ( !IsValid() && pNetMsg->bFromUI )
	{
		std::string strPlayerName = "";
		if( m_pOwner )	strPlayerName = m_pOwner->m_szName;
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write( LOG_TEXT_CONSOLE, "MsgChangeActiveSkill_A Attempting to change skill when pet is not active! Name:[%s] Skill:[%u~%u]", 
			strPlayerName.c_str(), pNetMsg->sSkillID.wMainID, pNetMsg->sSkillID.wSubID );

		/*pet skill check, Juver, 2017/12/01 */
		CDebugSet::ToFileWithTime( "_petcheck.txt", "[%u]%s MsgChangeActiveSkill_A pet skill change on pet not valid skill:[%u~%u]", 
			m_pOwner->m_dwCharID, m_pOwner->m_szName, pNetMsg->sSkillID.wMainID, pNetMsg->sSkillID.wSubID );

		return E_FAIL;
	}

	if ( m_sActiveSkillID_A != NATIVEID_NULL() )
	{
		if( m_sActiveSkillID_A.wMainID != 26 )
		{
			CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_01, MID = %d, SID = %d", m_sActiveSkillID_A.wMainID, m_sActiveSkillID_A.wSubID );
		}

		// DB?? ??? ???? ????
		/*dual pet skill, Juver, 2017/12/29 */
		PETSKILL sPetSkill( m_sActiveSkillID_A, 0 );
		CSetPetSkill_A* pDbAction = new CSetPetSkill_A ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, false );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );
	}

	// ???????
	if ( pNetMsg->sSkillID == NATIVEID_NULL() )
	{
		//	Memo :	??? ???????? ??????? ????????.
		//			???? ??????? ??????? ????? ??????? ???��?.
		if( m_sActiveSkillID_A == NATIVEID_NULL() )
			return S_OK;

		// ??????? ????? ???
		m_pOwner->m_sPETSKILLFACT_A.RESET ();

		// ???????
		GLMSG::SNETPET_REMOVE_SKILLFACT_A NetMsgRemoveSkill;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_pOwner->m_dwClientID,&NetMsgRemoveSkill );

		// ????? ???
		GLMSG::SNETPET_REQ_SKILLCHANGE_A_BRD NetMsgBRD;
		NetMsgBRD.dwGUID   = m_dwGUID;
		NetMsgBRD.dwTarID  = m_pOwner->m_dwGaeaID;
		NetMsgBRD.sSkillID = pNetMsg->sSkillID;
		m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

		if( m_sActiveSkillID_A.wMainID != 26 )
		{
			CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_02, MID = %d, SID = %d", m_sActiveSkillID_A.wMainID, m_sActiveSkillID_A.wSubID );
		}

		// DB?? ??????? ????????? ????
		/*dual pet skill, Juver, 2017/12/29 */
		PETSKILL sPetSkill( m_sActiveSkillID_A, 0 );
		CSetPetSkill_A* pDbAction = new CSetPetSkill_A ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, false );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );

		m_sActiveSkillID_A = pNetMsg->sSkillID;

		return S_OK;
	}

	m_sActiveSkillID_A = pNetMsg->sSkillID;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sActiveSkillID_A );
	if ( !pSkill )	return E_FAIL;

	PETSKILL_MAP_ITER iter = m_ExpSkills.find ( m_sActiveSkillID_A.dwID );
	if ( iter == m_ExpSkills.end() ) return E_FAIL;
	PETSKILL sPetSkill = (*iter).second;
	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[sPetSkill.wLevel];

	//AccountSkill ( m_sActiveSkillID );

	// ??????? ????? ??? ???????????...
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_PET_HEAL:
	case SKILL::EMFOR_PET_SUPPROT:
	case SKILL::EMFOR_PET_BACKUP_ATK:
	case SKILL::EMFOR_PET_BACKUP_DEF:
		break;

	case SKILL::EMFOR_PET_AUTOMEDISON:
		break;

	case SKILL::EMFOR_PET_PROTECTITEMS:
		m_pOwner->m_bProtectPutOnItem = true;
		break;

	case SKILL::EMFOR_PET_GETALLITEMS:
	case SKILL::EMFOR_PET_GETRAREITEMS:
	case SKILL::EMFOR_PET_GETPOTIONS:
	case SKILL::EMFOR_PET_GETMONEY:
	case SKILL::EMFOR_PET_GETSTONE:
		break;
	};

	// ??????? ????? ???
	m_pOwner->m_sPETSKILLFACT_A.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
	m_pOwner->m_sPETSKILLFACT_A.fMVAR = sSKILL_DATA.fBASIC_VAR;
	m_pOwner->m_sPETSKILLFACT_A.fAGE = sSKILL_DATA.fLIFE;
	m_pOwner->m_sPETSKILLFACT_A.sNATIVEID = m_sActiveSkillID_A;

	// ????????? ???? ??? ???
	GLMSG::SNETPET_ADD_SKILLFACT_A NetMsgAddSkill;
	NetMsgAddSkill.sNATIVEID = m_sActiveSkillID_A;
	NetMsgAddSkill.emTYPE	 = pSkill->m_sAPPLY.emBASIC_TYPE;
	NetMsgAddSkill.fMVAR	 = sSKILL_DATA.fBASIC_VAR;
	NetMsgAddSkill.fAge		 = sSKILL_DATA.fLIFE;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgAddSkill);

	// ????? ???
	GLMSG::SNETPET_REQ_SKILLCHANGE_A_BRD NetMsgBRD;
	NetMsgBRD.dwGUID   = m_dwGUID;
	NetMsgBRD.sSkillID = pNetMsg->sSkillID;
	NetMsgBRD.dwTarID  = m_pOwner->m_dwGaeaID;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

	if( m_sActiveSkillID_A.wMainID != 26 )
	{
		CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_03, MID = %d, SID = %d",  m_sActiveSkillID_A.wMainID, m_sActiveSkillID_A.wSubID );
	}

	// DB?? ??? ???? ????
	CSetPetSkill_A* pDbAction = new CSetPetSkill_A ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, true );
	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDBMan ) pDBMan->AddJob ( pDbAction );
	
	return S_OK;
}

/*dual pet skill, Juver, 2017/12/27 */
HRESULT GLPetField::MsgChangeActiveSkill_B ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_SKILLCHANGE_B* pNetMsg = ( GLMSG::SNETPET_REQ_SKILLCHANGE_B* ) nmg;
	if ( !m_pOwner || !IsValid() ) return E_FAIL;
	if ( !m_bDualSkill ) return E_FAIL;
	if ( pNetMsg->sSkillID != NATIVEID_NULL() && (pNetMsg->sSkillID == m_sActiveSkillID_A || pNetMsg->sSkillID == m_sActiveSkillID_C) ) return E_FAIL;

	if ( !CheckSkill ( pNetMsg->sSkillID ) && pNetMsg->sSkillID != NATIVEID_NULL() ) return E_FAIL;

	/* pet skill bug Juver 2017/06/27 */
	if ( !IsValid() && pNetMsg->bFromUI )
	{
		std::string strPlayerName = "";
		if( m_pOwner )	strPlayerName = m_pOwner->m_szName;
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write( LOG_TEXT_CONSOLE, "MsgChangeActiveSkill_B Attempting to change skill when pet is not active! Name:[%s] Skill:[%u~%u]", 
			strPlayerName.c_str(), pNetMsg->sSkillID.wMainID, pNetMsg->sSkillID.wSubID );

		/*pet skill check, Juver, 2017/12/01 */
		CDebugSet::ToFileWithTime( "_petcheck.txt", "[%u]%s MsgChangeActiveSkill_B pet skill change on pet not valid skill:[%u~%u]", 
			m_pOwner->m_dwCharID, m_pOwner->m_szName, pNetMsg->sSkillID.wMainID, pNetMsg->sSkillID.wSubID );

		return E_FAIL;
	}

	if ( m_sActiveSkillID_B != NATIVEID_NULL() )
	{
		if( m_sActiveSkillID_B.wMainID != 26 )
		{
			CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_01, MID = %d, SID = %d", m_sActiveSkillID_B.wMainID, m_sActiveSkillID_B.wSubID );
		}

		// DB?? ??? ???? ????
		/*dual pet skill, Juver, 2017/12/29 */
		PETSKILL sPetSkill( m_sActiveSkillID_B, 0 );
		CSetPetSkill_B* pDbAction = new CSetPetSkill_B ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, false );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );
	}

	// ???????
	if ( pNetMsg->sSkillID == NATIVEID_NULL() )
	{
		//	Memo :	??? ???????? ??????? ????????.
		//			???? ??????? ??????? ????? ??????? ???��?.
		if( m_sActiveSkillID_B == NATIVEID_NULL() )
			return S_OK;

		// ??????? ????? ???
		m_pOwner->m_sPETSKILLFACT_B.RESET ();

		// ???????
		GLMSG::SNETPET_REMOVE_SKILLFACT_B NetMsgRemoveSkill;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_pOwner->m_dwClientID,&NetMsgRemoveSkill );

		// ????? ???
		GLMSG::SNETPET_REQ_SKILLCHANGE_B_BRD NetMsgBRD;
		NetMsgBRD.dwGUID   = m_dwGUID;
		NetMsgBRD.dwTarID  = m_pOwner->m_dwGaeaID;
		NetMsgBRD.sSkillID = pNetMsg->sSkillID;
		m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

		if( m_sActiveSkillID_B.wMainID != 26 )
		{
			CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_02, MID = %d, SID = %d", m_sActiveSkillID_B.wMainID, m_sActiveSkillID_B.wSubID );
		}

		// DB?? ??????? ????????? ????
		/*dual pet skill, Juver, 2017/12/29 */
		PETSKILL sPetSkill( m_sActiveSkillID_B, 0 );
		CSetPetSkill_B* pDbAction = new CSetPetSkill_B ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, false );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );

		m_sActiveSkillID_B = pNetMsg->sSkillID;

		return S_OK;
	}

	/*dual pet skill, Juver, 2017/12/29 */
	if ( !m_bDualSkill )
	{
		CDebugSet::ToFileWithTime( "_petcheck.txt", "[%u]%s MsgChangeActiveSkill_B attempt to change pet skill on non dual skill", 
			m_pOwner->m_dwCharID, m_pOwner->m_szName );
		return E_FAIL;
	}

	m_sActiveSkillID_B = pNetMsg->sSkillID;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sActiveSkillID_B );
	if ( !pSkill )	return E_FAIL;

	PETSKILL_MAP_ITER iter = m_ExpSkills.find ( m_sActiveSkillID_B.dwID );
	if ( iter == m_ExpSkills.end() ) return E_FAIL;
	PETSKILL sPetSkill = (*iter).second;
	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[sPetSkill.wLevel];

	//AccountSkill ( m_sActiveSkillID );

	// ??????? ????? ??? ???????????...
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_PET_HEAL:
	case SKILL::EMFOR_PET_SUPPROT:
	case SKILL::EMFOR_PET_BACKUP_ATK:
	case SKILL::EMFOR_PET_BACKUP_DEF:
		break;

	case SKILL::EMFOR_PET_AUTOMEDISON:
		break;

	case SKILL::EMFOR_PET_PROTECTITEMS:
		m_pOwner->m_bProtectPutOnItem = true;
		break;

	case SKILL::EMFOR_PET_GETALLITEMS:
	case SKILL::EMFOR_PET_GETRAREITEMS:
	case SKILL::EMFOR_PET_GETPOTIONS:
	case SKILL::EMFOR_PET_GETMONEY:
	case SKILL::EMFOR_PET_GETSTONE:
		break;
	};

	// ??????? ????? ???
	m_pOwner->m_sPETSKILLFACT_B.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
	m_pOwner->m_sPETSKILLFACT_B.fMVAR = sSKILL_DATA.fBASIC_VAR;
	m_pOwner->m_sPETSKILLFACT_B.fAGE = sSKILL_DATA.fLIFE;
	m_pOwner->m_sPETSKILLFACT_B.sNATIVEID = m_sActiveSkillID_B;

	// ????????? ???? ??? ???
	GLMSG::SNETPET_ADD_SKILLFACT_B NetMsgAddSkill;
	NetMsgAddSkill.sNATIVEID = m_sActiveSkillID_B;
	NetMsgAddSkill.emTYPE	 = pSkill->m_sAPPLY.emBASIC_TYPE;
	NetMsgAddSkill.fMVAR	 = sSKILL_DATA.fBASIC_VAR;
	NetMsgAddSkill.fAge		 = sSKILL_DATA.fLIFE;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgAddSkill);

	// ????? ???
	GLMSG::SNETPET_REQ_SKILLCHANGE_B_BRD NetMsgBRD;
	NetMsgBRD.dwGUID   = m_dwGUID;
	NetMsgBRD.sSkillID = pNetMsg->sSkillID;
	NetMsgBRD.dwTarID  = m_pOwner->m_dwGaeaID;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

	if( m_sActiveSkillID_B.wMainID != 26 )
	{
		CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_03, MID = %d, SID = %d", m_sActiveSkillID_B.wMainID, m_sActiveSkillID_B.wSubID );
	}

	// DB?? ??? ???? ????
	CSetPetSkill_B* pDbAction = new CSetPetSkill_B ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, true );
	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDBMan ) pDBMan->AddJob ( pDbAction );

	return S_OK;
}

HRESULT GLPetField::MsgChangeActiveSkill_C ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_SKILLCHANGE_C* pNetMsg = ( GLMSG::SNETPET_REQ_SKILLCHANGE_C* ) nmg;
	if ( !m_pOwner || !IsValid() ) return E_FAIL;
	if ( !m_bDualSkill || !m_bTripleSkill ) return E_FAIL;
	if ( pNetMsg->sSkillID != NATIVEID_NULL() && (pNetMsg->sSkillID == m_sActiveSkillID_A || pNetMsg->sSkillID == m_sActiveSkillID_B) ) return E_FAIL;

	if ( !CheckSkill ( pNetMsg->sSkillID ) && pNetMsg->sSkillID != NATIVEID_NULL() ) return E_FAIL;

	/* pet skill bug Juver 2017/06/27 */
	if ( !IsValid() && pNetMsg->bFromUI )
	{
		std::string strPlayerName = "";
		if( m_pOwner )	strPlayerName = m_pOwner->m_szName;
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write( LOG_TEXT_CONSOLE, "MsgChangeActiveSkill_C Attempting to change skill when pet is not active! Name:[%s] Skill:[%u~%u]",
			strPlayerName.c_str(), pNetMsg->sSkillID.wMainID, pNetMsg->sSkillID.wSubID );

		/*pet skill check, Juver, 2017/12/01 */
		CDebugSet::ToFileWithTime( "_petcheck.txt", "[%u]%s MsgChangeActiveSkill_C pet skill change on pet not valid skill:[%u~%u]",
			m_pOwner->m_dwCharID, m_pOwner->m_szName, pNetMsg->sSkillID.wMainID, pNetMsg->sSkillID.wSubID );

		return E_FAIL;
	}

	if ( m_sActiveSkillID_C != NATIVEID_NULL() )
	{
		if( m_sActiveSkillID_C.wMainID != 26 )
		{
			CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_01, MID = %d, SID = %d", m_sActiveSkillID_C.wMainID, m_sActiveSkillID_C.wSubID );
		}

		// DB?? ??? ???? ????
		/*dual pet skill, Juver, 2017/12/29 */
		PETSKILL sPetSkill( m_sActiveSkillID_C, 0 );
		CSetPetSkill_C* pDbAction = new CSetPetSkill_C ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, false );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );
	}

	// ???????
	if ( pNetMsg->sSkillID == NATIVEID_NULL() )
	{
		//	Memo :	??? ???????? ??????? ????????.
		//			???? ??????? ??????? ????? ??????? ???��?.
		if( m_sActiveSkillID_C == NATIVEID_NULL() )
			return S_OK;

		// ??????? ????? ???
		m_pOwner->m_sPETSKILLFACT_C.RESET ();
		RefreshPetItemProtection(m_pOwner);

		// ???????
		GLMSG::SNETPET_REMOVE_SKILLFACT_C NetMsgRemoveSkill;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_pOwner->m_dwClientID,&NetMsgRemoveSkill );

		// ????? ???
		GLMSG::SNETPET_REQ_SKILLCHANGE_C_BRD NetMsgBRD;
		NetMsgBRD.dwGUID   = m_dwGUID;
		NetMsgBRD.dwTarID  = m_pOwner->m_dwGaeaID;
		NetMsgBRD.sSkillID = pNetMsg->sSkillID;
		m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

		if( m_sActiveSkillID_C.wMainID != 26 )
		{
			CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_02, MID = %d, SID = %d", m_sActiveSkillID_C.wMainID, m_sActiveSkillID_C.wSubID );
		}

		// DB?? ??????? ????????? ????
		/*dual pet skill, Juver, 2017/12/29 */
		PETSKILL sPetSkill( m_sActiveSkillID_C, 0 );
		CSetPetSkill_C* pDbAction = new CSetPetSkill_C ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, false );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );

		m_sActiveSkillID_C = pNetMsg->sSkillID;

		return S_OK;
	}

	/*dual pet skill, Juver, 2017/12/29 */
	if ( !m_bDualSkill )
	{
		CDebugSet::ToFileWithTime( "_petcheck.txt", "[%u]%s MsgChangeActiveSkill_C attempt to change pet skill on non dual skill",
			m_pOwner->m_dwCharID, m_pOwner->m_szName );
		return E_FAIL;
	}

	m_sActiveSkillID_C = pNetMsg->sSkillID;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sActiveSkillID_C );
	if ( !pSkill )	return E_FAIL;

	PETSKILL_MAP_ITER iter = m_ExpSkills.find ( m_sActiveSkillID_C.dwID );
	if ( iter == m_ExpSkills.end() ) return E_FAIL;
	PETSKILL sPetSkill = (*iter).second;
	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[sPetSkill.wLevel];

	//AccountSkill ( m_sActiveSkillID );

	// ??????? ????? ??? ???????????...
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_PET_HEAL:
	case SKILL::EMFOR_PET_SUPPROT:
	case SKILL::EMFOR_PET_BACKUP_ATK:
	case SKILL::EMFOR_PET_BACKUP_DEF:
		break;

	case SKILL::EMFOR_PET_AUTOMEDISON:
		break;

	case SKILL::EMFOR_PET_PROTECTITEMS:
		m_pOwner->m_bProtectPutOnItem = true;
		break;

	case SKILL::EMFOR_PET_GETALLITEMS:
	case SKILL::EMFOR_PET_GETRAREITEMS:
	case SKILL::EMFOR_PET_GETPOTIONS:
	case SKILL::EMFOR_PET_GETMONEY:
	case SKILL::EMFOR_PET_GETSTONE:
		break;
	};

	// ??????? ????? ???
	m_pOwner->m_sPETSKILLFACT_C.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
	m_pOwner->m_sPETSKILLFACT_C.fMVAR = sSKILL_DATA.fBASIC_VAR;
	m_pOwner->m_sPETSKILLFACT_C.fAGE = sSKILL_DATA.fLIFE;
	m_pOwner->m_sPETSKILLFACT_C.sNATIVEID = m_sActiveSkillID_C;
	RefreshPetItemProtection(m_pOwner);

	// ????????? ???? ??? ???
	GLMSG::SNETPET_ADD_SKILLFACT_C NetMsgAddSkill;
	NetMsgAddSkill.sNATIVEID = m_sActiveSkillID_C;
	NetMsgAddSkill.emTYPE	 = pSkill->m_sAPPLY.emBASIC_TYPE;
	NetMsgAddSkill.fMVAR	 = sSKILL_DATA.fBASIC_VAR;
	NetMsgAddSkill.fAge		 = sSKILL_DATA.fLIFE;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgAddSkill);

	// ????? ???
	GLMSG::SNETPET_REQ_SKILLCHANGE_C_BRD NetMsgBRD;
	NetMsgBRD.dwGUID   = m_dwGUID;
	NetMsgBRD.sSkillID = pNetMsg->sSkillID;
	NetMsgBRD.dwTarID  = m_pOwner->m_dwGaeaID;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

	if( m_sActiveSkillID_C.wMainID != 26 )
	{
		CDebugSet::ToLogFile( "ERR : GLPetField::MsgChangeActiveSkill_03, MID = %d, SID = %d", m_sActiveSkillID_C.wMainID, m_sActiveSkillID_C.wSubID );
	}

	// DB?? ??? ???? ????
	CSetPetSkill_C* pDbAction = new CSetPetSkill_C ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, true );
	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDBMan ) pDBMan->AddJob ( pDbAction );

	return S_OK;
}

// Hold <-> Slot
HRESULT	GLPetField::MsgAccHoldExSlot ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_SLOT_EX_HOLD* pNetMsg = ( GLMSG::SNETPET_REQ_SLOT_EX_HOLD* ) nmg;
	
	GLMSG::SNETPET_REQ_SLOT_EX_HOLD_FB NetMsgFB;

	//	Note : ????????? ??? ???? ??? ???? ?????? ???? ?? ?? ????? ??.
	//
	if ( m_pOwner->IsACTION(GLAT_ATTACK) || m_pOwner->IsACTION(GLAT_SKILL) ) return E_FAIL;

	SITEMCUSTOM sHoldItemCustom = m_pOwner->GET_HOLD_ITEM ();
	SITEMCUSTOM	sSlotItemCustom = GetSlotitembySuittype ( pNetMsg->emSuit );

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem ( sHoldItemCustom.sNativeID );
	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );

	if ( !pHoldItem || !pSlotItem ) 
	{
		// ??????
		NetMsgFB.emFB = EMPET_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHoldItem->sBasicOp.emItemType != ITEM_SUIT )						return E_FAIL;

	if ( pHoldItem->sSuitOp.emSuit != SUIT_PET_A && pHoldItem->sSuitOp.emSuit != SUIT_PET_B )
	{
		// ??? ???????? ????
		NetMsgFB.emFB = EMPET_REQ_SLOT_EX_HOLD_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// ???? ??? ??????
	if ( pHoldItem->sSuitOp.emSuit != pSlotItem->sSuitOp.emSuit )
	{
		NetMsgFB.emFB = EMPET_REQ_SLOT_EX_HOLD_FB_NOMATCH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL; 
	}

	if ( !CheckSlotItem( pHoldItem->sBasicOp.sNativeID, pNetMsg->emSuit ) ) return E_FAIL;

	// ????? ???????? ????? ?????????
	SetSlotItem ( pNetMsg->emSuit, sHoldItemCustom );

	// ??????? ???????? ??? ???
	m_pOwner->HOLD_ITEM ( sSlotItemCustom );

	// ?????? ???
	NetMsgFB.emFB		 = EMPET_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	NetMsgFB.sItemCustom = m_PutOnItems[pNetMsg->emSuit];
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	// ??? ??????? ??? ???????? ??? ???? ?????? ???
	GLMSG::SNETPET_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGUID	  = m_dwGUID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = GetSlotitembySuittype ( pNetMsg->emSuit );
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB????
	
	return S_OK;
}

// Hold -> Slot
HRESULT	GLPetField::MsgAccHoldToSlot ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_HOLD_TO_SLOT* pNetMsg = ( GLMSG::SNETPET_REQ_HOLD_TO_SLOT* ) nmg;

	GLMSG::SNETPET_REQ_HOLD_TO_SLOT_FB NetMsgFB;

	//	Note : ????????? ??? ???? ??? ???? ?????? ???? ?? ?? ????? ??.
	//
	if ( m_pOwner->IsACTION(GLAT_ATTACK) || m_pOwner->IsACTION(GLAT_SKILL) ) return E_FAIL;

	SITEMCUSTOM sHoldItemCustom = m_pOwner->GET_HOLD_ITEM ();

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem ( sHoldItemCustom.sNativeID );

	if ( !pHoldItem ) 
	{
		// ??????
		NetMsgFB.emFB = EMPET_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pHoldItem->sBasicOp.emItemType != ITEM_SUIT )						return E_FAIL;

	if ( pHoldItem->sSuitOp.emSuit != SUIT_PET_A && pHoldItem->sSuitOp.emSuit != SUIT_PET_B )
	{
		// ??? ???????? ????
		NetMsgFB.emFB = EMPET_REQ_SLOT_EX_HOLD_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// ???? ??? ??????
	if ( pHoldItem->sSuitOp.emSuit != pNetMsg->emSuit )
	{
		NetMsgFB.emFB = EMPET_REQ_SLOT_EX_HOLD_FB_NOMATCH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL; 
	}

	if ( !CheckSlotItem( pHoldItem->sBasicOp.sNativeID, pNetMsg->emSuit ) ) return E_FAIL;

	// ????? ???????? ????? ?????????
	SetSlotItem ( pNetMsg->emSuit, sHoldItemCustom );

	// ????? ???????? ???????
	m_pOwner->RELEASE_HOLD_ITEM ();

	// ?????? ???
	NetMsgFB.emFB		 = EMPET_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	NetMsgFB.sItemCustom = GetSlotitembySuittype ( pNetMsg->emSuit );
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	// ??? ??????? ??? ???????? ??? ???? ?????? ???
	GLMSG::SNETPET_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGUID	  = m_dwGUID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = GetSlotitembySuittype ( pNetMsg->emSuit );
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB????
	
	return S_OK;
}

// Slot -> Hold
HRESULT	GLPetField::MsgAccSlotToHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_SLOT_TO_HOLD* pNetMsg = ( GLMSG::SNETPET_REQ_SLOT_TO_HOLD* ) nmg;
	
	GLMSG::SNETPET_REQ_SLOT_TO_HOLD_FB NetMsgFB;

	//	Note : ????????? ??? ???? ??? ???? ?????? ???? ?? ?? ????? ??.
	//
	if ( m_pOwner->IsACTION(GLAT_ATTACK) || m_pOwner->IsACTION(GLAT_SKILL) ) return E_FAIL;

	SITEMCUSTOM	sSlotItemCustom = GetSlotitembySuittype ( pNetMsg->emSuit );
	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );

	if ( !pSlotItem ) 
	{
		// ??????
		NetMsgFB.emFB = EMPET_REQ_SLOT_EX_HOLD_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// ?????? ???????? ??? ???
	m_pOwner->HOLD_ITEM ( sSlotItemCustom );

	// ?????? ???????? ???????.
	ReSetSlotItem ( pNetMsg->emSuit );

	// ?????? ???
	NetMsgFB.emFB		 = EMPET_REQ_SLOT_EX_HOLD_FB_OK;
	NetMsgFB.emSuit		 = pNetMsg->emSuit;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	// ??? ??????? ??? ???????? ??? ???? ?????? ???
	GLMSG::SNETPET_REQ_SLOT_EX_HOLD_BRD NetMsgBRD;
	NetMsgBRD.dwGUID	  = m_dwGUID;
	NetMsgBRD.emSuit	  = pNetMsg->emSuit;
	NetMsgBRD.sItemCustom = SITEMCUSTOM ( NATIVEID_NULL() );
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// Require DB????
	
	return S_OK;
}

HRESULT	GLPetField::MsgLearnSkill ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_LEARNSKILL* pNetMsg = ( GLMSG::SNETPET_REQ_LEARNSKILL* ) nmg;

	GLMSG::SNETPET_REQ_LEARNSKILL_FB NetMsgFB;
	SINVENITEM* pInvenItem(NULL);

	// ????? ??? ?????? ????
	if ( pNetMsg->bStorage )
	{
		if ( !m_pOwner->IsKEEP_STORAGE (pNetMsg->dwChannel) )
		{
			NetMsgFB.emFB = EMPET_REQ_LEARNSKILL_FB_INVALIDSTORAGE;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}

		pInvenItem = m_pOwner->m_cStorage[pNetMsg->dwChannel].FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
		if ( !pInvenItem )
		{
			NetMsgFB.emFB = EMPET_REQ_LEARNSKILL_FB_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}
	}
	else
	{
		pInvenItem = m_pOwner->m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
		if ( !pInvenItem )
		{
			NetMsgFB.emFB = EMPET_REQ_LEARNSKILL_FB_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}		
	}

	if ( m_pOwner->CheckCoolTime( pInvenItem->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );

	// ??? ??????? ????????
	if ( !pItem || pItem->sBasicOp.emItemType!=ITEM_PET_SKILL )
	{
		NetMsgFB.emFB = EMPET_REQ_LEARNSKILL_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SNATIVEID sSKILL_ID(pItem->sSkillBookOp.sSkill_ID.dwID);

	if ( ISLEARNED_SKILL( sSKILL_ID ) )
	{
		//	??? ?????? ???.
		NetMsgFB.emFB = EMPET_REQ_LEARNSKILL_FB_ALREADY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// ???????
	LEARN_SKILL ( sSKILL_ID );

	NetMsgFB.emFB = EMPET_REQ_LEARNSKILL_FB_OK;
	NetMsgFB.wPosX = pNetMsg->wPosX;
	NetMsgFB.wPosY = pNetMsg->wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	// ??? ????? ??? (?????)
	GLMSG::SNETPET_REQ_LEARNSKILL_BRD NetMsgBRD;
	NetMsgBRD.dwGUID = m_dwGUID;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	// ?????? ?????(?��???/???)
	if ( pNetMsg->bStorage ) m_pOwner->DoDrugStorageItem( pNetMsg->dwChannel, pNetMsg->wPosX, pNetMsg->wPosY );
	else					 m_pOwner->DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	// ?? ??? ?��?
	GLITEMLMT::GetInstance().ReqPetAction( m_dwPetID, pInvenItem->sItemCustom.sNativeID, EMPET_ACTION_SKILL, 0 );

	if( sSKILL_ID.wMainID != 26 )
	{
		CDebugSet::ToLogFile( "ERR : GLPetField::MsgLearnSkill, MID = %d, SID = %d",  
																sSKILL_ID.wMainID,
																sSKILL_ID.wSubID );
	}

	// DB ????
	/*dual pet skill, Juver, 2017/12/29 */
	PETSKILL sPetSkill( sSKILL_ID, 0 );
	CSetPetSkill_A* pDbAction = new CSetPetSkill_A ( m_pOwner->m_dwCharID, m_dwPetID, sPetSkill, false );
	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDBMan ) pDBMan->AddJob ( pDbAction );

	return S_OK;
}

HRESULT	GLPetField::MsgRemoveSlotItem ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_REMOVE_SLOTITEM* pNetMsg = ( GLMSG::SNETPET_REQ_REMOVE_SLOTITEM* ) nmg;

	WORD wPosX(0), wPosY(0);
	SITEMCUSTOM	sSlotItemCustom = GetSlotitembySuittype ( pNetMsg->emSuit );

	SITEM* pSlotItem = GLItemMan::GetInstance().GetItem ( sSlotItemCustom.sNativeID );
	if ( !pSlotItem ) 
	{
		// ??? ????
		return E_FAIL;
	}

	BOOL bOk = m_pOwner->m_cInventory.FindInsrtable ( pSlotItem->sBasicOp.wInvenSizeX, pSlotItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
	if ( !bOk )
	{
		//	?��??? ????????.
		return E_FAIL;
	}

	// ?��??? ???
	m_pOwner->m_cInventory.InsertItem ( sSlotItemCustom, wPosX, wPosY );

	// ????????? ????
	ReSetSlotItem ( pNetMsg->emSuit );

	GLMSG::SNETPET_REQ_REMOVE_SLOTITEM_FB NetMsgFB;
	NetMsgFB.emSuit = pNetMsg->emSuit;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	// ????????? ????? ???
	GLMSG::SNETPET_REQ_REMOVE_SLOTITEM_BRD NetMsgBRD;
	NetMsgBRD.dwGUID = m_dwGUID;
	NetMsgBRD.emSuit = pNetMsg->emSuit;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );

	return S_OK;
}

HRESULT GLPetField::MsgPetSkinPackItem ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_SKINPACKOPEN *pNetMsg = (GLMSG::SNETPET_SKINPACKOPEN *)nmg;
	GLMSG::SNETPET_SKINPACKOPEN_FB NetMsgFB;
    size_t i;

	if ( !m_pOwner->VALID_HOLD_ITEM() )							return S_FALSE;

	SITEMCUSTOM& sHOLDITEM = m_pOwner->m_PutOnItems[SLOT_HOLD];
	SITEM* pHold = GLItemMan::GetInstance().GetItem ( sHOLDITEM.sNativeID );

	SINVENITEM* pInvenItem = m_pOwner->m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )									return E_FAIL;
	if ( pInvenItem->sItemCustom.dwPetID != m_dwPetID )	return E_FAIL;

	if ( !pHold || pHold->sBasicOp.emItemType != ITEM_PET_SKIN_PACK || !pInvenItem || pHold->sBasicOp.sNativeID != pNetMsg->sItemId )										
	{
		NetMsgFB.emFB = EMPET_PETSKINPACKOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}	

	if ( m_pOwner->CheckCoolTime( pHold->sBasicOp.sNativeID ) ) return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sBasicOp.emItemType != ITEM_PET_CARD  )
	{
		NetMsgFB.emFB = EMPET_PETSKINPACKOPEN_FB_PETCARD_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( !pHold->sPetSkinPack.VALID() )
	{
		NetMsgFB.emFB = EMPET_PETSKINPACKOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	float fNowRate = seqrandom::getpercent();
	float fCurRate = 0.0f;
	for( i = 0; i < pHold->sPetSkinPack.vecPetSkinData.size(); i++ )
	{
		float fPreRate = fCurRate;
		fCurRate += pHold->sPetSkinPack.vecPetSkinData[i].fRate;

		if( ( fPreRate <= fNowRate ) && ( fNowRate < fCurRate ) )
			break;
		
	}

	m_sPetSkinPackData.Init();
	m_sPetSkinPackData.bUsePetSkinPack = TRUE;
	m_sPetSkinPackData.sMobID		   = pHold->sPetSkinPack.vecPetSkinData[i].sMobID;
	m_sPetSkinPackData.fScale		   = pHold->sPetSkinPack.vecPetSkinData[i].fScale;	
	m_sPetSkinPackData.dwPetSkinTime   = pHold->sPetSkinPack.dwPetSkinTime;
	m_sPetSkinPackData.startTime	   = CTime::GetCurrentTime();

	pInvenItem->sItemCustom.tBORNTIME = m_sPetSkinPackData.startTime.GetTime();
	pInvenItem->sItemCustom.tDISGUISE = pHold->sPetSkinPack.dwPetSkinTime;

	int nScale = (int)(m_sPetSkinPackData.fScale * 100.0f);

	CPetSkinPack* pDbAction = new CPetSkinPack ( m_pOwner->m_dwCharID, m_dwPetID, m_sPetSkinPackData.sMobID.wMainID, m_sPetSkinPackData.sMobID.wSubID,
												 nScale, m_sPetSkinPackData.dwPetSkinTime );
	GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
	if ( pDBMan ) pDBMan->AddJob ( pDbAction );

	// ?? ??? ?��?
	GLITEMLMT::GetInstance().ReqPetAction( m_dwPetID, pInvenItem->sItemCustom.sNativeID, EMPET_ACTION_PETSKINPACK, 0 );

	//	?????? ?????? ????.
//	m_pOwner->RELEASE_HOLD_ITEM ();
	m_pOwner->DoDrugSlotItem (SLOT_HOLD );

	NetMsgFB.emFB			  = EMPET_PETSKINPACKOPEN_FB_OK;
	NetMsgFB.sPetSkinPackData = m_sPetSkinPackData;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsgFB);

	//	[??????] ?? ????? ?????? ????.
//	GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
//	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetMsg_ReleaseHold);	

	// ???? ??? sItemCustom ??????? ??????.
	GLMSG::SNET_INVEN_ITEM_UPDATE NetItemUpdate;
	NetItemUpdate.wPosX = pNetMsg->wPosX;
	NetItemUpdate.wPosY = pNetMsg->wPosY;
	NetItemUpdate.sItemCustom = pInvenItem->sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_pOwner->m_dwClientID,&NetItemUpdate);

	GLMSG::SNETPET_SKINPACKOPEN_BRD NetMsgBRD;
	NetMsgBRD.dwGUID		   = m_dwGUID;
	NetMsgBRD.sPetSkinPackData = m_sPetSkinPackData;
	m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* )&NetMsgBRD );


	return S_OK;
}

void GLPetField::MsgProcess ( NET_MSG_GENERIC* nmg )
{
	switch ( nmg->nType )
	{
	case NET_MSG_PET_REQ_GOTO:											
		MsgGoto ( nmg );
		break;

	case NET_MSG_PET_REQ_STOP:
		MsgStop ( nmg );
		break;

	case NET_MSG_PET_REQ_UPDATE_MOVE_STATE:
		MsgUpdateMoveState ( nmg );
		break;

		/*dual pet skill, Juver, 2017/12/27 */
	case NET_MSG_PET_REQ_SKILLCHANGE_A:
		MsgChangeActiveSkill_A ( nmg );
		break;

		/*dual pet skill, Juver, 2017/12/27 */
	case NET_MSG_PET_REQ_SKILLCHANGE_B:
		MsgChangeActiveSkill_B ( nmg );
		break;
	case NET_MSG_PET_REQ_SKILLCHANGE_C:
		MsgChangeActiveSkill_C ( nmg );
		break;

	case NET_MSG_PET_REQ_RENAME:
		MsgRename ( nmg );
		break;

	case NET_MSG_PET_REQ_RENAME_FROMDB_FB:
		RenameFeedBack ( nmg );
		break;

	case NET_MSG_PET_REQ_CHANGE_COLOR:
		MsgChangeColor ( nmg );
		break;
	case NET_MSG_PET_REQ_CHANGE_STYLE:
		MsgChangeStyle ( nmg );
		break;

	case NET_MSG_PET_REQ_SLOT_EX_HOLD:
		MsgAccHoldExSlot ( nmg );
		break;

	case NET_MSG_PET_REQ_HOLD_TO_SLOT:
		MsgAccHoldToSlot ( nmg );
		break;

	case NET_MSG_PET_REQ_SLOT_TO_HOLD:
		MsgAccSlotToHold ( nmg );
		break;

	case NET_MSG_PET_REQ_LEARNSKILL:
		MsgLearnSkill ( nmg );
		break;

	case NET_MSG_PET_REQ_FUNNY:
		{
			GLMSG::SNETPET_REQ_FUNNY* pNetMsg = ( GLMSG::SNETPET_REQ_FUNNY* ) nmg;
			GLMSG::SNETPET_REQ_FUNNY_BRD NetMsgBRD;
			NetMsgBRD.dwGUID = m_dwGUID;
			NetMsgBRD.wFunny = pNetMsg->wFunny;
			m_pOwner->SendMsgViewAround ( ( NET_MSG_GENERIC* ) &NetMsgBRD );

			m_wAniSub = pNetMsg->wFunny;
			SetSTATE ( EM_PETACT_FUNNY );
		}
		break;

	case NET_MSG_PET_REMOVE_SLOTITEM:
		MsgRemoveSlotItem ( nmg );
		break;

	case NET_MSG_PET_PETSKINPACKOPEN:
		MsgPetSkinPackItem ( nmg );
		break;

	default:
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write (LOG_CONSOLE,
			                    "[WARNING]GLPetField::MsgProcess Illigal Message(%d)",
			                    nmg->nType);
		break;
	};
}

/*dual pet skill, Juver, 2017/12/27 */
/*enable pet skill at pet creation, Juver, 2017/12/13 */
void GLPetField::ChangePetSKill_A( SNATIVEID sidSkill )
{
	if ( sidSkill == NATIVEID_NULL() )	return; 
	
	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( sidSkill );
	if ( !pSkill )	return;

	PETSKILL_MAP_ITER iter = m_ExpSkills.find ( sidSkill.dwID );
	if ( iter == m_ExpSkills.end() ) return;

	m_sActiveSkillID_A = sidSkill;

	PETSKILL sPetSkill = (*iter).second;
	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[sPetSkill.wLevel];

	// ??????? ????? ??? ???????????...
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_PET_HEAL:
	case SKILL::EMFOR_PET_SUPPROT:
	case SKILL::EMFOR_PET_BACKUP_ATK:
	case SKILL::EMFOR_PET_BACKUP_DEF:
		break;

	case SKILL::EMFOR_PET_AUTOMEDISON:
		break;

	case SKILL::EMFOR_PET_PROTECTITEMS:
		m_pOwner->m_bProtectPutOnItem = true;
		break;

	case SKILL::EMFOR_PET_GETALLITEMS:
	case SKILL::EMFOR_PET_GETRAREITEMS:
	case SKILL::EMFOR_PET_GETPOTIONS:
	case SKILL::EMFOR_PET_GETMONEY:
	case SKILL::EMFOR_PET_GETSTONE:
		break;
	};

	// ??????? ????? ???
	m_pOwner->m_sPETSKILLFACT_A.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
	m_pOwner->m_sPETSKILLFACT_A.fMVAR = sSKILL_DATA.fBASIC_VAR;
	m_pOwner->m_sPETSKILLFACT_A.fAGE = sSKILL_DATA.fLIFE;
	m_pOwner->m_sPETSKILLFACT_A.sNATIVEID = m_sActiveSkillID_A;
}

/*dual pet skill, Juver, 2017/12/27 */
/*enable pet skill at pet creation, Juver, 2017/12/13 */
void GLPetField::ChangePetSKill_B( SNATIVEID sidSkill )
{
	if ( sidSkill == NATIVEID_NULL() )	return; 

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( sidSkill );
	if ( !pSkill )	return;

	PETSKILL_MAP_ITER iter = m_ExpSkills.find ( sidSkill.dwID );
	if ( iter == m_ExpSkills.end() ) return;

	m_sActiveSkillID_B = sidSkill;

	PETSKILL sPetSkill = (*iter).second;
	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[sPetSkill.wLevel];

	// ??????? ????? ??? ???????????...
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_PET_HEAL:
	case SKILL::EMFOR_PET_SUPPROT:
	case SKILL::EMFOR_PET_BACKUP_ATK:
	case SKILL::EMFOR_PET_BACKUP_DEF:
		break;

	case SKILL::EMFOR_PET_AUTOMEDISON:
		break;

	case SKILL::EMFOR_PET_PROTECTITEMS:
		m_pOwner->m_bProtectPutOnItem = true;
		break;

	case SKILL::EMFOR_PET_GETALLITEMS:
	case SKILL::EMFOR_PET_GETRAREITEMS:
	case SKILL::EMFOR_PET_GETPOTIONS:
	case SKILL::EMFOR_PET_GETMONEY:
	case SKILL::EMFOR_PET_GETSTONE:
		break;
	};

	// ??????? ????? ???
	m_pOwner->m_sPETSKILLFACT_B.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
	m_pOwner->m_sPETSKILLFACT_B.fMVAR = sSKILL_DATA.fBASIC_VAR;
	m_pOwner->m_sPETSKILLFACT_B.fAGE = sSKILL_DATA.fLIFE;
	m_pOwner->m_sPETSKILLFACT_B.sNATIVEID = m_sActiveSkillID_B;
}

void GLPetField::ChangePetSKill_C( SNATIVEID sidSkill )
{
	if ( !m_bDualSkill || !m_bTripleSkill || !m_pOwner ) return;
	if ( sidSkill == m_sActiveSkillID_A || sidSkill == m_sActiveSkillID_B ) return;
	if ( sidSkill == NATIVEID_NULL() )	return;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( sidSkill );
	if ( !pSkill )	return;

	PETSKILL_MAP_ITER iter = m_ExpSkills.find ( sidSkill.dwID );
	if ( iter == m_ExpSkills.end() ) return;

	m_sActiveSkillID_C = sidSkill;

	PETSKILL sPetSkill = (*iter).second;
	SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[sPetSkill.wLevel];

	// ??????? ????? ??? ???????????...
	switch ( pSkill->m_sAPPLY.emBASIC_TYPE )
	{
	case SKILL::EMFOR_PET_HEAL:
	case SKILL::EMFOR_PET_SUPPROT:
	case SKILL::EMFOR_PET_BACKUP_ATK:
	case SKILL::EMFOR_PET_BACKUP_DEF:
		break;

	case SKILL::EMFOR_PET_AUTOMEDISON:
		break;

	case SKILL::EMFOR_PET_PROTECTITEMS:
		m_pOwner->m_bProtectPutOnItem = true;
		break;

	case SKILL::EMFOR_PET_GETALLITEMS:
	case SKILL::EMFOR_PET_GETRAREITEMS:
	case SKILL::EMFOR_PET_GETPOTIONS:
	case SKILL::EMFOR_PET_GETMONEY:
	case SKILL::EMFOR_PET_GETSTONE:
		break;
	};

	// ??????? ????? ???
	m_pOwner->m_sPETSKILLFACT_C.emTYPE = pSkill->m_sAPPLY.emBASIC_TYPE;
	m_pOwner->m_sPETSKILLFACT_C.fMVAR = sSKILL_DATA.fBASIC_VAR;
	m_pOwner->m_sPETSKILLFACT_C.fAGE = sSKILL_DATA.fLIFE;
	m_pOwner->m_sPETSKILLFACT_C.sNATIVEID = m_sActiveSkillID_C;
	RefreshPetItemProtection(m_pOwner);
}

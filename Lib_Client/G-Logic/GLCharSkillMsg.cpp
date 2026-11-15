#include "stdafx.h"
#include <stddef.h>
#include "./GLChar.h"
#include "./GLCharacter.h"
#include "./GLGaeaServer.h"
#include "RanLife/RanLifePartyBuffField.h"
#include "./GLSchoolFreePK.h"
#include "GLClubDeathMatch.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "GLPVPTyrannyField.h"  

/*school wars, Juver, 2018/01/19 */
#include "GLPVPSchoolWarsField.h"  

/*pvp capture the flag, Juver, 2018/01/31 */
#include "GLPVPCaptureTheFlagField.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
#include "_PVPFreePK/GLPVPFreePKField.h"
/////////////////////////////////////////////////////////////////////////////

/*ufdev emperium 22-07-69*/
#include "./GLPVPEmperiumField.h"

#include "RANPARAM.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

HRESULT GLChar::MsgReqLearnSkill ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNETPC_REQ_LEARNSKILL *pNetMsg = (GLMSG::SNETPC_REQ_LEARNSKILL *) nmg;

	SINVENITEM* pInvenItem = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )	return E_FAIL;

	if ( CheckCoolTime( pInvenItem->sItemCustom.sNativeID ) )	return S_FALSE;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sBasicOp.emItemType!=ITEM_SKILL )	return E_FAIL;

	SNATIVEID sSKILL_ID = pItem->sSkillBookOp.sSkill_ID;

	if ( ISLEARNED_SKILL(sSKILL_ID) )
	{
		//	????? ?????? ???.
		GLMSG::SNETPC_REQ_LEARNSKILL_FB	NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK = EMSKILL_LEARN_ALREADY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	EMSKILL_LEARNCHECK emSKILL_LEARNCHECK = CHECKLEARNABLE_SKILL(sSKILL_ID);
	if ( emSKILL_LEARNCHECK!=EMSKILL_LEARN_OK )
	{
		//	??? ???? ??? ?????? ???????? ????????.
		GLMSG::SNETPC_REQ_LEARNSKILL_FB	NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK = emSKILL_LEARNCHECK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	//	Note : ??? ??????.
	//
	LEARN_SKILL(sSKILL_ID);

	//	Note : ??? ???????? ???? ????? ???? ????.
	//
	QuestStartFromGetSKILL ( sSKILL_ID );

	//	Note : ????? ?????? ????.
	//
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY, true );

	//	??? ???? ????.
	GLMSG::SNETPC_REQ_LEARNSKILL_FB	NetMsgFB;
	NetMsgFB.skill_id = sSKILL_ID;
	NetMsgFB.emCHECK = EMSKILL_LEARN_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	//	??? ??? ????? ????? ???????.
	GLMSG::SNETPC_UPDATE_SKP NetMsgSkp;
	NetMsgSkp.dwSkillPoint = m_dwSkillPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgSkp );

	//	Note : passive skill ?? ???? ??????? ??????? ????????? ???????????? ?????.
	//
	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( sSKILL_ID );
	if ( !pSkill ) return E_FAIL;

	if ( pSkill->m_sBASIC.emROLE == SKILL::EMROLE_PASSIVE )
	{
		GLMSG::SNETPC_UPDATE_PASSIVE_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;
		NetMsgBrd.sSKILL_DATA = m_sSUM_PASSIVE;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );
	}

	return S_OK;
}

//LearnSkill
// LearnSkill (No-Scroll)
HRESULT GLChar::MsgReqLearnSkillNonInven ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNETPC_REQ_LEARNSKILL_NONINVEN* pNetMsg =
		(GLMSG::SNETPC_REQ_LEARNSKILL_NONINVEN*) nmg;

	// skill id ???? client ??????
	SNATIVEID sSKILL_ID = pNetMsg->sSKILLID;

	// ===== ???????? No-Scroll ???? Config.ini =====
	if ( !RANPARAM::bLearnSkillNoScroll )
	{
		GLMSG::SNETPC_REQ_LEARNSKILL_NONINVEN_FB NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK  = EMSKILL_LEARN_TJ; // ????????? EMSKILL_LEARN_UNKNOWN ??????????????????
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		return E_FAIL;
	}

	// ===== ?????????????????? =====
	if ( ISLEARNED_SKILL( sSKILL_ID ) )
	{
		GLMSG::SNETPC_REQ_LEARNSKILL_NONINVEN_FB NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK  = EMSKILL_LEARN_ALREADY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		return E_FAIL;
	}

	// ===== ????????????????? =====
	EMSKILL_LEARNCHECK emSKILL_LEARNCHECK = CHECKLEARNABLE_SKILL( sSKILL_ID );
	if ( emSKILL_LEARNCHECK != EMSKILL_LEARN_OK )
	{
		GLMSG::SNETPC_REQ_LEARNSKILL_NONINVEN_FB NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK  = emSKILL_LEARNCHECK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		return E_FAIL;
	}

	// ===== ???????????????????? =====
	LEARN_SKILL_NONSCROLL( sSKILL_ID );

	// ===== ?????? =====
	{
		GLMSG::SNETPC_REQ_LEARNSKILL_NONINVEN_FB NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK  = EMSKILL_LEARN_OK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
	}

	// ===== ???? Skill Point =====
	{
		GLMSG::SNETPC_UPDATE_SKP NetMsgSkp;
		NetMsgSkp.dwSkillPoint = m_dwSkillPoint;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgSkp );
	}

	// ===== ??????? (???? no-scroll ????????/????????) =====
	{
		GLMSG::SNETPC_UPDATE_MONEYTYPE NetMsgMoney;
		NetMsgMoney.lnGold = m_lnMoney;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );
	}

	// ===== Passive broadcast =====
	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData( sSKILL_ID );
	if ( !pSkill ) return E_FAIL;

	if ( pSkill->m_sBASIC.emROLE == SKILL::EMROLE_PASSIVE )
	{
		GLMSG::SNETPC_UPDATE_PASSIVE_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;
		NetMsgBrd.sSKILL_DATA = m_sSUM_PASSIVE;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );
	}

	return S_OK;
}


HRESULT GLChar::MsgReqSkillUp ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNETPC_REQ_SKILLUP *pNetMsg = (GLMSG::SNETPC_REQ_SKILLUP *) nmg;

	EMSKILL_LEARNCHECK emSKILL_LVLUPCHECK = EMSKILL_LEARN_UNKNOWN;
	SCHARSKILL* pCHARSKILL = GETLEARNED_SKILL(pNetMsg->skill_id);
	if ( !pCHARSKILL )
	{
		//	?????????? ????? ?? ?? ???? ???.
		return E_FAIL;
	}

	emSKILL_LVLUPCHECK = CHECKLEARNABLE_SKILL(pNetMsg->skill_id);
	if ( emSKILL_LVLUPCHECK!=EMSKILL_LEARN_OK )
	{
		//	???? ?????? ??????????. FB ???????.
		GLMSG::SNETPC_REQ_SKILLUP_FB	NetMsgFB;
		NetMsgFB.sSkill.sNativeID = pNetMsg->skill_id;
		NetMsgFB.emCHECK = emSKILL_LVLUPCHECK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		return E_FAIL;
	}

	//	Note : ??? LEVEL UP.
	//
	WORD wToLevel = pCHARSKILL->wLevel + 1;
	LVLUP_SKILL ( pNetMsg->skill_id, wToLevel );

	//	????. FB ???????.
	GLMSG::SNETPC_REQ_SKILLUP_FB	NetMsgFB;
	
	NetMsgFB.sSkill.sNativeID = pNetMsg->skill_id;
	NetMsgFB.sSkill.wLevel = wToLevel;
	NetMsgFB.emCHECK = EMSKILL_LEARN_OK;

	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	GLMSG::SNETPC_UPDATE_MONEYTYPE NetMsgMoney;
	NetMsgMoney.lnGold = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );

	//	??? ??? ????? ????? ???????.
	GLMSG::SNETPC_UPDATE_SKP NetMsgSkp;
	NetMsgSkp.dwSkillPoint = m_dwSkillPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgSkp );

	//	Note : passive skill ?? ???? ??????? ??????? ????????? ???????????? ?????.
	//
	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( pNetMsg->skill_id );
	if ( !pSkill ) return E_FAIL;

	if ( pSkill->m_sBASIC.emROLE == SKILL::EMROLE_PASSIVE )
	{
		GLMSG::SNETPC_UPDATE_PASSIVE_BRD NetMsgBrd;
		NetMsgBrd.dwGaeaID = m_dwGaeaID;
		NetMsgBrd.sSKILL_DATA = m_sSUM_PASSIVE;
		SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );
	}

	return S_OK;
}

BOOL GLChar::TryRanLifeAutoLearnSkill ( SNATIVEID skillID )
{
	if (!IsRanLifePersistent() || !IsValidBody() ||
		ISLEARNED_SKILL(skillID) ||
		CHECKLEARNABLE_SKILL(skillID) != EMSKILL_LEARN_OK) return FALSE;

	PGLSKILL skill = GLSkillMan::GetInstance().GetData(skillID);
	if (!skill) return FALSE;
	const DWORD cost = skill->m_sLEARN.sLVL_STEP[0].dwSKP;
	const DWORD before = m_dwSkillPoint;
	LEARN_SKILL_NONSCROLL(skillID);
	if (!ISLEARNED_SKILL(skillID)) return FALSE;

	// The legacy no-scroll primitive does not debit points. Persistent RanLife
	// characters pay the normal level-0 requirement after a successful insert.
	m_dwSkillPoint = before >= cost ? before - cost : 0;
	if (skill->m_sBASIC.emROLE == SKILL::EMROLE_PASSIVE)
	{
		GLMSG::SNETPC_UPDATE_PASSIVE_BRD update;
		update.dwGaeaID = m_dwGaeaID;
		update.sSKILL_DATA = m_sSUM_PASSIVE;
		SendMsgViewAround((NET_MSG_GENERIC*)&update);
	}
	return TRUE;
}

/*ufdev damage skill v.2*/
bool GLChar::IsSkillTargetInRange ( const GLSKILL* pSkill, WORD wSkillLevel, GLACTOR* pTARGET, WORD wTargetIdx,
	D3DXVECTOR3& vTarOrigin, D3DXVECTOR3& vTarOriginAngle, const D3DXVECTOR3& vSkillTarPos ) const
{
	if ( !pSkill || !pTARGET )	return false;

	const SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[wSkillLevel];
	WORD wAttackRange = 0;
	WORD wAttackAbleDis = 0;
	WORD wRangeAllowance = 10;
	if ( pTARGET->IsAction(GLAT_MOVE) )	wRangeAllowance += 15;

	float fDist = 0.0f;
	D3DXVECTOR3 vTarPos(0,0,0);

	if ( wTargetIdx == 0 )
	{
		vTarOrigin = pTARGET->GetPosition();
		vTarOriginAngle = pTARGET->GetPosition() - GetPosition();
	}

	D3DXVECTOR3 vTarDir = pTARGET->GetPosition() - GetPosition();
	float fDir = DXGetThetaYFromDirection ( vTarDir, vTarOriginAngle );

	vTarPos = pTARGET->GetPosition();
	fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
	wAttackRange = pTARGET->GetBodyRadius() + GETBODYRADIUS() + GETSKILLRANGE_TAR(*pSkill) + 4;
	wAttackAbleDis = wAttackRange + wRangeAllowance;

	switch ( pSkill->m_sBASIC.emIMPACT_TAR )
	{
	case TAR_SELF:
		if ( pSkill->m_sBASIC.emIMPACT_REALM == REALM_ZONE )
		{
			fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
			wAttackRange = GETBODYRADIUS() + GETSKILLRANGE_APPLY(*pSkill,wSkillLevel) + 4;
			wAttackAbleDis = wAttackRange + wRangeAllowance;
		}
		break;

	case TAR_SPEC:
		switch ( pSkill->m_sBASIC.emIMPACT_REALM )
		{
		case REALM_ZONE:
			if ( wTargetIdx == 0 )
			{
				fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
				wAttackRange = pTARGET->GetBodyRadius() + GETBODYRADIUS() + GETSKILLRANGE_TAR(*pSkill) + 4;
				wAttackAbleDis = wAttackRange + wRangeAllowance;
			}
			else
			{
				fDist = D3DXVec3Length ( &D3DXVECTOR3(vTarOrigin-vTarPos) );
				wAttackRange = GETBODYRADIUS() + GETSKILLRANGE_APPLY(*pSkill,wSkillLevel) + 4;
				wAttackAbleDis = wAttackRange + wRangeAllowance;
			}
			break;

		case REALM_FANWIZE:
			fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
			wAttackRange = pTARGET->GetBodyRadius() + GETBODYRADIUS() + GETSKILLRANGE_APPLY(*pSkill,wSkillLevel) + 4;
			wAttackAbleDis = wAttackRange + wRangeAllowance;
			if ( sSKILL_DATA.wAPPLYANGLE != 0 && sSKILL_DATA.wAPPLYANGLE != 360 )
			{
				const float fApplyAngle = D3DXToRadian(sSKILL_DATA.wAPPLYANGLE) / 2.0f;
				if ( fabs(fDir) > fApplyAngle )	wAttackAbleDis = 0;
			}
			break;
		}
		break;

	case TAR_SELF_TOSPEC:
		if ( pSkill->m_sBASIC.emIMPACT_SIDE == SIDE_ENEMY )
		{
			fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-vTarPos) );
			wAttackRange = pTARGET->GetBodyRadius() + GETBODYRADIUS() + GETSKILLRANGE_APPLY(*pSkill,wSkillLevel) + 4;
			wAttackAbleDis = wAttackRange + wRangeAllowance;
		}
		break;

	case TAR_ZONE:
		switch ( pSkill->m_sBASIC.emIMPACT_SIDE )
		{
		case SIDE_OUR:
		case SIDE_ANYBODY:
			fDist = D3DXVec3Length ( &D3DXVECTOR3(vSkillTarPos-vTarPos) );
			wAttackRange = GETBODYRADIUS() + GETSKILLRANGE_APPLY(*pSkill,wSkillLevel) + 4;
			wAttackAbleDis = wAttackRange + wRangeAllowance;
			break;
		case SIDE_ENEMY:
			fDist = D3DXVec3Length ( &D3DXVECTOR3(vSkillTarPos-vTarPos) );
			wAttackRange = GETSKILLRANGE_APPLY(*pSkill,wSkillLevel) + 4;
			wAttackAbleDis = wAttackRange + wRangeAllowance;
			break;
		}
		break;
	}

	return ( fDist <= wAttackAbleDis );
}

static bool IsValidSkillRequestPacket(const NET_MSG_GENERIC* nmg)
{
	if ( !nmg ) return false;
	const DWORD targetOffset = static_cast<DWORD>(offsetof(GLMSG::SNETPC_REQ_SKILL,sTARGET_IDS));
	const DWORD fullSize = static_cast<DWORD>(sizeof(GLMSG::SNETPC_REQ_SKILL));
	// Client ADDTARGET/CALCSIZE sends only the populated target entries.
	// Validate the fixed prefix before reading its target count.
	if ( nmg->dwSize < targetOffset || nmg->dwSize > fullSize ) return false;
	const GLMSG::SNETPC_REQ_SKILL* request =
		static_cast<const GLMSG::SNETPC_REQ_SKILL*>(static_cast<const void*>(nmg));
	if ( request->wTARGET_NUM > EMTARGET_NET ) return false;
	const DWORD compactSize = targetOffset +
		static_cast<DWORD>(sizeof(STARID)) * request->wTARGET_NUM;
	// Preserve full-size internal AI requests and legacy full-size clients.
	return nmg->dwSize == compactSize || nmg->dwSize == fullSize;
}

HRESULT GLChar::MsgReqSkill ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidSkillRequestPacket(nmg) ) return E_FAIL;
	GLMSG::SNETPC_REQ_SKILL *pNetMsg = (GLMSG::SNETPC_REQ_SKILL *) nmg;
	// Keep the accepted cast's immutable target/hit list until its native hits finish.
	// Reject before movement, target mutation, PreStrikeProc or MP/cooldown charge.
	if ( IsACTION(GLAT_SKILL) && !m_sHITARRAY.empty() )
	{
		GLMSG::SNETPC_REQ_SKILL_FB feedback;
		feedback.emSKILL_FB = EMSKILL_DELAYTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &feedback);
		return E_FAIL;
	}

	if ( m_actorMove.PathIsActive() )									m_actorMove.Stop();

	if ( !IsValidBody() )												return E_FAIL;
	if ( m_pLandMan && m_pLandMan->IsPeaceZone() )
	{
		// The three school maps are peace maps for PvP, but their outer
		// grounds contain normal PvE mobs. A bound RanLife actor may cast at
		// its authoritative mob target; every PC target remains prohibited.
		const bool bRanLifeMob = IsRanLifePersistent() &&
			pNetMsg->wTARGET_NUM > 0 &&
			pNetMsg->sTARGET_IDS[0].GETCROW() == CROW_MOB &&
			m_pGLGaeaServer && m_pGLGaeaServer->ValidateRanLifeHit(
				*this, pNetMsg->sTARGET_IDS[0].GETID()) != FALSE;
		const bool bRanLifeSelfBuff = pNetMsg->wTARGET_NUM==1 &&
			pNetMsg->sTARGET_IDS[0].GETCROW()==CROW_PC &&
			pNetMsg->sTARGET_IDS[0].GETID()==m_dwGaeaID &&
			CanUseRanLifeSelfBuff(pNetMsg->skill_id)!=FALSE;
		const bool bRanLifePartyBuff = m_pGLGaeaServer &&
			RanLife::IsHunterPartyBuffRequest(*m_pGLGaeaServer,*this,*pNetMsg);
		if ( !bRanLifeMob && !bRanLifeSelfBuff && !bRanLifePartyBuff ) return E_FAIL;
		if (bRanLifeMob)
		{
			if ( pNetMsg->wTARGET_NUM > EMTARGET_NET ) return E_FAIL;
			for ( WORD i=0; i<pNetMsg->wTARGET_NUM; ++i )
				if ( pNetMsg->sTARGET_IDS[i].GETCROW() != CROW_MOB ) return E_FAIL;
		}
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

	SNATIVEID skill_id = pNetMsg->skill_id;

	const PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( skill_id.wMainID, skill_id.wSubID );
	if ( !pSkill )	return E_FAIL;

	SCHARSKILL* sSkill = GETLEARNED_SKILL( skill_id );
	if( !sSkill )														return E_FAIL;

	if ( pNetMsg->bDefenseSkill )
	{
		if ( pNetMsg->skill_id != m_sDefenseSkill.m_dwSkillID ) return E_FAIL;
		if ( !m_bDefenseSkill ) return E_FAIL;
	}

	const SKILL::SEXT_DATA &sEXT_DATA = pSkill->m_sEXT_DATA;

	GLCONST_CHARCLASS &ConstCharClass = GLCONST_CHAR::cCONSTCLASS[m_CHARINDEX];
	VECANIATTACK &vecAniAttack = ConstCharClass.m_ANIMATION[sEXT_DATA.emANIMTYPE][sEXT_DATA.emANISTYPE];
	if ( vecAniAttack.empty() )
	{
		DEBUGMSG_WRITE ( _T("Can't find skill animation. char[%d] animation[%d][%d]"),
			             m_CHARINDEX,
						 sEXT_DATA.emANIMTYPE,
						 sEXT_DATA.emANISTYPE );
		return E_FAIL;
	}

	const SANIATTACK &sAniAttack = vecAniAttack[0];
	WORD wStrikeNum = sAniAttack.m_wDivCount;
	if ( wStrikeNum==0 )
	{
		DEBUGMSG_WRITE ( _T("Can't find target position of skill animation. char[%d] animation[%d][%d]"),
			             m_CHARINDEX,
						 sEXT_DATA.emANIMTYPE,
						 sEXT_DATA.emANISTYPE );
		return E_FAIL;
	}

	EMSKILLCHECK emCHECK = GLCHARLOGIC::CHECHSKILL ( skill_id, 1, pNetMsg->bDefenseSkill );
	if ( emCHECK != EMSKILL_OK && emCHECK != EMSKILL_NOTSP )
	{
		GLMSG::SNETPC_REQ_SKILL_FB NetMsgFB;
		NetMsgFB.emSKILL_FB = emCHECK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		return E_FAIL;
	}

	/*ufdev damage skill v.2 - cast-time range check only; lock targets at hit frame*/
	{
		const int nTol = 8;
		if ( abs( (int)pNetMsg->wSkillRangeApply - (int)GETSKILLRANGE_APPLY(*pSkill,sSkill->wLevel) ) > nTol )	return E_FAIL;
		if ( abs( (int)pNetMsg->wSkillRangeTar - (int)GETSKILLRANGE_TAR( *pSkill ) ) > nTol )					return E_FAIL;
	}

	const WORD wMaxTar = pSkill->m_sAPPLY.sDATA_LVL[ sSkill->wLevel ].wTARNUM;
	const WORD wReqTarNum = ( pNetMsg->wTARGET_NUM > wMaxTar ) ? wMaxTar : pNetMsg->wTARGET_NUM;
	if ( wReqTarNum == 0 && pNetMsg->wTARGET_NUM > 0 )	return E_FAIL;
	if ( m_sCONFTING.IsPOWERFULTIME () )													return E_FAIL;

	/*dmk14 anti shit variable declaration*/
	const SKILL::CDATA_LVL &sSKILL_DATA = pSkill->m_sAPPLY.sDATA_LVL[sSkill->wLevel];

	D3DXVECTOR3 vTarOrigin(0,0,0);
	D3DXVECTOR3 vTarOriginAngle(0,0,0);
	//end

	if ( pNetMsg->wTARGET_NUM > 0 )
	{
		m_TargetID.vPos = pNetMsg->vTARPOS;
		m_TargetID.emCrow = pNetMsg->sTARGET_IDS[0].GETCROW();
		m_TargetID.dwID = pNetMsg->sTARGET_IDS[0].GETID();
	}
	
	bool benermy = ( SIDE_ENEMY==pSkill->m_sBASIC.emIMPACT_SIDE );
	std::vector<STARID> vectargets;
	vectargets.reserve( EMTARGET_NET );
	for ( WORD i=0; i<wReqTarNum; ++i )
	{
		if ( i >= EMTARGET_NET )	break;
	
		STARGETID sTARID(pNetMsg->sTARGET_IDS[i].GETCROW(),pNetMsg->sTARGET_IDS[i].GETID());
		GLACTOR* pTARGET = GLGaeaServer::GetInstance().GetTarget ( m_pLandMan, sTARID );
		if ( !pTARGET )																			continue;

		/*ufdev damage skill v.2 - primary LOS only*/
		if ( i == 0 && m_pLandMan->IsLayerSimpleCollision( GetPosition(), pTARGET->GetPosition() ) )	continue;

		/*ufdev damage skill v.2 - cast-time range check*/
		if ( !IsSkillTargetInRange( pSkill, sSkill->wLevel, pTARGET, i, vTarOrigin, vTarOriginAngle, pNetMsg->vTARPOS ) )
			continue;

		/* anti ba code war*/
		if ( pTARGET->GetCrow() == CROW_PC )
		{
			if ( skill_id == SNATIVEID(14,14) && m_pLandMan->m_bPVPTyrannyMap && pTARGET->GetSchool() == m_wSchool )
			{
				if( m_dwPartyID == PARTY_NULL && pTARGET->GetCharID() != m_dwCharID  )			continue;
				if( m_dwPartyID != PARTY_NULL && m_dwPartyID != pTARGET->GetPartyID() )			continue;
			}
			else if ( skill_id == SNATIVEID(14,14) && m_pLandMan->m_bPVPTyrannyMap )
			{
				if( m_bSafeZone || pTARGET->IsSafeZone() )	 continue;
			}
		}
        		
		bool bREACTIONALBE  = IsReActionable( pTARGET, benermy );			
		if ( !bREACTIONALBE )												continue;

		bool bSCHOOL_FREEPK = GLSchoolFreePK::GetInstance().IsON();
		if ( GetSchool() == pTARGET->GetSchool() )	bSCHOOL_FREEPK = false;

		//	Note : ??????? ???? pk?? ???? ????? ????????? ??? ????? ????.
		if ( pSkill->m_sAPPLY.IsSpec( EMSPECA_REBIRTH ) && bSCHOOL_FREEPK ) continue;
		
		if ( pTARGET->GetCrow() == CROW_PC )
		{
			PGLCHAR pCHAR = GLGaeaServer::GetInstance().GetChar ( sTARID.dwID );
			if ( pCHAR )
			{
				/*if ( pSkill->m_sAPPLY.IsImpact(EMIMPACTA_VARHP)	)
				{
					if( m_pLandMan->m_bPVPTyrannyMap || m_pLandMan->m_bPVPSchoolWarsMap || m_pLandMan->m_bGuidBattleMap )
					{
						if( pTARGET->GetSchool() != m_wSchool )
						{
							return E_FAIL;
						}
					}
				}*/
				/*dmk14 resu recode tw*/
				if( pSkill->m_sAPPLY.IsSpec( EMSPECA_REBIRTH ) && pCHAR->m_bNon_Rebirth == TRUE )
				{
					/*if( m_pLandMan->m_bPVPTyrannyMap || m_pLandMan->m_bPVPSchoolWarsMap || m_pLandMan->m_bGuidBattleMap )
					{
						if( pTARGET->GetSchool() != m_wSchool )
						{
							{
								GLMSG::SNETPC_REQ_SKILL_FB NetMsgFB;
								strcpy( NetMsgFB.szName, pCHAR->m_szName );
								NetMsgFB.emSKILL_FB = EMSKILL_NOTREBIRTH;
								GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
							}

							{
								GLMSG::SNET_MSG_REQ_SKILL_REVIVEL_FAILED NetMsgFB;
								strcpy( NetMsgFB.szName, m_szName );
								GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFB );
							}

							return E_FAIL;
						}
					}
					else*/
					{
						{
							GLMSG::SNETPC_REQ_SKILL_FB NetMsgFB;
							strcpy( NetMsgFB.szName, pCHAR->m_szName );
							NetMsgFB.emSKILL_FB = EMSKILL_NOTREBIRTH;
							GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
						}

						{
							GLMSG::SNET_MSG_REQ_SKILL_REVIVEL_FAILED NetMsgFB;
							strcpy( NetMsgFB.szName, m_szName );
							GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFB );
						}

						return E_FAIL;
					}
				}

				if ( pCHAR->m_sCONFTING.IsPOWERFULTIME () )					continue;

				bool bClubBattle = false;
				bool bClubDeathMatch = false; 
				bool bPVPTyranny = false;			/*pvp tyranny, Juver, 2017/08/24 */
				bool bPVPSchoolWars = false;		/*school wars, Juver, 2018/01/19 */
				bool bPVPCaptureTheFlag = false;	/*pvp capture the flag, Juver, 2018/01/31 */
				bool bPVPEmperium = false;			/*ufdev emperium 22-07-69*/

				if ( m_pLandMan->IsClubBattleZone() )
				{
					GLClubMan &cClubMan = m_pGLGaeaServer->GetClubMan();
					GLCLUB *pMyClub = cClubMan.GetClub ( m_dwGuild );
					GLCLUB *pTarClub = cClubMan.GetClub ( pCHAR->m_dwGuild );

					if ( pMyClub && pTarClub )
					{
						bool bClub = pMyClub->IsBattle( pCHAR->m_dwGuild );
						bool bAlliance = pMyClub->IsBattleAlliance ( pTarClub->m_dwAlliance );

						bClubBattle = ( bClub || bAlliance );
					}
				}

				if ( m_pLandMan->m_bClubDeathMatchMap )
				{
					GLClubDeathMatch* pCDM = GLClubDeathMatchFieldMan::GetInstance().Find( m_pLandMan->m_dwClubMapID );
					if ( pCDM && pCDM->IsBattle() ) bClubDeathMatch = true;	
				}

				/*pvp tyranny, Juver, 2017/08/24 */
				if ( m_pLandMan->m_bPVPTyrannyMap && GLPVPTyrannyField::GetInstance().IsBattle() )
					bPVPTyranny = true;	

				/*school wars, Juver, 2018/01/19 */
				if ( m_pLandMan->m_bPVPSchoolWarsMap && GLPVPSchoolWarsField::GetInstance().IsBattle() )
					bPVPSchoolWars = true;	

				/*pvp capture the flag, Juver, 2018/01/31 */
				if ( m_pLandMan->m_bPVPCaptureTheFlagMap && GLPVPCaptureTheFlagField::GetInstance().IsBattle() )
					bPVPCaptureTheFlag = true;	

				/*ufdev emperium 22-07-69*/
				if ( m_pLandMan->m_bPVPEmperiumMap && GLPVPEmperiumField::GetInstance().IsBattle() )
					bPVPEmperium = true;	

				/*pvp tyranny, Juver, 2017/08/24 */
				/*school wars, Juver, 2018/01/19 */
				/*pvp capture the flag, Juver, 2018/01/31 */
				if ( !(bGuidBattleMap|| bClubDeathMatch ||bSCHOOL_FREEPK||bFreePKMap||bBRIGHTEVENT||IsConflictTarget(pTARGET) || bClubBattle ||
					bPVPTyranny||bPVPSchoolWars || bPVPCaptureTheFlag || bPVPEmperium /*ufdev emperium 22-07-69*/ ) )
				{
					//	Note : ?????? ????????? ?????? ???????? ??? ???????? ??????????? 
					//		??????? ?????????? ?? ????.
					if ( !IS_PLAYHOSTILE(pCHAR->m_dwCharID) && !pCHAR->ISOFFENDER() && benermy )
					{
						int nBRIGHT(GLCONST_CHAR::nPK_TRY_BRIGHT_POINT), nLIFE(GLCONST_CHAR::nPK_TRY_LIVING_POINT);

						//	Note : ???????? ???.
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

						//	Note : ???????? ????? ????.
						GLITEMLMT::GetInstance().ReqAction
						(
							m_dwCharID,					//	??????.
							EMLOGACT_HOSTILE,			//	????.
							ID_CHAR, pCHAR->m_dwCharID,	//	????.
							0,							//	exp
							nBRIGHT,					//	bright
							nLIFE,						//	life
							0							//	money
						);
					}
				}

				if ( benermy && !IsConflictTarget(pTARGET) )
				{
					//	Note : ???? ??????????? ?????? ????. ( pk )
					AddPlayHostile ( pCHAR->m_dwCharID, TRUE, bClubBattle );

					//	Note : ???? ??????????? ?????? ????. ( PK )
					pCHAR->AddPlayHostile ( m_dwCharID, FALSE, bClubBattle );

					STARGETID sTargetID = STARGETID ( CROW_PC, m_dwGaeaID, m_vPos );
					
					
					// ????????? ????????? ???? ???? ????????? ????
					PGLPETFIELD pEnemyPet = GLGaeaServer::GetInstance().GetPET ( pCHAR->m_dwPetGUID );
					if ( pEnemyPet && pEnemyPet->IsValid () && !pEnemyPet->IsSTATE ( EM_PETACT_ATTACK ) )
					{
						D3DXVECTOR3 vOwnerPos, vDist;
						float fDist;
						vOwnerPos = pCHAR->GetPosition ();
						vDist = pEnemyPet->m_vPos - vOwnerPos;
						fDist = D3DXVec3Length(&vDist);

						// ???????? ????? ?????? 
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

					// ??????? Summon Attack ??
					/*skill summon, Juver, 2017/10/09 */
					for ( int ii=0; ii<SKILL_SUMMON_MAX_CLIENT_NUM; ++ii )
					{
						PGLSUMMONFIELD pEnemySummon = GLGaeaServer::GetInstance().GetSummon ( pCHAR->m_dwSummonGUID_FLD[ii] );
						if ( pEnemySummon && pEnemySummon->IsValid () && !pEnemySummon->IsSTATE ( EM_SUMMONACT_ATTACK ) && 
							pEnemySummon->GetAttackTarget( sTargetID ) && pEnemySummon->IsTargetReady() )
						{
							/*D3DXVECTOR3 vOwnerPos, vDist;
							float fDist;
							vOwnerPos = pCHAR->GetPosition ();
							vDist = pEnemySummon->m_vPos - vOwnerPos;
							fDist = D3DXVec3Length(&vDist);

							if ( fDist <= pEnemySummon->m_fWalkArea )*/
							{
								pEnemySummon->SetAttackTarget( sTargetID );
							}
						}
					}
					

					PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
					if ( pMyPet && pMyPet->IsValid () && !pMyPet->IsSTATE ( EM_PETACT_ATTACK ) )
					{
						D3DXVECTOR3 vDist;
						float fDist;
						vDist = pMyPet->m_vPos - m_vPos;
						fDist = D3DXVec3Length(&vDist);

						// ???????? ????? ?????? 
						if ( fDist <= GLCONST_PET::fWalkArea )
						{
							pMyPet->ReSetAllSTATE ();
							pMyPet->SetSTATE ( EM_PETACT_ATTACK );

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
			}
		}
		
		vectargets.push_back( pNetMsg->sTARGET_IDS[i] );
	}

	/*ufdev damage skill v.2*/
	for ( size_t n=0; n<vectargets.size(); ++n )
	{
		for ( size_t m=n+1; m<vectargets.size(); )
		{
			if ( vectargets[n].wCrow == vectargets[m].wCrow &&
				vectargets[n].wID == vectargets[m].wID )
				vectargets.erase( vectargets.begin() + m );
			else
				++m;
		}
	}

	/*ufdev damage skill v.3 - merge in-range targets; keep SafeTime / PowerfulTime / PK checks*/
	for ( WORD i=0; i<pNetMsg->wTARGET_NUM; ++i )
	{
		if ( i >= EMTARGET_NET )	break;
		if ( vectargets.size() >= wMaxTar )	break;

		bool bExist = false;
		for ( size_t n=0; n<vectargets.size(); ++n )
		{
			if ( vectargets[n].wCrow == pNetMsg->sTARGET_IDS[i].wCrow &&
				vectargets[n].wID == pNetMsg->sTARGET_IDS[i].wID )
			{
				bExist = true;
				break;
			}
		}
		if ( bExist )	continue;

		STARGETID sTARID( pNetMsg->sTARGET_IDS[i].GETCROW(), pNetMsg->sTARGET_IDS[i].GETID() );
		GLACTOR* pTARGET = GLGaeaServer::GetInstance().GetTarget( m_pLandMan, sTARID );
		if ( !pTARGET )	continue;
		if ( i == 0 && m_pLandMan->IsLayerSimpleCollision( GetPosition(), pTARGET->GetPosition() ) )	continue;
		if ( !IsSkillTargetInRange( pSkill, sSkill->wLevel, pTARGET, i, vTarOrigin, vTarOriginAngle, pNetMsg->vTARPOS ) )
			continue;

		/*ufdev damage skill v.3 - do not re-add SafeTime / invalid PK targets*/
		if ( !IsReActionable( pTARGET, benermy ) )	continue;

		if ( pTARGET->GetCrow() == CROW_PC )
		{
			PGLCHAR pCHAR = GLGaeaServer::GetInstance().GetChar( sTARID.dwID );
			if ( pCHAR && pCHAR->m_sCONFTING.IsPOWERFULTIME() )	continue;
		}

		vectargets.push_back( pNetMsg->sTARGET_IDS[i] );
	}


	/*skill validity check, Juver, 2017/11/26 */
	m_wTARNUM = (WORD)vectargets.size();
	for( int n=0; n<EMTARGET_NET; ++n )
	{
		m_sTARIDS[n].wCrow = 0;
		m_sTARIDS[n].wID = USHRT_MAX;
	}

	for( int n=0; n<(int)vectargets.size(); ++n )
	{
		if ( n >= EMTARGET_NET )	continue;
		m_sTARIDS[n] = vectargets[n];
	}


	if ( m_wTARNUM == 0 )
	{
		/*ufdev damage skill v.2*/
		GLMSG::SNETPC_REQ_SKILL_FB NetMsgFB;
		/* Keep the local cast animation, but do not start the server strike. */
		NetMsgFB.emSKILL_FB = EMSKILL_NO_VALID_TARGET;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	SETACTIVESKILL ( skill_id );
	SetDefenseSkill( pNetMsg->bDefenseSkill );
	if ( pNetMsg->bDefenseSkill ) m_bDefenseSkill = false;

	m_SKILLMTYPE = sEXT_DATA.emANIMTYPE;
	m_SKILLSTYPE = sEXT_DATA.emANISTYPE;

	BOOL bLowSP =  (emCHECK==EMSKILL_NOTSP) ? TRUE : FALSE;
	PreStrikeProc ( TRUE, bLowSP );

	TurnAction ( GLAT_SKILL );

	m_fSkillDelay = 0.0f;

	GLCHARLOGIC::ACCOUNTSKILL ( skill_id, 1, true );

	WORD wLevel;
	if ( pNetMsg->bDefenseSkill )	wLevel = m_sDefenseSkill.m_wLevel;
	else wLevel = GETLEARNED_SKILL(pNetMsg->skill_id)->wLevel;

	GLMSG::SNETPC_REQ_SKILL_BRD NetMsgBRD;
	NetMsgBRD.emCrow = GETCROW();
	NetMsgBRD.dwID = m_dwGaeaID; //- ?????? ????. 
	NetMsgBRD.skill_id = pNetMsg->skill_id;
	NetMsgBRD.wLEVEL = wLevel; //- ???? ??? ????.
	NetMsgBRD.vTARPOS = pNetMsg->vTARPOS;
	for ( WORD i=0; i<m_wTARNUM; ++i )		NetMsgBRD.ADDTARGET ( m_sTARIDS[i] );
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );


	GLMSG::SNETPC_REQ_SKILL_FB NetMsgFB;
	NetMsgFB.emSKILL_FB = EMSKILL_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	if ( m_TargetID.emCrow==CROW_MOB )
	{
		PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
		if ( pMyPet && pMyPet->IsValid () && !pMyPet->IsSTATE ( EM_PETACT_ATTACK ) )
		{
			D3DXVECTOR3 vDist;
			float fDist;
			vDist = pMyPet->m_vPos - m_vPos;
			fDist = D3DXVec3Length(&vDist);

			// ???????? ????? ?????? 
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

HRESULT GLChar::MsgReqSkillCancel ( NET_MSG_GENERIC* nmg )
{
	//CONSOLEMSG_WRITE( "MsgReqSkillCancel" );



	//	Note : ????? ????.
	if ( IsACTION(GLAT_SKILL) )		TurnAction ( GLAT_IDLE );

	//	Note : ??????? ????? Char???? ??????? Msg?? ????.
	//
	GLMSG::SNETPC_SKILL_CANCEL_BRD NetMsgBRD;
	NetMsgBRD.dwGaeaID = m_dwGaeaID;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBRD );

	return S_OK;
}

HRESULT GLChar::MsgReqSkillQSet ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SKILLQUICK_SET *pNetMsg = (GLMSG::SNETPC_REQ_SKILLQUICK_SET *) nmg;

	if ( EMSKILLQUICK_SIZE <= pNetMsg->wSLOT )	return E_FAIL;

	//	Note : ???? ????? ????? ???? ?????.
	if ( !ISLEARNED_SKILL(pNetMsg->skill_id) )	return E_FAIL;

	//	Note : ??????? ???????.
	m_sSKILLQUICK[pNetMsg->wSLOT] = pNetMsg->skill_id;

	//	Note : ??????????? ???.
	GLMSG::SNETPC_REQ_SKILLQUICK_FB NetMsgFB;
	NetMsgFB.wSLOT = pNetMsg->wSLOT;
	NetMsgFB.skill_id = m_sSKILLQUICK[pNetMsg->wSLOT];
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;
}

HRESULT GLChar::MsgReqSkillQReSet ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SKILLQUICK_RESET *pNetMsg = (GLMSG::SNETPC_REQ_SKILLQUICK_RESET *) nmg;

	if ( EMSKILLQUICK_SIZE <= pNetMsg->wSLOT )	return E_FAIL;

	//	Note : ??????? ???????.
	m_sSKILLQUICK[pNetMsg->wSLOT] = NATIVEID_NULL();

	//	Note : ??????????? ???.
	GLMSG::SNETPC_REQ_SKILLQUICK_FB NetMsgFB;
	NetMsgFB.wSLOT = pNetMsg->wSLOT;
	NetMsgFB.skill_id = m_sSKILLQUICK[pNetMsg->wSLOT];
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	return S_OK;
}

HRESULT GLChar::MsgReqSkillQSetActive ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SKILLQUICK_ACTIVE *pNetMsg = (GLMSG::SNETPC_REQ_SKILLQUICK_ACTIVE *) nmg;

	if ( EMSKILLQUICK_SIZE <= pNetMsg->wSLOT )	return E_FAIL;

	m_wSKILLQUICK_ACT = pNetMsg->wSLOT;

	/*dmk14 Auto-switch weap Extreme*/
	if( m_emClass&GLCC_EXTREME_M || m_emClass&GLCC_EXTREME_W )
	{		
		bool bSwitch = false;
		if( !IsACTION(GLAT_SKILL) )
		{
			PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sSKILLQUICK[m_wSKILLQUICK_ACT] );
			if ( pSkill )
			{
				EMSLOT emRHand = GetCurRHand();
				SITEM* pRHandItem = GET_SLOT_ITEMDATA(emRHand);
				if( pRHandItem )
				{
					if( !CHECHSKILL_ITEM( pSkill->m_sBASIC.emUSE_RITEM, pRHandItem->sSuitOp.emAttack ) )
					{
						switch( emRHand )
						{
						case SLOT_RHAND:	
							{
								SITEM* pSubItem = GET_SLOT_ITEMDATA(SLOT_RHAND_S);
								if( pSubItem && CHECHSKILL_ITEM( pSkill->m_sBASIC.emUSE_RITEM, pSubItem->sSuitOp.emAttack ) )	
								{
									bSwitch = true;
								}
							}break;
						case SLOT_RHAND_S:	
							{
								SITEM* pSubItem = GET_SLOT_ITEMDATA(SLOT_RHAND);
								if( pSubItem && CHECHSKILL_ITEM( pSkill->m_sBASIC.emUSE_RITEM, pSubItem->sSuitOp.emAttack ) )	
								{
									bSwitch = true;
								}
							}break;
						}
					}
				}
			}
		}

		if( bSwitch)
		{
			if( IsUseArmSub() ) SetUseArmSub( FALSE ); // ???????
			else				SetUseArmSub( TRUE );  // ????????

			INIT_DATA ( FALSE, FALSE, m_sCONFTING.sOption.fHP_RATE );

			GLMSG::SNETPC_PUTON_CHANGE NetMsg_PutOn;
			NetMsg_PutOn.bUseArmSub = IsUseArmSub();
			NetMsg_PutOn.fCONFT_HP_RATE = m_sCONFTING.sOption.fHP_RATE;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

			GLMSG::SNETPC_PUTON_CHANGE_BRD NetMsg_PutOn_Brd;
			NetMsg_PutOn_Brd.dwGaeaID = m_dwGaeaID;
			NetMsg_PutOn_Brd.bUseArmSub = IsUseArmSub();
			SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsg_PutOn_Brd) );

			GLMSG::SNETPC_PUTON_CHANGE_AG NetMsg_PutOn_AG;
			NetMsg_PutOn_AG.bUseArmSub = IsUseArmSub();
			GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg_PutOn_AG );

			DisableSkillFact();
		}	
	}



	return S_OK;
}


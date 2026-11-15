#pragma once

#include "./GLACTOR.h"
#include "./GLARoundSlot.h"
#include "./GLChar.h"
#include "./GLServerAIConfig.h"
#include "./RanLife/RanLifePilot.h"
#include "./RanLife/RanLifePopulation.h"
#include "./RanLife/RanLifeMode.h"
#include "./GLClubMan.h"
#include "./GLEventProc.h"

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
//#include "./GLFreePK.h"
/////////////////////////////////////////////////////////////////////////////

#include "./GLITEMLMT.h"
#include "./GLogicData.h"
#include "./GLLandMan.h"
#include "./GLMapList.h"
#include "./GLPartyFieldMan.h"
#include "./GLPetField.h"
#include "./GLSummonField.h"
#include "../DbActionLogic.h"

#include "../../Lib_Engine/Common/CMemPool.h"
#include "../../Lib_Engine/Common/StringFile.h"
#include "../../Lib_Engine/DxOctree/DxLandGateMan.h"
#include "../../Lib_Engine/G-Logic/DxConsoleMsg.h"
#include "../../Lib_Engine/G-Logic/DxMsgServer.h"
#include "../../Lib_Engine/G-Logic/GLDBMan.h"
#include "../../Lib_Engine/G-Logic/GLPeriod.h"

#include "../../Lib_Network/s_CDbAction.h"
#include "../../Lib_Network/s_CConsoleMessage.h"
#include "../../Lib_Network/s_CSMsgList.h"

#ifndef GLARoundSlot
	class GLARoundSlot;
#endif

#define MAX_ALLOW_MEMORY_CREATE_INSTANTMAP 3500

class GLCrow;

struct SFIELDCROW
{
	EMCROW					emCROW;
	DWORD					dwID;
	DWORD					dwFRAME;
	SGLNODE<SFIELDCROW*>*	pNODE;

	SFIELDCROW () :
		emCROW(CROW_PC),
		dwID(0),
		dwFRAME(0),
		pNODE(NULL)
	{
	}

	void RESET ()
	{
		emCROW = CROW_PC;
		dwID = 0;

		dwFRAME = 0;
		pNODE = NULL;
	}
};
typedef SFIELDCROW* PSFIELDCROW;

class CDbActToAgentMsg;

struct SDROPOUTINFO
{
	DWORD				m_dwGaeaID;
	DWORD				m_dwUserID;
	CDbActToAgentMsg*	m_pMsg;

	SDROPOUTINFO () :
		m_dwGaeaID(0),
		m_dwUserID(0),
		m_pMsg(NULL)
	{
	}

	SDROPOUTINFO ( DWORD dwGaeaID, DWORD dwUserID, CDbActToAgentMsg* pMsg ) :
		m_dwGaeaID(dwGaeaID),
		m_dwUserID(dwUserID),
		m_pMsg(pMsg)
	{
	}
};

struct SDROPOUTPETINFO
{
	DWORD dwPetGuid;
	bool  bLeaveFieldServer;
	bool  bMoveMap;

	SDROPOUTPETINFO () :
		dwPetGuid(UINT_MAX),
		bLeaveFieldServer(false),
		bMoveMap(false)
	{
	}

	SDROPOUTPETINFO ( DWORD _dwPetGuid, bool _bLeaveFieldServer, bool _bMoveMap ) :
		dwPetGuid(_dwPetGuid),
		bLeaveFieldServer(_bLeaveFieldServer),
		bMoveMap(_bMoveMap)
	{
	}
};

struct SReserveMSG
{
	CTime  sendTime;
	BYTE   sendMsg[NET_DATA_BUFSIZE];
	DWORD  dwClientID;
	DWORD  dwGaeaID;
	
};


class GLGaeaServer : public GLMapList
{
public:
	typedef stdext::hash_map<DWORD,DWORD>	CLIENTMAP;
	typedef CLIENTMAP::iterator				CLIENTMAP_ITER;

	typedef std::vector<SDROPOUTINFO>		VPCID;
	typedef VPCID::iterator					VPCID_ITER;

	typedef stdext::hash_set<DWORD>			PCID;
	typedef PCID::iterator					PCID_ITER;

	typedef std::vector<SDROPOUTPETINFO>	VPETID;
	typedef VPETID::iterator				VPETID_ITER;


	typedef std::vector<DWORD>				VSUMMONID;
	typedef VSUMMONID::iterator				VSUMMONID_ITER;

	typedef std::vector<GLLandMan*> VEC_LANDMAN;
	typedef VEC_LANDMAN::iterator	VEC_LANDMAN_ITER;

	typedef std::list<DWORD>			LISTSEARCHSHOP;
	typedef LISTSEARCHSHOP::iterator	LISTSEARCHSHOP_ITER;

	typedef std::vector<DWORD>				VEC_INSTANT_MAPID;
	typedef VEC_INSTANT_MAPID::iterator		VEC_INSTANT_MAPID_ITER;


	typedef std::list<SReserveMSG>		RESERVEMSGLIST;
	typedef RESERVEMSGLIST::iterator	RESERVEMSGLIST_ITER;


protected:
	CString		m_strPath;

public:
	CString& GetPath ()				{ return m_strPath; }
	void SetPath ( char* szPath )	{ m_strPath = szPath; }

public:
	bool					m_bBigHead;
	bool					m_bBigHand;

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	//bool					m_bBrightEvent;
	/////////////////////////////////////////////////////////////////////////////

	int						m_nServiceProvider;
	SEVENT_FACT				m_sEVENTFACT;
	SEventState				m_sEventState;

	bool					m_bEmptyMsg;
	void					SetEmptyMsg ( bool bEmptyMsg ) { m_bEmptyMsg = bEmptyMsg; }

	/*dmk14 slot event*/
	SNATIVEID				m_sItemSlotReward;
	WORD					m_wSlotMin;
	WORD					m_wSlotMax;
	WORD					m_wMaxChar;

protected:
	LPDIRECT3DDEVICEQ		m_pd3dDevice;
	DxMsgServer*			m_pMsgServer;
	DxConsoleMsg*			m_pConsoleMsg;
	GLDBMan*				m_pDBMan;

	GLEventProc				m_cEventProc;

protected:
	int						m_nServerChannel;
	DWORD					m_dwFieldSvrID;
	DWORD					m_dwAgentSlot;
	BOOL					m_bUseIntelTBB;

protected:
	BOOL					m_bUpdate;
	bool					m_bEmulator;
	bool					m_bReservedStop;		// ���� ���� ����

	bool					m_bGenItemHold;
	bool					m_bClubBattleStarted;	// ������ �����ߴ��� ����
	bool					m_bClubDMStarted;		// Ŭ��������ġ ���ۿ���

	//float					m_fMaxDelayMsgProc;		//	�޽��� ó���� �ִ� ���� �ð�.  ( ���� Flip Time )

	DWORD					m_dwMaxClient;
	PGLCHAR*				m_PCArray;				//	PC �迭.
	
	GLCHARLIST				m_GaeaPCList;			//	PC ����Ʈ.
	GLCHAR_MAP				m_PCNameMap;			//	PC Name map.
	CLIENTMAP				m_PCClientIDMAP;		//	PC ClientID map.
	CLIENTMAP				m_mapCHARID;			//	CID map.

	// PET
	PGLPETFIELD*			m_PETArray;
	CMemPool<GLPetField>	m_poolPET;
	CMList<DWORD>			m_FreePETGIDs;			//	�̻��� PET GlobID ��.
	VPETID					m_reqDropOutPet;		//  DropOutPet PET GUID

	// Summon
	PGLSUMMONFIELD*			m_SummonArray;
	CMemPool<GLSummonField>	m_poolSummon;
	CMList<DWORD>			m_FreeSummonGIDs;			//	�̻��� SUMMON GlobID ��.
	VSUMMONID				m_reqDropOutSummon;		//  DropOutSummon SUMMON GUID

	GLLandMan*				m_pLandMan[MAXLANDMID][MAXLANDSID];	// ���� ������.
	VEC_LANDMAN				m_vecLandMan;

	VEC_INSTANT_MAPID		m_vecInstantMapId;						// �δ� �� ���̵� ����
	VEC_LANDMAN				m_vecInstantMapSrcLandMan;				// �δ� ���� ��� �� ����

	GLPartyFieldMan			m_cPartyFieldMan;
	GLClubMan				m_cClubMan;

	VPCID					m_reqDropOutChar;		//	dropout ��û.
	
	PCID					m_reqSaveDBUserID;		//	�����û�� userid.

	float					m_fTIMER_CLUB;

	CRITICAL_SECTION		m_CSPCLock;

	CMemPool<GLChar>		m_poolCHAR;
	CMemPool<GLCrow>		m_poolCROW;
	CMemPool<GLMaterial>	m_poolMATERIAL;
	CMemPool<SFIELDCROW>	m_poolFIELDCROW;
	CMemPool<GLLandMan>		m_poolGLLandMan;

	LISTSEARCHSHOP			m_listSearchShop;

	RESERVEMSGLIST			m_listReserveMsg;
	RanLife::Pilot            m_ranLifePilot;
	RanLife::HuntPopulation   m_ranLifeHunts;
	BOOL                      m_bRanLifeIntegratedActive;
	DWORD                     m_dwRanLifeIntegratedRadius;

	
public:
	/*private market set, Juver, 2018/01/02 */
	BOOL					m_bAllowPrivateMarket;

	/*megaphone set, Juver, 2018/01/02 */
	BOOL					m_bAllowMegaPhone;

	DWORD					m_dwInstantMapNum;

public:
	GLCrow* NEW_CROW ();
	void RELEASE_CROW ( GLCrow* pCROW );

	GLChar* NEW_CHAR ();
	void RELEASE_CHAR ( GLChar* pCHAR );

	GLMaterial* NEW_MATERIAL ();
	void RELEASE_MATERIAL ( GLMaterial* pMaterial );

	SFIELDCROW* NEW_FIELDCROW ();
	void RELEASE_FIELDCROW ( SFIELDCROW* pFIELDCROW );

	PGLPETFIELD NEW_PET ();
	void RELEASE_PET ( PGLPETFIELD pPet );

	PGLSUMMONFIELD NEW_SUMMON ();
	void RELEASE_SUMMON ( PGLSUMMONFIELD pSummon );


	PGLLANDMAN NEW_GLLANDMAN ();
	void RELEASE_GLLANDMAN ( PGLLANDMAN pSummon );

public:
	void SetAgentSlot ( DWORD dwClient ) { m_dwAgentSlot = dwClient; }
	DWORD GetAgentSlot () { return m_dwAgentSlot; }
	void SetReserveServerStop () { m_bReservedStop = true; }
	bool IsReserveServerStop () { return m_bReservedStop; }

public:
	bool IsGenItemHold ()				{ return m_bGenItemHold; }

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	//bool IsBRIGHTEVENT ()				{ return m_bBrightEvent; }
	/////////////////////////////////////////////////////////////////////////////

	bool IsClubBattleStarted ()			{ return m_bClubBattleStarted; }
	bool IsClubDMStarted()				{ return m_bClubDMStarted; }

public:
	DxMsgServer* GetMsgServer ()		{ return m_pMsgServer; }
	DxConsoleMsg* GetConsoleMsg ()		{ return m_pConsoleMsg; }
	GLDBMan* GetDBMan ()				{ return m_pDBMan; }

	DWORD GetFieldSvrID ()				{ return m_dwFieldSvrID; }
	int GetServerChannel ()				{ return m_nServerChannel; }

	BOOL GetUseIntelTBB()				{ return m_bUseIntelTBB; }

	GLPARTY_FIELD* GetParty ( DWORD dwPartyID )		{ return m_cPartyFieldMan.GetParty(dwPartyID); }
	GLPartyFieldMan& GetPartyMan ()					{ return m_cPartyFieldMan; }
	GLClubMan& GetClubMan ()						{ return m_cClubMan; }

public:
	PGLCHAR GetChar ( DWORD dwID ) const;
	PGLCHAR GetChar ( std::string strName );
	PGLCHAR GetCharID ( DWORD dwCharID );

	DWORD GetNumPC ()					{ return m_GaeaPCList.m_dwAmount; }
	DWORD GetMaxClient ()				{ return m_dwMaxClient; }

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking
	PGLCHAR GetCharClientID(DWORD dwClientID);
	/////////////////////////////////////////////////////////////////////////////

//public:
//	void SetMaxDelayMsgProc ( float fmaxdelay )		{ m_fMaxDelayMsgProc = fmaxdelay; }
//	float GetMaxDelayMsgProc ()						{ return m_fMaxDelayMsgProc; }

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 AutoSystem
private:
	float m_fAutoPotionDelay;
	/////////////////////////////////////////////////////////////////////////////
public:
	float GetAutoPotionDelay()				{ return m_fAutoPotionDelay; }
	void SetAutoPotionDelay(float fDelay)	{ m_fAutoPotionDelay = fDelay; }
	/////////////////////////////////////////////////////////////////////////////

public:
	void ChangeNameMap ( PGLCHAR pChar, const char* pszOldName, const char* pszNewName );
	void ChangeNameMap ( PGLCHAR pChar, const TCHAR* pszPhoneNumber );

protected:
	BOOL DropPC ( SNATIVEID MapID, D3DXVECTOR3 vPos, PGLCHAR pPC );
	BOOL DropOutPC ( DWORD dwGaeaID );

public:
	BOOL SaveCharDB ( DWORD dwGaeaID );

public:
	BOOL ClearReservedDropOutPC ();

public:
	BOOL ReserveServerStop ();

	// ����� ��� Ŭ�� ��Ʋ �����Ȳ�� �����Ѵ�.
public:
	BOOL SaveClubBattle();
	void DelPlayHostileClubBattle( DWORD dwClub_P, DWORD dwClub_S );
	void DelPlayHostileAllianceBattle( DWORD dwClub_P, DWORD dwClub_S );

public:
	bool IsEmulatorMode () { return m_bEmulator; }

	void InsertSearchShop( DWORD dwGaeaID );
	void EraseSearchShop( DWORD dwGaeaID );
	bool FindSearchShop( DWORD dwGaeaID );
public:
	/*PartySearch - Added By Bubu*/
	BOOL RemoveFromPartyList ( PARTYLINKDATA sParty, DWORD dwPartyID = PARTY_NULL, BOOL bFromExitGame = FALSE );
	BOOL UpdatePartyList ( PARTYLINKDATA &sPartyNew );


public:
	BOOL ReserveDropOutPC ( DWORD dwGaeaID, CDbActToAgentMsg *pDbActToAgentMsg=NULL );
	
	BOOL FindSaveDBUserID ( DWORD dwUserID );
	void SetSaveDBUserID ( DWORD dwUserID, BOOL bPlayerFence=TRUE );
	BOOL ResetSaveDBUserID ( DWORD dwUserID );
	ULONGLONG BeginPlayerSave ( DWORD dwUserID, DWORD dwCharID, BOOL bStorage );
	BOOL StartPlayerSave ( DWORD dwUserID, ULONGLONG ticket );
	BOOL CompletePlayerSave ( DWORD dwUserID, ULONGLONG ticket, BOOL bSuccess );
	BOOL RetryPlayerSave ( DWORD dwUserID, ULONGLONG ticket );
	BOOL HasFailedPlayerSave ( DWORD dwUserID, ULONGLONG ticket );
	BOOL IsPlayerJoinBusy ( DWORD dwUserID, DWORD dwGaeaID );

	BOOL SaveNpcCommission( DWORD dwCharID, DWORD dwUserID, LONGLONG lnCommission );
	BOOL SaveNpcCommissionDB( DWORD dwCharID, DWORD dwUserID, LONGLONG lnCommission );

public:
	PGLCHAR CreatePC ( PCHARDATA2 pCharData, DWORD dwClientID, DWORD dwGaeaID, BOOL bNEW=FALSE,
		SNATIVEID *_pStartMap=NULL, DWORD _dwStartGate=0, D3DXVECTOR3 vPos=D3DXVECTOR3(0,0,0),
		EMGAME_JOINTYPE emJOINTYPE=EMJOINTYPE_FIRST,
		DWORD dwThaiCCafeClass = 0, __time64_t loginTime = 0, INT nMyCCafeClass = 0 );
	BOOL CreateServerAI ( DWORD dwTemplateCharID, DWORD *pCreatedCharID, const char *pszAIName = NULL );
	BOOL CreateRanLifePersistentAI ( PCHARDATA2 pCharData, const char* szLeaseToken, DWORD *pCreatedCharID );
	BOOL ProvisionRanLifePersistentAI ( DWORD dwTemplateChaNum, const char* szAIName,
		DWORD& dwUserNum, DWORD& dwChaNum, BOOL bLoadAfterProvision=TRUE );
	BOOL ProvisionRanLifePopulation ( DWORD dwTemplateChaNum, DWORD dwTargetCount );
	BOOL ProvisionRanLifePopulationAuto ( DWORD dwTargetCount );
	BOOL LoadRanLifePersistentAI ( DWORD dwUserNum, DWORD& dwChaNum );
	BOOL SaveRanLifePersistentAI ( DWORD dwUserNum, CByteStream* savedInventory = NULL );
	BOOL UnloadRanLifePersistentAI ( DWORD dwUserNum );
	void StatusRanLifePersistentAI ();
	void FrameMoveRanLifePersistentAI ();
	void FrameMoveRanLifeDesiredPopulation ( DWORD now );
	void FrameMoveRanLifeIntegratedMaintenance ( DWORD now );
	BOOL StartRanLifeIntegratedPopulation ( DWORD dwTargetCount, DWORD dwRadius );
	BOOL StopRanLifeIntegratedPopulation ();
	BOOL StartRanLifeMode ( DWORD mode, DWORD first, DWORD count, DWORD mapID,
		DWORD radius, DWORD* scopedMask );
	BOOL StopRanLifeMode ( DWORD mode, DWORD mapID, DWORD* scopedMask );
	const RanLife::HuntDeployment* GetRanLifeDeployment ( DWORD user ) const;
	BOOL UpdateRanLifeDeploymentMap ( DWORD user, DWORD oldMap, DWORD newMap );
	BOOL TryRanLifeAutoRoute ( GLChar* actor, DWORD now );
	BOOL ResolveRanLifeHuntSpawn ( DWORD user, RanLife::Point& position );
	BOOL IsRanLifeHuntEnabled ( DWORD user ) const;
	DWORD GetRanLifeActorHuntRadius ( DWORD user ) const;
	void ClearRanLifeDeployment ( DWORD user );
	BOOL IsRanLifeIntegratedActive () const { return m_bRanLifeIntegratedActive; }
	DWORD GetRanLifeIntegratedRadius () const { return m_dwRanLifeIntegratedRadius; }
	bool IsRanLifeHuntRegistered ( DWORD charID ) const
	{ return m_ranLifeHunts.Get(charID) != NULL; }
	void StatusRanLifeIntegratedPopulation ();
	void QueryRanLifeIntegratedStatus ( DWORD& dwRegistry, DWORD& dwLoaded,
		DWORD& dwRegistered, DWORD& dwRunning );
	void ShutdownRanLifePersistentAI ();
	BOOL DespawnServerAI ( DWORD dwCharID );
	BOOL StartRanLifePilot ( DWORD aiCharID, DWORD markerCharID );
	BOOL SummonRanLifePersistentAI ( DWORD aiCharID, DWORD markerCharID );
	BOOL InstallRanLifeLoadout ( DWORD aiCharID, DWORD templateCharID );
	BOOL StopRanLifePilot ();
	void StatusRanLifePilot ();
	void FrameMoveRanLifePilot ();
	void ForgetRanLifePilot ( DWORD charID );
	BOOL StartRanLifeHunt ( DWORD aiCharID, DWORD radius );
	BOOL StopRanLifeHunt ( DWORD charID = 0 );
	DWORD GetRanLifeHuntRadius ( DWORD charID ) const
	{
		const RanLife::Hunt* hunt = m_ranLifeHunts.Get(charID);
		return hunt && hunt->Radius() ? hunt->Radius() : 150;
	}
	void StatusRanLifeHunt ();
	BOOL ValidateRanLifeHit ( const GLChar& actor, DWORD mobID = GAEAID_NULL );
	bool GetRanLifeMobSkillBounds(DWORD charID,DWORD gaeaID,RanLife::Key& actorKey,
		RanLife::Point& home,DWORD& radius) const;
	void FrameMoveRanLifeHunt ();
	void ForgetRanLifeHunt ( DWORD charID );
	bool IsRanLifeHuntBinding ( const RanLife::Key& actor, DWORD gaeaID ) const
	{ return m_ranLifeHunts.IsBinding(actor, gaeaID); }
	bool IsRanLifeBinding ( const RanLife::Key& actor, DWORD gaeaID ) const
	{ return m_ranLifePilot.Actor() == actor && m_ranLifePilot.GaeaID() == gaeaID; }

	/*multi-gate system*/
	BOOL EntryLand( DWORD dwGaeaID, DWORD dwGateID, DWORD dwToIndex, BOOL bInstantMap, SNATIVEID sMapID = NATIVEID_NULL(), BOOL bSkipGateDetect = FALSE );

	// PET
	PGLPETFIELD CreatePET ( PGLPET pPetData, DWORD dwOwner, DWORD dwPetID, bool bValid = true );
	void		CreatePETOnDB ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPET_CREATEPET_FROMDB_FB* pNetMsg );
	void		GetPETInfoFromDB ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPET_GETPET_FROMDB_FB* pNetMsg );
	void		GetPETInfoFromDBError( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPET_GETPET_FROMDB_ERROR* pNetMsg );
	BOOL		DropPET ( PGLPETFIELD pPet, SNATIVEID sMapID );
	BOOL		DropOutPET ( DWORD dwGUID, bool bLeaveFieldServer, bool bMoveMap );
	PGLPETFIELD GetPET ( DWORD dwGUID ) const;
	void		ReserveDropOutPet ( SDROPOUTPETINFO sPetInfo ) { m_reqDropOutPet.push_back (sPetInfo); }
	void		ClearReserveDropOutPet ();

	BOOL		RequestUsePETCARD ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPET_REQ_USEPETCARD* pNetMsg );
	BOOL		RequestRevivePet ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPET_REQ_REVIVE* pNetMsg );
	BOOL		RevivePet ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPET_REQ_REVIVE_FROMDB_FB* pNetMsg );

	void		WriteWpeListLog( DWORD dwClientID, DWORD dwGaeaID, const char* szReason ); /*ufdev anti wpe 15-06-69*/

	BOOL		ReqActiveVehicle ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_ACTIVE_VEHICLE* pNetMsg );
	BOOL		ReqActiveVehicleConfirm ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_ACTIVE_VEHICLE_CONFIRM* pNetMsg );
	BOOL		ReqGetVehicle( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_GET_VEHICLE* pNetMsg );
	BOOL		CreateVehicle( DWORD dwClientID, DWORD dwGaeaID, DWORD dwVehicleID );
	void		CreateVehicleOnDB ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_VEHICLE_CREATE_FROMDB_FB* pNetMsg );
	void		GetVehicleInfoFromDB ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_VEHICLE_GET_FROMDB_FB* pNetMsg );
	void		GetVehicleInfoFromDBError( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_VEHICLE_GET_FROMDB_ERROR* pNetMsg );
	void		SaveVehicle( DWORD dwClientID, DWORD dwGaeaID, bool bLeaveFieldServer );
	void		SetActiveVehicle ( DWORD dwClientID, DWORD dwGaeaID, bool bActive );
	void		GetVehicleItemInfo ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_VEHICLE_REQ_ITEM_INFO* pNetMsg );

	/* anti-zoomout cheat fix, SeiferXIII 2020/05/17 */
	BOOL		ReqZoomOutCheatDetected ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_ZOOMOUT_CHEAT_DETECTED* pNetMsg );

	void		GerberSecDetSpdHack ( DWORD dwClientID, DWORD dwGaeaID );
	//void		GerberHackShieldHeartbeat ( DWORD dwClientID, DWORD dwGaeaID );

	//	���� �޽��� ó��
	void		ReserveMessage( DWORD dwClientID, DWORD dwGaeaID, CTime time, LPVOID nmg );
	void		ReserveMessage( DWORD dwClientID, DWORD dwGaeaID, DWORD dwLatterSec, LPVOID nmg );
	void		ReserveMessageProcess();

	// ��ȯ��
	
	/*skill summon, Juver, 2017/10/09 */
	PGLSUMMONFIELD CreateSummon ( SUMMON_DATA_SKILL sdata, DWORD dwOwnerGaeaId );
	BOOL		DropSummon ( PGLSUMMONFIELD pSummon, SNATIVEID sMapID );
	BOOL		DropOutSummon ( DWORD dwGUID );
	PGLSUMMONFIELD GetSummon ( DWORD dwGUID ) const;
	void		ReserveDropOutSummon ( DWORD dwGuID ) { m_reqDropOutSummon.push_back (dwGuID); }
	void		ClearReserveDropOutSummon ();

	//	��Ȱ ��ų ��� ����
	void		SetNonRebirth ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_NON_REBIRTH_REQ* pNetMsg );
	// QBox On/Off �ɼ�
	void		ReqQBoxEnable ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_QBOX_OPTION_REQ_FLD* pNetMsg );

	/*charinfoview , Juver, 2017/11/12 */
	void		SetPrivateStats( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_PRIVATE_STATS_REQ* pNetMsg );
	void		SetDisTrade( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_DISTRADE_REQ* pNetMsg );

	//	Ŭ��������ġ ��ŷ ��û
	BOOL	ReqClubDeathMatchRanking ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_CLUB_DEATHMATCH_RANKING_REQ* pNetMsg );
	/*PartySearch - Added By Bubu*/
	BOOL	ReqSearchPartyList ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GET_PARTYLIST* pNetMsg );

	/*dmk14 ingame ranking*/
	BOOL	ReqPlayerRanking ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_MSG_REQ_PLAYERRANKING* pNetMsg );

public:
	BOOL RequestMustLeaveMap ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REQ_MUST_LEAVE_MAP* pNetMsg );
	BOOL RequestGateOutReq ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETREQ_GATEOUT_REQ* pNetMsg );
	BOOL RequestReBirth ( const DWORD dwGaeaID, const SNATIVEID &sNID_Map, const DWORD dwGenGate, const D3DXVECTOR3 &_vPos );
	BOOL RequestMoveMapPC ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETREQ_GATEOUT *pNetMsg );
	BOOL RequestLandIn ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETREQ_LANDIN *pNetMsg );

	BOOL RequestFieldSvrOut ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_FIELDSVR_OUT *pNetMsg );
	BOOL RequestReBirthOut ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REBIRTH_OUT *pNetMsg );

	BOOL RequestPassenger ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_PASSENGER *pNetMsg );
	BOOL RequestPassengerTarAns ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_PASSENGER_TAR_ANS *pNetMsg );
	BOOL RequestPassengerCancel ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_PASSENGER_CANCEL *pNetMsg );

	BOOL RequestTrade ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE *pNetMsg );
	BOOL RequestTradeTarAns ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE_TAR_ANS *pNetMsg );

	BOOL RequestTradeMoney ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE_MONEY *pNetMsg );
	BOOL RequestTradeItemResist ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE_ITEM_REGIST *pNetMsg );
	BOOL RequestTradeItemReMove ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE_ITEM_REMOVE *pNetMsg );

	BOOL RequestTradeAgree ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE_AGREE *pNetMsg );
	BOOL RequestTradeCancel ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE_CANCEL *pNetMsg );

	/*trade lock, Juver, 2018/01/02 */
	BOOL RequestTradeLock ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_TRADE_LOCK *pNetMsg );

	BOOL RequestFieldSvrCharChk ( DWORD dwClientID, GLMSG::SNETPC_FIELDSVR_CHARCHK *pNetMsg );

	BOOL RequestConfrontPartyChkMbr ( GLMSG::SNETPC_CONFRONTPTY_CHECKMBR2_FLD *pNetMsg );
	BOOL RequestConfrontParty ( GLMSG::SNETPC_CONFRONTPTY_START2_FLD *pNetMsg );
	BOOL RequestConfrontPartyEnd ( GLMSG::SNETPC_CONFRONTPTY_END2_FLD *pNetMsg );

	BOOL RequestConfrontClubChkMbr ( GLMSG::SNET_CONFRONTCLB_CHECKMBR_FLD *pNetMsg );
	BOOL RequestConfrontClub ( GLMSG::SNETPC_CONFRONTCLB_START2_FLD *pNetMsg );
	BOOL RequestConfrontClubEnd ( GLMSG::SNETPC_CONFRONTCLB_END2_FLD *pNetMsg );

	BOOL RequestClubRank2Fld ( GLMSG::SNET_CLUB_RANK_2FLD *pNetMsg );
	BOOL RequestClubInfo ( GLMSG::SNET_CLUB_INFO_2FLD *pNetMsg );
	BOOL RequestClubDissolution2Fld ( GLMSG::SNET_CLUB_DISSOLUTION_2FLD *pNetMsg );
	BOOL RequestClubDel2Fld ( GLMSG::SNET_CLUB_DEL_2FLD *pNetMsg );
	
	BOOL RequestClubAdd2Fld ( GLMSG::SNET_CLUB_MEMBER_ADD_2FLD *pNetMsg );
	BOOL RequestClubDel ( GLMSG::SNET_CLUB_MEMBER_DEL_2FLD *pNetMsg );
	BOOL RequestClubMarkChange ( GLMSG::SNET_CLUB_MARK_CHANGE_2FLD *pNetMsg );
	BOOL RequestClubSubMaster ( GLMSG::SNET_CLUB_SUBMASTER_FLD *pNetMsg );
	BOOL RequestClubAuthority ( GLMSG::SNET_CLUB_AUTHORITY_FLD *pNetMsg );	

	BOOL RequestChargedItem2Inven ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_CHARGED_ITEM2_INVEN *pNetMsg );

	BOOL RequestConftSPtyExp ( GLMSG::SNET_CONFT_SPTY_EXP_FLD *pNetMsg );

	BOOL RequestGenItemFieldFB ( GLMSG::SNET_REQ_GENITEM_FLD_FB * pNetMsg );

	BOOL RequestInvenRecallThisSvr ( GLChar* pPC, SNATIVEID sMAPID, DWORD dwGATEID, D3DXVECTOR3 vPOS );
	BOOL RequestInvenRecall ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REQ_INVEN_RECALL *pNetMsg );
	BOOL RequestBus ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REQ_BUS *pNetMsg );
	BOOL RequestTaxi ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REQ_TAXI *pNetMsg );
	BOOL RequestTaxiNpcPos ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REQ_TAXI_NPCPOS *pNetMsg );
	BOOL Request2FriendCK ( GLMSG::SNETPC_2_FRIEND_CK *pNetMsg );
	BOOL RequestMove2CharPos ( DWORD dwClientID, GLMSG::SNETPC_GM_MOVE2CHAR_POS *pNetMsg );

	BOOL RequestInvenTeleport ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REQ_INVEN_TELEPORT *pNetMsg );
	BOOL RequestInvenTeleportThisSvr ( GLChar* pPC, SNATIVEID sMAPID, D3DXVECTOR3 vPOS );

	BOOL RequestCreateInstantMapReq ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETREQ_CREATE_INSTANT_MAP_REQ *pNetMsg );
	BOOL RequestCreateInstantMap  ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETREQ_CREATE_INSTANT_MAP_FLD *pNetMsg );

	void DeleteInstantMap( const DWORD i );


	BOOL RequestNpcRecall( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_INVEN_NPC_RECALL *pNetMsg );
	BOOL RequestNpcCommission( GLMSG::SNET_INVEN_NPC_COMMISSION_FB* pNetMsg );
	/*QItem Inven*/
	BOOL UseRanLifeLoadLevelCard(GLChar& actor);
	BOOL ReqInvenQItem(DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_INVEN_QITEM* pNetMsg);
	
	/*event map move, Juver, 2017/08/25 */
	BOOL EventMoveMap ( DWORD dwCharID, SNATIVEID sMapID, WORD wPosX, WORD wPosY, BOOL bCheckCurMap = TRUE, BOOL bCalculatePos = TRUE );

	/*pvp tyranny, Juver, 2017/08/25 */
	BOOL TyrannyMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap = TRUE, BOOL bSkipMapRequire = FALSE, BOOL bSuppressRecallFB = FALSE );
	void TyrannyResetBuff( GLMSG::SNETPC_TYRANNY_A2F_BUFF_RESET *pNetMsg );
	void TyrannyRewardBuff( GLMSG::SNETPC_TYRANNY_A2F_BUFF_REWARD *pNetMsg );
	void TyrannyBattleBuff( GLMSG::SNETPC_TYRANNY_A2F_BUFF_BATTLE *pNetMsg );

	/*ufdev emperium 22-07-69*/
	BOOL EmperiumMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap = TRUE );
	void EmperiumBattleBuff( GLMSG::SNETPC_EMPERIUM_A2F_BUFF_BATTLE *pNetMsg );

	/*school wars, Juver, 2018/01/19 */
	BOOL SchoolWarsMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap = TRUE );

	/*pvp capture the flag, Juver, 2018/01/29 */
	void CaptureTheFlagPlayerTeam( GLMSG::SNETPC_CAPTURE_THE_FLAG_A2F_PLAYER_TEAM *pNetMsg );
	BOOL CaptureTheFlagMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap = TRUE );

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking
	BOOL ReqGlobalRankingKillUpdate(STOP_RANK_KILL sTopKill, BOOL bWIN);
	BOOL ReqGlobalRankingKillUpdateBr(STOP_RANK_KILL_BR sTopKill, BOOL bWIN);
	BOOL ReqGlobalRankingKillUpdateSw(STOP_RANK_KILL_SW sTopKill, BOOL bWIN);
	BOOL ReqGlobalRankingKillUpdateAr(STOP_RANK_KILL_AR sTopKill, BOOL bWIN);
	BOOL ReqGlobalRankingKillUpdateSh(STOP_RANK_KILL_SH sTopKill, BOOL bWIN);
	BOOL ReqGlobalRankingKillUpdateEx(STOP_RANK_KILL_EX sTopKill, BOOL bWIN);
	BOOL ReqGlobalRankingKillUpdateSc(STOP_RANK_KILL_SC sTopKill, BOOL bWIN);
	BOOL ReqGlobalRankingKillUpdateAs(STOP_RANK_KILL_AS sTopKill, BOOL bWIN);
	/* 7-3-23, pk resurrection - ufdev*/
	BOOL ReqGlobalRankingResuUpdate(STOP_RANK_RESU sTopResu, BOOL bRESU);
	/*9-30-23, Guild Real Time Update - ufdev*/
	BOOL ReqGlobalRankingGuildUpdate(STOP_RANK_GUILD sTopGuild, BOOL bWIN, BOOL bRESU);
	BOOL ReqGlobalRankingMMRUpdate(STOP_RANK_MMR sTopMMR, BOOL bGainMMR);
	/////////////////////////////////////////////////////////////////////////////

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CharView
	BOOL ReqCharView(DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_REQ_CHAR_VIEW_AGT* pNetMsg);
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	BOOL FreePKMoveMap(DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap = TRUE);

public:
	BOOL ServerClubBattleStart ( GLMSG::SNET_CLUB_BATTLE_START_FLD *pNetMsg );
	BOOL ServerClubBattleEnd ( GLMSG::SNET_CLUB_BATTLE_END_FLD *pNetMsg );
	
	BOOL ServerClubDeathMatchReady( GLMSG::SNET_CLUB_DEATHMATCH_READY_FLD *pNetMsg );
	BOOL ServerClubDeathMatchStart ( GLMSG::SNET_CLUB_DEATHMATCH_START_FLD *pNetMsg );
	BOOL ServerClubDeathMatchEnd ( GLMSG::SNET_CLUB_DEATHMATCH_END_FLD *pNetMsg );
	
	BOOL ServerClubCertify ( GLMSG::SNET_CLUB_CERTIFIED_FLD *pNetMsg );
	BOOL ServerClubGuidCommission ( GLMSG::SNET_CLUB_GUID_COMMISSION_FLD *pNetMsg );
	BOOL ServerClubNotice ( GLMSG::SNET_CLUB_NOTICE_FLD *pNetMsg );
	BOOL ServerClubStorageGetDB ( GLMSG::SNET_CLUB_STORAGE_GET_DB *pNetMsg );
	BOOL ServerClubInComeDn ( DWORD dwClientID, GLMSG::SNET_CLUB_INCOME_DN *pNetMsg );
	BOOL ServerClubAllianceAddFld ( GLMSG::SNET_CLUB_ALLIANCE_ADD_FLD *pNetMsg );
	BOOL ServerClubAllianceDel ( GLMSG::SNET_CLUB_ALLIANCE_DEL_FLD *pNetMsg );
	BOOL ServerClubAllianceDis ( GLMSG::SNET_CLUB_ALLIANCE_DIS_FLD *pNetMsg );

	BOOL ServerClubBattleBeginFld ( GLMSG::SNET_CLUB_BATTLE_BEGIN_FLD *pNetMsg );
	BOOL ServerClubBattleOverFld ( GLMSG::SNET_CLUB_BATTLE_OVER_FLD *pNetMsg );
	BOOL ServerClubBattleKillUpdate( GLMSG::SNET_CLUB_BATTLE_KILL_UPDATE_FLD *pNetMsg );
	BOOL ServerClubBattleLastKillUpdate( GLMSG::SNET_CLUB_BATTLE_LAST_KILL_UPDATE_FLD *pNetMsg );

	BOOL ServerLevelEventEnd( GLMSG::SNET_LEVEL_EVENT_END_FLD *pNetMsg );
	BOOL ServerLevelEventWarning( GLMSG::SNET_LEVEL_EVENT_WARNING_FLD * pNetMsg );
	BOOL ServerLevelEventCountdown( GLMSG::SNET_LEVEL_EVENT_COUNTDOWN_FLD * pNetMsg );

	/*dmk14 slot event*/
	BOOL ServerSlotEventGen( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_SLOT_EVENT_GEN_FLD * pNetMsg );

	BOOL ServerFieldInfoReset ( GLMSG::SNET_FIELDINFO_RESET *pNetMsg );
	BOOL ServerSchoolFreePk ( GLMSG::SNETPC_SCHOOLFREEPK_FLD *pNetMsg );

	BOOL ServerCtrlPeriod ( GLMSG::SNET_PERIOD *pNetMsg );
	BOOL ServerCtrlWeather ( GLMSG::SNETSERVER_CTRL_WEATHER *pNetMsg );
	BOOL ServerCtrlWeather2 ( GLMSG::SNETSERVER_CTRL_WEATHER2 *pNetMsg );
	BOOL ServerCtrlTime ( GLMSG::SNETSERVER_CTRL_TIME *pNetMsg );
	BOOL ServerCtrlMonth ( GLMSG::SNETSERVER_CTRL_MONTH *pNetMsg );
	BOOL ServerCtrlGenItemHold ( GLMSG::SNETSERVER_CTRL_GENITEMHOLD *pNetMsg );
	BOOL ServerCtrlPlayerKillingMode ( GLMSG::SNET_SERVER_PLAYERKILLING_MODE *pNetMsg );
	BOOL ServerCtrlCharDropOutForced ( GLMSG::SNET_DROP_OUT_FORCED *pNetMsg );


public:
	BOOL GMCtrolMove2Gate ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOVE2GATE_FLD *pNetMsg );
	//BOOL GMCtrolMove2Gate ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOVE2GATE *pNetMsg );
	BOOL GMCtrolMove2MapPos ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOVE2MAPPOS_FLD *pNetMsg );

	BOOL GMCtrlWhereNpc ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_WHERE_NPC_FLD *pNetMsg );
	BOOL GMCtrolWherePcPos ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_WHERE_PC_POS *pNetMsg );
	BOOL GMCtrlWarningMSG ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_WARNING_MSG_FLD* pNetMsg );

	BOOL GMCtrolBigHead ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_BIGHEAD *pNetMsg );
	BOOL GMCtrolBigHand ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_BIGHAND *pNetMsg );

	/*private market set, Juver, 2018/01/02 */
	BOOL GMCtrolSetPrivateMarket ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_SET_PRIVATE_MARKET *pNetMsg );

	/*megaphone set, Juver, 2018/01/02 */
	BOOL GMCtrolSetMegaPhone ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_SET_MEGAPHONE *pNetMsg );

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	//BOOL GMCtrolFreePK ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_FREEPK *pNetMsg );
	/////////////////////////////////////////////////////////////////////////////

	BOOL GMKicUser( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_KICK_USER_PROC_FLD* pNetMsgFld );
	BOOL GMCtrolShowMeTheMoney( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_SHOWMETHEMONEY_FLD* pNetMsgFld );

	BOOL GMCtrolMobGen ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOB_GEN_FLD *pNetMsg );
	BOOL GMCtrolMobDel ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOB_DEL_FLD *pNetMsg );

	BOOL GMCtrolMoPrintCrowList ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_PRINT_CROWLIST_FLD *pNetMsg );

	BOOL GMCtrolMobGenEx ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOB_GEN_EX_FLD *pNetMsg );
	BOOL GMCtrolMobDelEx ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOB_DEL_EX_FLD *pNetMsg );

	BOOL GMCtrolEventEx ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_EVENT_EX *pNetMsg );
	BOOL GMCtrolEventExEnd ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_EVENT_EX_END *pNetMsg );

	BOOL GMCtrolLimitEventBegin ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_LIMIT_EVENT_BEGIN *pNetMsg );
	BOOL GMCtrolLimitEventTimeReset ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_LIMIT_EVENT_TIME_RESET *pNetMsg );
	BOOL GMCtrolLimitEventEnd   ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_LIMIT_EVENT_END *pNetMsg );

	BOOL GMCtrolMobLevel ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOB_LEV *pNetMsg );
	BOOL GMCtrolMobLevelClear ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_MOB_LEV_CLEAR *pNetMsg );
	BOOL GMCtrolChatBlockFld ( GLMSG::SNET_GM_CHAT_BLOCK_FLD *pNetMsg );
	BOOL GMCtrolCharInfoFld ( GLMSG::SNET_GM_CHAR_INFO_FLD *pNetMsg );
	BOOL UserCtrolCharInfoFld ( GLMSG::SNET_USER_CHAR_INFO_FLD *pNetMsg );

	BOOL RequestViewAllPlayer ( GLMSG::SNET_GM_VIEWALLPLAYER_FLD_REQ *pNetMsg );

	BOOL ReqClubMemberRename ( GLMSG::SNET_CLUB_MEMBER_RENAME_FLD* pNetMsg );

	BOOL ReqSearchShopItem ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_PMARKET_SEARCH_ITEM* pNetMsg );
	BOOL ReqSearchResultShopItem ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_PMARKET_SEARCH_ITEM_RESULT_REQ* pNetMsg );

	BOOL RequestShopInfo ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_GM_SHOP_INFO_REQ *pNetMsg );

	BOOL CyberCafeClassUpdate ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_CYBERCAFECLASS_UPDATE *pNetMsg );

	void CheckMarketState( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_MARKETCHECK *pNetMsg );

	BOOL VietnamAllInitTime ( GLMSG::SNETPC_VIETNAM_ALLINITTIME *pNetMsg );

	BOOL MsgVietTimeReset( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_VIETNAM_TIME_REQ_FB *pNetMsg ); //vietnamtest%%% && vietnamtest2

	BOOL MsgDropCharFromAgent( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_DROPCHAR_TOFIELD* pNetMsgFld );

	/* Boss View ufdev */
	BOOL MsgBossDetailsReq ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNETPC_BOSS_DETAILS_REQ* pNetMsgFld );


public:
	BOOL ValidCheckTarget ( GLLandMan* pLandMan, STARGETID &sTargetID );

	GLACTOR* GetTarget ( const GLLandMan* pLandMan, const STARGETID &sTargetID );
	const D3DXVECTOR3& GetTargetPos ( const GLLandMan* pLandMan, const STARGETID &sTargetID );
	WORD GetTargetBodyRadius ( GLLandMan* pLandMan, STARGETID &sTargetID );

	GLARoundSlot* GetARoundSlot ( const STARGETID &sTargetID );

public:
	GLLandMan* GetByMapID ( const SNATIVEID &sMapID );
	GLLandMan* GetRootMap ();
	void	   SetMapState();
//	GLLANDMANLIST& GetLandManList ()	{ return m_LandManList; }
	VEC_LANDMAN GetLandMan() { return m_vecLandMan; }

	DWORD	GetInstantMapNum()		{ return m_dwInstantMapNum; }
	DWORD	GetInstantMapNum2()		{ return (DWORD)m_vecInstantMapId.size(); }

protected:
	HRESULT InsertMap ( GLLandMan* pNewLandMan );
	HRESULT CreateInstantMap( SNATIVEID sDestMapID, SNATIVEID sInstantMapID, DWORD dwGaeaID, DWORD dwPartyID );
	GLLandMan* GetInstantMapByMapID ( const SNATIVEID &sMapID );

public:
	HRESULT Create ( DWORD dwMaxClient, DxMsgServer *pMsgServer, DxConsoleMsg* pConsoleMsg, GLDBMan* pDBMan, int nServiceProvider, const char* szMapList=NULL, DWORD dwFieldSID=FIELDSERVER_MAX, int nChannel=0, BOOL bUseIntelTBB = FALSE );
	HRESULT Create4Level ( LPDIRECT3DDEVICEQ pd3dDevice );
	HRESULT CleanUp ();

	void SetUpdate ( BOOL bUpdate )		{ m_bUpdate = bUpdate; }

public:
	HRESULT ClearDropObj ();

public:
	HRESULT OneTimeSceneInit();

public:
	HRESULT FrameMove ( float fTime, float fElapsedTime );
	void	FrameMoveInstantMap( float fElapsedTime );
	void	FrameMoveLandMan( float fTime, float fElapsedTime );
	HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice, CLIPVOLUME &cv );

protected:
	BOOL ChatMsgProc ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );

public:
	HRESULT MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );

public:
	void SENDTOALLCLIENT ( LPVOID nmg );
	void SENDTOCLIENT ( DWORD dwClientID, LPVOID nmg );
	void SENDTOAGENT ( DWORD dwClientID, LPVOID nmg );
	void SENDTOAGENT ( LPVOID nmg );

	void SENDTOPARTYCLIENT ( DWORD dwPartyID, LPVOID nmg );
	void SENDTOCLUBCLIENT ( DWORD dwClubID, LPVOID nmg );
	
	void SENDTOCLIENT_ONMAP ( DWORD dwMapID, LPVOID nmg );
	void SENDTOCLUBCLIENT_ONMAP ( DWORD dwMapID, DWORD dwClubID, LPVOID nmg );
	void SENDTOCLIENTPLAYERCLUB_ONMAP ( DWORD dwMapID, DWORD dwClubID, LPVOID nmg );
	/*ufdev gm camera*/
	void SENDTOGM_ONMAP ( DWORD dwMapID, LPVOID nmg );

	void SendAgentQuestNpcPos();

public:
	void	PkRankAdd( DWORD dwKilled, DWORD dwKiller, bool bResu );

protected:
	GLGaeaServer(void);

public:
	~GLGaeaServer(void);

public:
	static GLGaeaServer& GetInstance();

public:
	void CHECKVALID();
};

//-----------------------------------------------------------------------------------------
inline PGLPETFIELD GLGaeaServer::GetPET ( DWORD dwGUID ) const
{
	if ( dwGUID >= m_dwMaxClient )	return NULL;
	return m_PETArray[dwGUID];
}

inline PGLSUMMONFIELD GLGaeaServer::GetSummon ( DWORD dwGUID ) const
{
	if ( dwGUID >= m_dwMaxClient )	return NULL;
	return m_SummonArray[dwGUID];
}


inline PGLCHAR GLGaeaServer::GetChar ( DWORD dwID ) const
{
	if ( dwID >= m_dwMaxClient )	return NULL;
	return m_PCArray[dwID];
}

inline PGLCHAR GLGaeaServer::GetCharID ( DWORD dwCharID )
{
	CLIENTMAP_ITER pos = m_mapCHARID.find(dwCharID);
	if ( pos==m_mapCHARID.end() )		return NULL;

	return GetChar ( (*pos).second );
}

/////////////////////////////////////////////////////////////////////////////
// LG-7 AutoSystem
inline PGLCHAR GLGaeaServer::GetChar(std::string strName)
{
	GLCHAR_MAP_ITER pos = m_PCNameMap.find(strName);
	if (pos == m_PCNameMap.end())		return NULL;

	PGLCHAR pGLChar = (*pos).second;

	return pGLChar;
}
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 GlobalRanking
inline PGLCHAR GLGaeaServer::GetCharClientID(DWORD dwClientID)
{
	CLIENTMAP_ITER iter		= m_mapCHARID.begin();
	CLIENTMAP_ITER iter_end	= m_mapCHARID.end();

	for (; iter != iter_end; iter++)
	{
		PGLCHAR pChar = GetChar((*iter).second);
		if (pChar->m_dwClientID == dwClientID)
			return GetChar((*iter).second);
	}

	return NULL;
}
/////////////////////////////////////////////////////////////////////////////

inline void GLGaeaServer::SENDTOAGENT ( DWORD dwClientID, LPVOID nmg )
{
	CLIENTMAP_ITER client_iter = m_PCClientIDMAP.find ( dwClientID );
	if ( client_iter != m_PCClientIDMAP.end() )
	{
		PGLCHAR pChar = GetChar ( client_iter->second );
		if ( pChar && pChar->IsServerAI() ) return;
	}
	if ( m_pMsgServer )
		m_pMsgServer->SendAgent ( dwClientID, nmg );
}

inline void GLGaeaServer::SENDTOAGENT ( LPVOID nmg )
{
	if ( m_pMsgServer )
		m_pMsgServer->SendAgent ( nmg );
}

inline void GLGaeaServer::SENDTOPARTYCLIENT ( DWORD dwPartyID, LPVOID nmg )
{
	m_cPartyFieldMan.SendMsgToMember ( dwPartyID, (NET_MSG_GENERIC*) nmg );
}

inline void CONSOLEMSG_WRITE ( const char* msg, ... )
{
	GASSERT ( msg && "CONSOLEMSG_WRITE()" );

	DxConsoleMsg* pConsoleMsg = GLGaeaServer::GetInstance().GetConsoleMsg();
	if ( !pConsoleMsg )		return;

	char sbuf[C_BUFFER_SIZE];
	
	va_list ap;
	va_start(ap, msg);
	StringCbVPrintf ( sbuf, C_BUFFER_SIZE, msg, ap);
	va_end(ap);	

	pConsoleMsg->Write( LOG_CONSOLE, sbuf );
}

inline void TEXTCONSOLEMSG_WRITE ( const char* msg, ... )
{
	GASSERT ( msg && "CONSOLEMSG_WRITE()" );

	DxConsoleMsg* pConsoleMsg = GLGaeaServer::GetInstance().GetConsoleMsg();
	if ( !pConsoleMsg )		return;

	char sbuf[C_BUFFER_SIZE];

	va_list ap;
	va_start(ap, msg);
	StringCbVPrintf ( sbuf, C_BUFFER_SIZE, msg, ap);
	va_end(ap);	

	pConsoleMsg->Write( LOG_TEXT_CONSOLE, sbuf );
}

inline void HACKINGLOG_WRITE ( const char* msg, ... )
{
	GASSERT ( msg && "DEBUGMSG_WRITE()" );

	char sbuf[C_BUFFER_SIZE];

	va_list ap;
	va_start(ap, msg);
	StringCbVPrintf ( sbuf, C_BUFFER_SIZE, msg, ap);
	va_end(ap);	

	CDebugSet::ToHackingFile( sbuf );

	DxConsoleMsg* pConsoleMsg = GLGaeaServer::GetInstance().GetConsoleMsg();
	if ( !pConsoleMsg )		return;

	pConsoleMsg->Write ( LOG_CONSOLE, sbuf );
}

inline void BILLIONUPDATE_WRITE ( const char* msg, ... )
{
	GASSERT ( msg && "DEBUGMSG_WRITE()" );

	char sbuf[C_BUFFER_SIZE];

	va_list ap;
	va_start(ap, msg);
	StringCbVPrintf ( sbuf, C_BUFFER_SIZE, msg, ap);
	va_end(ap);	

//	CDebugSet::ToBillionUpdateFile( sbuf );

	/*DxConsoleMsg* pConsoleMsg = GLGaeaServer::GetInstance().GetConsoleMsg();
	if ( !pConsoleMsg )		return;

	pConsoleMsg->Write ( LOG_CONSOLE, sbuf );*/
}


inline void DEBUGMSG_WRITE ( const char* msg, ... )
{
	GASSERT ( msg && "DEBUGMSG_WRITE()" );

	char sbuf[C_BUFFER_SIZE];
	
	va_list ap;
	va_start(ap, msg);
	StringCbVPrintf ( sbuf, C_BUFFER_SIZE, msg, ap);
	va_end(ap);	

	CDebugSet::ToLogFile ( sbuf );

	DxConsoleMsg* pConsoleMsg = GLGaeaServer::GetInstance().GetConsoleMsg();
	if ( !pConsoleMsg )		return;

	pConsoleMsg->Write ( LOG_CONSOLE, sbuf );
}

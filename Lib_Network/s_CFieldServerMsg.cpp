#include "stdafx.h"
#include "s_CFieldServer.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMControlMessages.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeTownField.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHuntPreflightField.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMEvent.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMGuildControl.h"
#include "s_CIPFilter.h"
#include "s_CRanLifeVirtualMsg.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterStateField.h"
#include "RanLifeFreshProfileSqlExport.h"
#include "../Lib_Client/G-Logic/GLPetField.h"
#include "OfflinePlayerDbBarrier.inl"
#include "OfflinePlayerFieldRuntime.inl"

namespace
{
    struct RanLifeHuntFieldProbe
    {
        GLGaeaServer& field;
        explicit RanLifeHuntFieldProbe(GLGaeaServer& value) : field(value) {}
        bool ValidMap(unsigned map) const { return RanLife::ValidHuntMap(map); }
        bool Stopping() const { return field.IsReserveServerStop() != FALSE; }
        bool EligibleMap(unsigned map) const
        {
            return RanLife::IsMonsterSpawnMap(field.GetByMapID(SNATIVEID(DWORD(map))));
        }
        bool LiveSpawnPosition(unsigned map,unsigned radius,unsigned operation)
        {
            RanLife::UInt32 seed=(GetTickCount() ^ operation ^ map) | 1U;
            RanLife::Point position;
            // user=0 is a probe, not an AI identity and never creates an actor.
            return RanLife::ResolveMonsterSpawn(field,map,0,radius,seed,position);
        }
    };
	const EMNET_MSG NET_MSG_AI_ADMIN_LOCAL = EMNET_MSG(NET_MSG_BASE + 3999);
	enum EAI_ADMIN_ACTION { AI_ADMIN_STATUS = 1, AI_ADMIN_CHAR_STATUS, AI_ADMIN_AFK_START, AI_ADMIN_AFK_STOP, AI_ADMIN_SPAWN, AI_ADMIN_DESPAWN, AI_ADMIN_SPAWN_MANY, AI_ADMIN_DESPAWN_ALL, AI_ADMIN_LIFE_START, AI_ADMIN_LIFE_STOP, AI_ADMIN_LIFE_STATUS, AI_ADMIN_LIFE_HUNT, AI_ADMIN_PERSIST_CREATE, AI_ADMIN_PERSIST_LOAD, AI_ADMIN_PERSIST_SAVE, AI_ADMIN_PERSIST_UNLOAD, AI_ADMIN_PERSIST_STATUS, AI_ADMIN_LIFE_SUMMON, AI_ADMIN_LIFE_LOADOUT, AI_ADMIN_POPULATION_CREATE, AI_ADMIN_INTEGRATED_START, AI_ADMIN_INTEGRATED_STOP, AI_ADMIN_INTEGRATED_STATUS, AI_ADMIN_EXPORT_FRESH_PROFILES_SQL };
	struct SAI_ADMIN_LOCAL
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		DWORD dwAction;
		DWORD dwCount;
		DWORD dwMarkerCharID;
		char szAIName[CHAR_SZNAME];
		SAI_ADMIN_LOCAL(DWORD action, DWORD charID, const char* aiName = NULL, DWORD count = 1) : dwCharID(charID), dwAction(action), dwCount(count), dwMarkerCharID(0)
		{
			nmg.dwSize = sizeof(SAI_ADMIN_LOCAL);
			nmg.nType = NET_MSG_AI_ADMIN_LOCAL;
			szAIName[0] = 0;
			if (aiName) { _snprintf(szAIName, sizeof(szAIName), "%s", aiName); szAIName[sizeof(szAIName)-1] = 0; }
		}
	};
}

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

int CFieldServer::InsertMsg(
	int nClient,
	void* pMsg )
{
    if (NULL != pMsg)
	{
		NET_MSG_GENERIC* pNmg = (NET_MSG_GENERIC*) pMsg;
		return m_pRecvMsgManager->MsgQueueInsert(nClient, pNmg, pNmg->dwSize, true) ? 0 : NET_ERROR;
	}
	return 0;
}

int CFieldServer::MsgProcess(
	MSG_LIST* pMsg )
{
	if (pMsg == NULL) return NET_ERROR;

	NET_MSG_GENERIC* nmg = reinterpret_cast<NET_MSG_GENERIC*> (pMsg->Buffer);

	if (nmg == NULL) return NET_ERROR;

    if ( nmg->dwSize > NET_DATA_BUFSIZE ) return NET_ERROR;
	if (!OfflinePlayer::Transport::SharedAdapter().AllowQueuedDispatch(pMsg)) return NET_OK;
	if (ProcessOfflinePlayer(pMsg)) return NET_OK;
	// Console AI/AFK controls enter through the normal Field queue and may only be injected locally.
	if (pMsg->bLocalOrigin && nmg->nType == NET_MSG_AI_ADMIN_LOCAL)
	{
		if (nmg->dwSize != sizeof(SAI_ADMIN_LOCAL)) return NET_ERROR;
		SAI_ADMIN_LOCAL* request = (SAI_ADMIN_LOCAL*)nmg;
		GLGaeaServer& field = GLGaeaServer::GetInstance();
		if (request->dwAction == AI_ADMIN_EXPORT_FRESH_PROFILES_SQL)
		{
			char exportPath[MAX_PATH] = {0};
			const DWORD pathLength = GetModuleFileNameA(NULL, exportPath, MAX_PATH);
			char* tail = strrchr(exportPath, '\\');
			if (!pathLength || pathLength >= MAX_PATH || !tail ||
				FAILED(StringCchCopyA(tail + 1, MAX_PATH - (tail + 1 - exportPath),
					"RanLifeAI-FreshProfiles.sql"))) return NET_ERROR;
			const bool exported = RanLifeExportFreshProfilesSql(exportPath);
			CConsoleMessage::GetInstance()->Write(
				exported ? "FRESH_PROFILES_EXPORTED_500: %s (temp data only; no DB changes)" :
				"FRESH_PROFILE_EXPORT_FAILED: %s (check loaded starters/group0; output must not exist)",
				exportPath);
			return exported ? NET_OK : NET_ERROR;
		}
		if (request->dwAction == AI_ADMIN_POPULATION_CREATE)
		{
			BOOL ok = field.ProvisionRanLifePopulation(request->dwCharID,
				request->dwCount);
			CConsoleMessage::GetInstance()->Write(
				"RanLife population-create request: %s template=%u target=%u",
				ok ? "ok" : "incomplete", request->dwCharID, request->dwCount);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_INTEGRATED_START)
		{
			CConsoleMessage::GetInstance()->Write(
				"RanLife: use map-scoped GM commands to persist a deployment");
			return 0;
		}
		if (request->dwAction == AI_ADMIN_INTEGRATED_STOP ||
			request->dwAction == AI_ADMIN_INTEGRATED_STATUS)
		{
			if (request->dwAction == AI_ADMIN_INTEGRATED_STOP)
			{
				if (!COdbcManager::GetInstance()->StopRanLifeDesiredStates(
					field.GetFieldSvrID(),DWORD(field.GetServerChannel()),0,DWORD(-1)))
					return NET_ERROR;
				field.StopRanLifeIntegratedPopulation();
			}
			field.StatusRanLifeIntegratedPopulation();
			return 0;
		}
		if (request->dwAction == AI_ADMIN_PERSIST_STATUS)
		{
			field.StatusRanLifePersistentAI();
			return 0;
		}
		if (request->dwAction == AI_ADMIN_PERSIST_CREATE)
		{
			DWORD userNum = 0, charNum = 0;
			BOOL ok = field.ProvisionRanLifePersistentAI(request->dwCharID,
				request->szAIName, userNum, charNum);
			CConsoleMessage::GetInstance()->Write(
				"RanLife persist-create: %s template=%u user=%u char=%u",
				ok ? "ok" : "failed", request->dwCharID, userNum, charNum);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_PERSIST_LOAD)
		{
			DWORD charNum = 0;
			BOOL ok = field.LoadRanLifePersistentAI(request->dwCharID, charNum);
			CConsoleMessage::GetInstance()->Write(
				"RanLife persist-load: %s user=%u char=%u",
				ok ? "ok" : "failed", request->dwCharID, charNum);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_PERSIST_SAVE || request->dwAction == AI_ADMIN_PERSIST_UNLOAD)
		{
			BOOL ok = request->dwAction == AI_ADMIN_PERSIST_SAVE ?
				field.SaveRanLifePersistentAI(request->dwCharID) :
				field.UnloadRanLifePersistentAI(request->dwCharID);
			CConsoleMessage::GetInstance()->Write(
				"RanLife %s: %s user=%u",
				request->dwAction == AI_ADMIN_PERSIST_SAVE ? "persist-save" : "persist-unload",
				ok ? "ok" : "failed", request->dwCharID);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_LIFE_HUNT)
		{
			CConsoleMessage::GetInstance()->Write("RanLife hunt: %s (one AI, class weapon range, HP>=30%%, radius 50-300, no rewards)",
				field.StartRanLifeHunt(request->dwCharID, request->dwCount) ? "accepted" : "denied");
			field.StatusRanLifeHunt();
			return 0;
		}
		if (request->dwAction == AI_ADMIN_LIFE_START)
		{
			CConsoleMessage::GetInstance()->Write("RanLife start: %s (one existing AI, same-map markers 20-500 units)",
				field.StartRanLifePilot(request->dwCharID, request->dwMarkerCharID) ? "accepted" : "denied");
			field.StatusRanLifePilot();
			return 0;
		}
		if (request->dwAction == AI_ADMIN_LIFE_SUMMON)
		{
			CConsoleMessage::GetInstance()->Write("RanLife summon: %s actor=%u marker=%u",
				field.SummonRanLifePersistentAI(request->dwCharID, request->dwMarkerCharID) ? "ok" : "denied",
				request->dwCharID, request->dwMarkerCharID);
			field.StatusRanLifePersistentAI();
			return 0;
		}
		if (request->dwAction == AI_ADMIN_LIFE_LOADOUT)
		{
			CConsoleMessage::GetInstance()->Write("RanLife loadout request: actor=%u template=%u result=%s",
				request->dwCharID, request->dwMarkerCharID,
				field.InstallRanLifeLoadout(request->dwCharID, request->dwMarkerCharID) ? "ok" : "denied");
			return 0;
		}
		if (request->dwAction == AI_ADMIN_LIFE_STOP || request->dwAction == AI_ADMIN_LIFE_STATUS)
		{
			if (request->dwAction == AI_ADMIN_LIFE_STOP) field.StopRanLifePilot();
			field.StatusRanLifePilot();
			return 0;
		}
		if (request->dwAction == AI_ADMIN_STATUS)
		{
			DWORD afkCount = 0;
			DWORD aiCount = 0;
			for (DWORD i = 0; i < field.GetMaxClient(); ++i)
			{
				PGLCHAR ch = field.GetChar(i);
				if (ch && ch->IsServerAFK()) ++afkCount;
				if (ch && ch->IsServerAI()) ++aiCount;
			}
			CConsoleMessage::GetInstance()->Write("Field status: online=%u ai=%u afk=%u", field.GetNumPC(), aiCount, afkCount);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_SPAWN || request->dwAction == AI_ADMIN_SPAWN_MANY)
		{
			DWORD spawned = 0;
			DWORD lastAICharID = 0;
			DWORD count = request->dwAction == AI_ADMIN_SPAWN ? 1 : request->dwCount;
			for (DWORD i = 0; i < count; ++i)
			{
				char aiName[CHAR_SZNAME] = {0};
				const char* requestedName = request->szAIName[0] ? request->szAIName : NULL;
				if (request->dwAction == AI_ADMIN_SPAWN_MANY && requestedName)
				{
					_snprintf(aiName, sizeof(aiName), "%.*s_%02u", CHAR_SZNAME - 5, requestedName, i + 1);
					aiName[sizeof(aiName)-1] = 0;
					requestedName = aiName;
				}
				if (!field.CreateServerAI(request->dwCharID, &lastAICharID, requestedName)) break;
				++spawned;
				PGLCHAR spawnedAI = field.GetCharID(lastAICharID);
				if (spawnedAI) CConsoleMessage::GetInstance()->Write("AI spawned CharID=%u name=%s", lastAICharID, spawnedAI->m_szName);
			}
			CConsoleMessage::GetInstance()->Write("AI spawn result=%u/%u", spawned, count);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_DESPAWN_ALL)
		{
			DWORD despawned = 0;
			for (DWORD i = 0; i < field.GetMaxClient(); ++i)
			{
				PGLCHAR ch = field.GetChar(i);
				if (!ch || !ch->IsServerAI()) continue;
				DWORD aiCharID = ch->m_dwCharID;
				if (field.DespawnServerAI(aiCharID)) ++despawned;
			}
			CConsoleMessage::GetInstance()->Write("AI despawned=%u", despawned);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_DESPAWN)
		{
			CConsoleMessage::GetInstance()->Write("AI despawn %s for CharID=%u", field.DespawnServerAI(request->dwCharID) ? "ok" : "failed (not a server AI)", request->dwCharID);
			return 0;
		}

		PGLCHAR ch = field.GetCharID(request->dwCharID);
		if (!ch)
		{
			CConsoleMessage::GetInstance()->Write("Character %u is not online in this Field", request->dwCharID);
			return 0;
		}
		if (request->dwAction == AI_ADMIN_CHAR_STATUS)
			CConsoleMessage::GetInstance()->Write("CharID=%u online=1 afk=%d", request->dwCharID, ch->IsServerAFK() ? 1 : 0);
		else if (request->dwAction == AI_ADMIN_AFK_START)
		{
			GLMSG::SNETPC_REQ_START_AFK_C2F start;
			HRESULT result = ch->MsgReqStartAFK((NET_MSG_GENERIC*)&start);
			CConsoleMessage::GetInstance()->Write("AFK start %s for CharID=%u", SUCCEEDED(result) ? "accepted" : "rejected (check zone/requirements)", request->dwCharID);
		}
		else if (request->dwAction == AI_ADMIN_AFK_STOP)
		{
			GLMSG::SNETPC_REQ_CANCEL_AFK_C2F stop;
			HRESULT result = ch->MsgReqCancelAFK((NET_MSG_GENERIC*)&stop);
			CConsoleMessage::GetInstance()->Write("AFK stop %s for CharID=%u", SUCCEEDED(result) ? "accepted" : "rejected (not AFK)", request->dwCharID);
		}
		else return NET_ERROR;
		return 0;
	}
    DWORD dwClient = pMsg->dwClient;
	if (nmg->nType == NET_MSG_FIELDSVR_CHARCHK)
	{
		// A human socket must never impersonate an Agent join probe and evict
		// another player. Check the actual transport before any slot remapping.
		if (pMsg->bLocalOrigin || dwClient != m_dwAgentSlot ||
			!m_pClientManager->IsOnline(dwClient) ||
			m_pClientManager->GetSlotType(dwClient) != NET_SLOT_AGENT ||
			nmg->dwSize != sizeof(GLMSG::SNETPC_FIELDSVR_CHARCHK)) return NET_ERROR;
		GLGaeaServer::GetInstance().MsgProcess(nmg, dwClient, GAEAID_NULL);
		return 0;
	}
	if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY_REQUEST ||
		nmg->nType == NET_MSG_RANLIFE_FIELD_OFFLINE)
	{
		// Agent is an inbound connection on Field, so its dynamic slot is in the
		// normal client range (NET_RESERVED_SLOT or higher).  Authenticate it by
		// the slot established by NET_MSG_I_AM_AGENT instead of rejecting that
		// range outright.
		if (pMsg->bLocalOrigin || dwClient != m_dwAgentSlot ||
			!m_pClientManager->IsOnline(dwClient)) return NET_ERROR;
		GLGaeaServer& field = GLGaeaServer::GetInstance();
		if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY_REQUEST)
		{
			if (nmg->dwSize != sizeof(SRANLIFE_FIELD_READY_REQUEST))
				return NET_ERROR;
			SRANLIFE_FIELD_READY_REQUEST* request =
				(SRANLIFE_FIELD_READY_REQUEST*)nmg;
			if (!request->dwGeneration) return NET_ERROR;
			PGLCHAR actor = field.GetCharID(request->dwCharNum);
			if (!actor || !actor->IsRanLifePersistent() ||
				actor->GetUserID() != request->dwUserNum) return 0;
			SRANLIFE_DBDESIRED desired;
			if (COdbcManager::GetInstance()->GetRanLifeDesiredState(request->dwUserNum,desired)!=DB_OK ||
				!desired.bActive || desired.dwFieldServerID!=field.GetFieldSvrID() ||
				desired.dwChannel!=DWORD(field.GetServerChannel()) ||
				(desired.dwMapID!=actor->m_sMapID.dwID &&
             !(desired.dwMode==RanLife::MODE_HUNT &&
               RanLife::GMEventFieldReadyProof(field,*actor,request->dwGeneration) &&
               RanLife::GMEventFieldDesiredMatches(field,*actor,desired.dwMapID,desired.dwRadius,desired.llRevision)))) return 0;
			SRANLIFE_FIELD_READY ready(request->dwUserNum, request->dwCharNum,
				field.GetFieldSvrID(), actor->m_dwGaeaID,
				request->dwGeneration);
			field.SENDTOAGENT(&ready);
			RanLife::BindHunterFieldState(field,*actor,request->dwGeneration);
			RanLife::PublishHunterFieldState(field,*actor,GetTickCount());
			return 0;
		}
		if (nmg->dwSize != sizeof(SRANLIFE_FIELD_OFFLINE)) return NET_ERROR;
		SRANLIFE_FIELD_OFFLINE* offline = (SRANLIFE_FIELD_OFFLINE*)nmg;
		PGLCHAR actor = field.GetCharID(offline->dwCharNum);
		if (!actor || !actor->IsRanLifePersistent() ||
			actor->GetUserID() != offline->dwUserNum) return 0;
		SRANLIFE_DBDESIRED desired;
		if (COdbcManager::GetInstance()->GetRanLifeDesiredState(offline->dwUserNum,desired)!=DB_OK ||
			desired.bActive) return 0; // Ignore stale offline after a newer SQL start.
		const BOOL unloaded = field.UnloadRanLifePersistentAI(
			offline->dwUserNum);
		CConsoleMessage::GetInstance()->Write(
			"RanLife Field offline: user=%u char=%u result=%s",
			offline->dwUserNum, offline->dwCharNum,
			unloaded ? "ok" : "save-or-unload-failed");
		return unloaded ? 0 : NET_ERROR;
	}
	if (nmg->nType == NET_MSG_GM_RANLIFE_A2F)
	{
		// Ran Life GM control is trusted only after Agent authenticated the GM.
		if (pMsg->bLocalOrigin || dwClient != m_dwAgentSlot ||
			!m_pClientManager->IsOnline(dwClient) ||
			(nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_A2F) &&
			 nmg->dwSize != sizeof(RanLifeGm::EventPlanRequest)))
			return NET_ERROR;

		GLMSG::SNET_GM_RANLIFE_A2F* request =
			(GLMSG::SNET_GM_RANLIFE_A2F*)nmg;
		const bool profiled=request->dwAction==RanLifeGm::ACTION_EVENT_PLAN;
		if (profiled != (nmg->dwSize==sizeof(RanLifeGm::EventPlanRequest))) return NET_ERROR;
		const DWORD* generations=profiled ? ((const RanLifeGm::EventPlanRequest*)nmg)->generations : NULL;
		GLGaeaServer& field = GLGaeaServer::GetInstance();
        if (request->dwAction==RanLifeGm::ACTION_HUNT_PREFLIGHT)
        {
            RanLifeHuntFieldProbe probe(field);
            const RanLifeHuntPreflight::Result checked=RanLifeHuntPreflight::Evaluate(
                probe,request->dwOperationID,request->dwAdminGaeaID!=GAEAID_NULL,
                request->dwTemplateCharID,request->dwCount,request->dwRadius,
                request->dwFirstIdentity);
            GLMSG::SNET_GM_RANLIFE_F2A feedback;
            feedback.dwAction=request->dwAction;
            feedback.dwOperationID=request->dwOperationID;
            feedback.dwAdminGaeaID=request->dwAdminGaeaID;
            feedback.dwFieldServerID=field.GetFieldSvrID();
            feedback.dwRequested=request->dwCount;
            feedback.bSuccess=(checked==RanLifeHuntPreflight::ALLOWED) ? TRUE : FALSE;
            // Default constructor zeros all scoped bits; a probe changes no AI.
            const int sent=SendAgent(m_dwAgentSlot,&feedback);
            CConsoleMessage::GetInstance()->Write(
                "RanLife hunt preflight: op=%u map=%u/%u count=%u radius=%u result=%u feedback=%s",
                request->dwOperationID,request->dwTemplateCharID & 65535U,
                request->dwTemplateCharID >> 16,request->dwCount,request->dwRadius,
                DWORD(checked),sent==NET_OK ? "sent" : "failed");
            return sent;
        }
        if (request->dwAction==RanLifeGm::ACTION_GUILD_CREATE)
        {
            RanLifeGMGuild::GuildValidated reply;
            const BOOL accepted=RanLifeGMGuild::FieldValidate(field,*request,reply);
            reply.base.dwAction=request->dwAction;
            reply.base.dwOperationID=request->dwOperationID;
            reply.base.dwAdminGaeaID=request->dwAdminGaeaID;
            reply.base.dwFieldServerID=field.GetFieldSvrID();
            reply.base.bSuccess=accepted;
            return SendAgent(m_dwAgentSlot,&reply);
        }
        if (RanLifeGm::IsEvent(request->dwAction))
        {
            if (!RanLifeGm::Valid(request->dwAction,request->dwTemplateCharID,request->dwCount,request->dwRadius)) return NET_ERROR;
            const bool start=request->dwAction==RanLifeGm::ACTION_EVENT_PVP || request->dwAction==RanLifeGm::ACTION_EVENT_OBJECTIVE;
            if ((start && (request->dwFirstIdentity<20050 || request->dwFirstIdentity>20499 ||
                request->dwCount>20500-request->dwFirstIdentity)) || (!start && request->dwFirstIdentity)) return NET_ERROR;
            RanLifeGm::Reply reply;
            reply.base.dwAction=request->dwAction; reply.base.dwOperationID=request->dwOperationID;
            reply.base.dwAdminGaeaID=request->dwAdminGaeaID; reply.base.dwFieldServerID=field.GetFieldSvrID();
            reply.base.dwRequested=request->dwCount;
            reply.base.bSuccess=RanLife::GMEventFieldCommand(field,request->dwAction,request->dwTemplateCharID,
                request->dwCount,request->dwRadius,reply.detail,sizeof(reply.detail),request->dwFirstIdentity,generations);
            field.QueryRanLifeIntegratedStatus(reply.base.dwRegistry,reply.base.dwLoaded,reply.base.dwRegistered,reply.base.dwRunning);
            return SendAgent(m_dwAgentSlot,&reply);
        }
		BOOL ok = FALSE;
		DWORD scopedMask[16]={0};
		const DWORD action=request->dwAction;
		const bool scopedStart=action>=GLMSG::RANLIFE_GM_HUNT_START && action<=GLMSG::RANLIFE_GM_AFK_START;
		const bool scopedStop=action>=GLMSG::RANLIFE_GM_HUNT_STOP && action<=GLMSG::RANLIFE_GM_AFK_STOP;
		if (!scopedStart && !scopedStop && request->dwFirstIdentity) return NET_ERROR;
		switch (request->dwAction)
		{
		case GLMSG::RANLIFE_GM_CREATE:
			if (!request->dwTemplateCharID || request->dwTemplateCharID > 0x7fffffff ||
				!request->dwCount ||
				request->dwCount > SERVER_AI_MAX_COUNT || request->dwRadius)
				return NET_ERROR;
			ok = field.ProvisionRanLifePopulation(request->dwTemplateCharID,
				request->dwCount);
			break;
		case GLMSG::RANLIFE_GM_CREATE_AUTO:
			if (request->dwTemplateCharID || !request->dwCount ||
				request->dwCount > SERVER_AI_MAX_COUNT || request->dwRadius)
				return NET_ERROR;
			ok = field.ProvisionRanLifePopulationAuto(request->dwCount);
			break;
		case GLMSG::RANLIFE_GM_START:
			if (request->dwTemplateCharID || !request->dwCount ||
				request->dwCount > SERVER_AI_MAX_COUNT ||
				request->dwRadius < 50 || request->dwRadius > 300)
				return NET_ERROR;
			// Legacy unscoped start has no durable map/role assignment.
			ok = FALSE;
			break;
		case GLMSG::RANLIFE_GM_STOP:
			if (request->dwTemplateCharID || request->dwCount || request->dwRadius)
				return NET_ERROR;
			ok = field.StopRanLifeIntegratedPopulation();
			break;
		case GLMSG::RANLIFE_GM_STATUS:
			if (request->dwTemplateCharID || request->dwCount || request->dwRadius)
				return NET_ERROR;
			field.StatusRanLifeIntegratedPopulation();
			ok = TRUE;
			break;
		case GLMSG::RANLIFE_GM_HUNT_START:
		case GLMSG::RANLIFE_GM_SHOP_START:
		case GLMSG::RANLIFE_GM_AFK_START:
		{
			const DWORD mode=action-GLMSG::RANLIFE_GM_HUNT_START+1;
			const SNATIVEID map(request->dwTemplateCharID);
			const DWORD first=mode==1 ? 20050 : (mode==2 ? 20000 : 20025);
			const DWORD last=mode==1 ? 20499 : first+24;
			if (map.wMainID>=65535 || map.wSubID>=65535 ||
				(mode!=1 && map!=SNATIVEID(22,0)) || !request->dwCount ||
				request->dwFirstIdentity<first || request->dwFirstIdentity>last ||
				(mode!=1 && request->dwFirstIdentity!=first) ||
				request->dwCount>last+1-request->dwFirstIdentity ||
				(mode==1 ? request->dwRadius<50 || request->dwRadius>300 : request->dwRadius!=0)) return NET_ERROR;
			ok=field.StartRanLifeMode(mode,request->dwFirstIdentity,request->dwCount,
				request->dwTemplateCharID,request->dwRadius,scopedMask);
			break;
		}
		case GLMSG::RANLIFE_GM_HUNT_STOP:
		case GLMSG::RANLIFE_GM_SHOP_STOP:
		case GLMSG::RANLIFE_GM_AFK_STOP:
		{
			const DWORD mode=action-GLMSG::RANLIFE_GM_HUNT_STOP+1;
			const SNATIVEID map(request->dwTemplateCharID);
			if (map.wMainID>=65535 || map.wSubID>=65535 ||
				(mode!=1 && map!=SNATIVEID(22,0)) || request->dwCount ||
				request->dwRadius || request->dwFirstIdentity) return NET_ERROR;
			ok=field.StopRanLifeMode(mode,request->dwTemplateCharID,scopedMask);
			break;
		}
		default:
			return NET_ERROR;
		}

		GLMSG::SNET_GM_RANLIFE_F2A feedback;
		feedback.dwAction = request->dwAction;
		feedback.dwOperationID = request->dwOperationID;
		feedback.dwAdminGaeaID = request->dwAdminGaeaID;
		feedback.dwFieldServerID = field.GetFieldSvrID();
		feedback.bSuccess = ok;
		feedback.dwRequested = request->dwCount;
		for (int maskWord=0; maskWord<16; ++maskWord) feedback.dwScopedMask[maskWord]=scopedMask[maskWord];
		field.QueryRanLifeIntegratedStatus(feedback.dwRegistry,
			feedback.dwLoaded, feedback.dwRegistered, feedback.dwRunning);
		const int feedbackSend = SendAgent(m_dwAgentSlot, &feedback);
		CConsoleMessage::GetInstance()->Write(
			"RanLife GM field: op=%u action=%u result=%s registry=%u loaded=%u running=%u feedback=%s",
			request->dwOperationID, request->dwAction, ok ? "ok" : "incomplete",
			feedback.dwRegistry, feedback.dwLoaded, feedback.dwRunning,
			feedbackSend == NET_OK ? "sent" : "failed");
		return feedbackSend;
	}
    // DB claim completions are not accepted from sockets, even with valid item IDs.
    // Dispatch locally before anti-spam/session routing so disconnects still restore purchases.
    if (nmg->nType == NET_MSG_GCTRL_CHARGED_ITEM2_INVEN)
    {
        if (!pMsg->bLocalOrigin || nmg->dwSize != sizeof(GLMSG::SNET_CHARGED_ITEM2_INVEN)) return NET_ERROR;
        GLMSG::SNET_CHARGED_ITEM2_INVEN* done = (GLMSG::SNET_CHARGED_ITEM2_INVEN*)nmg;
        if (!memchr(done->szPurKey, 0, sizeof(done->szPurKey))) return NET_ERROR;
        PGLCHAR ch = GLGaeaServer::GetInstance().GetCharID(done->dwCharID);
        GLGaeaServer::GetInstance().RequestChargedItem2Inven(dwClient,
            ch ? ch->m_dwGaeaID : GAEAID_NULL, done);
        return 0;
    }

	// ������ ��� ������
	if ((dwClient < NET_RESERVED_SLOT) && (dwClient >= 0))
	{
		ServerMsgProcess( pMsg );
		return 0;
	}

	switch (nmg->nType)
	{
	case NET_MSG_HEARTBEAT_SERVER_REQ:
		MsgHeartbeatServerAnswer( pMsg );
		break;
	case NET_MSG_HEARTBEAT_CLIENT_ANS: // Client->Server:Heartbeat
		m_pClientManager->SetHeartBeat( dwClient );
		break;
	case NET_MSG_I_AM_AGENT : // ������ ��Ž����̴�.
		m_dwAgentSlot = dwClient;
		// Do not depend on source-IP classification for the server-to-server
		// reply route.  The Agent handshake authoritatively binds this socket.
		m_pClientManager->SetSlotType(dwClient, NET_SLOT_AGENT);
		m_pClientManager->SetSlotFieldAgent(dwClient, dwClient);
		m_pClientManager->SetSlotFieldClient(dwClient, dwClient);
		GLGaeaServer::GetInstance().SetAgentSlot(dwClient);
		break;
	case NET_MSG_LOGIN_FB_SUB_OK_FIELD : // Agent->Field : �α��� ��������
		MsgLoginInfoAgent(pMsg);
		break;
	case NET_MSG_VERSION_INFO : // Ŭ���̾�Ʈ ��������
		MsgVersion(pMsg);
		break;	
	case MET_MSG_GAME_JOIN_FIELDSVR: // Agent->Field : �ɸ����� �ʵ� ������ ��û.
		MsgGameJoinChar(pMsg);
		break;
	case NET_MSG_FIELD_REQ_JOIN:
		MsgFieldReqJoin(pMsg);
		break;
	case NET_MSG_JOIN_FIELD_IDENTITY: // Client->Field : Ŭ���̾�Ʈ�� �ʵ弭���� ������ �ν��ڷ� Ȯ�� ��û.
		MsgJoinInfoFromClient(pMsg);
		break;
	default:
		// Insert to message queue
		if ( nmg->nType > NET_MSG_GCTRL )
		{
			DWORD dwClient = pMsg->dwClient;
			if ( !m_pClientManager->IsAgentSlot(dwClient) )
				dwClient = m_pClientManager->GetSlotFieldAgent(dwClient);

			PROFILE_BEGIN("GLGaeaServer::MsgProcess");
			DWORD dwGaeaID = m_pClientManager->GetGaeaID(dwClient);
			GLGaeaServer::GetInstance().MsgProcess ( (NET_MSG_GENERIC*)pMsg->Buffer, dwClient, dwGaeaID );
			PROFILE_END("GLGaeaServer::MsgProcess");
		}
		break;
	}
	return 0;
}

void CFieldServer::ServerMsgProcess(MSG_LIST* pMsg)
{
    if (pMsg == NULL) return;

	DWORD dwClient = pMsg->dwClient;

	//if (dwClient == m_dwSession)
	//{
	//	SessionMsgProcess( pMsg );
	//}
	//else if (0 == dwClient)
	//{
 //       GLGaeaServer::GetInstance().MsgProcess ( (NET_MSG_GENERIC*)pMsg->Buffer, 0, 0 );
	//}
	//else
	//{
	//}

	switch ( dwClient )

	{
	case NET_RESERVED_SESSION :
		SessionMsgProcess( pMsg );
		break;
	case 0:
		GLGaeaServer::GetInstance().MsgProcess ( (NET_MSG_GENERIC*)pMsg->Buffer, 0, 0 );
	default:
		break;
	}
}

void CFieldServer::MsgHeartbeatServerAnswer( MSG_LIST* pMsg )
{	
	NET_HEARTBEAT_SERVER_ANS msg;
	SendAgent( pMsg->dwClient, &msg );
}

// Client->Field : Join Msg
void CFieldServer::MsgJoinInfoFromClient(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

    DWORD dwClient = pMsg->dwClient;
	
	NET_GAME_JOIN_FIELD_IDENTITY* pMsgIdent = (NET_GAME_JOIN_FIELD_IDENTITY*) pMsg->Buffer;

	if ( !(pMsgIdent->emType==EMJOINTYPE_FIRST||
		pMsgIdent->emType==EMJOINTYPE_MOVEMAP||
		pMsgIdent->emType==EMJOINTYPE_REBIRTH) )											return;

	if ( pMsgIdent->dwSlotFieldAgent >= (DWORD) m_pClientManager->GetMaxClient() )					return;
	if ( m_pClientManager->GetGaeaID(pMsgIdent->dwSlotFieldAgent) != pMsgIdent->dwGaeaID )	return;

	m_pClientManager->SetSlotFieldClient ( pMsgIdent->dwSlotFieldAgent, dwClient );
	m_pClientManager->SetSlotFieldAgent  ( dwClient, pMsgIdent->dwSlotFieldAgent );
	m_pClientManager->SetCryptKey		 ( dwClient, pMsgIdent->ck );
	m_pClientManager->SetGaeaID          ( dwClient, pMsgIdent->dwGaeaID );

	PGLCHAR pGLChar = GLGaeaServer::GetInstance().GetChar(pMsgIdent->dwGaeaID);
	if ( !pGLChar )
	{
		GLMSG::SNET_DROP_OUT_FORCED NetMsg_OUT;
		SendAgent ( dwClient, (LPVOID) &NetMsg_OUT );
		return;
	}

	//	Note : Ŭ���̾�Ʈ�� Field �������� ���� �ν��� ���� ������ ���� ����.
	//
	switch ( pMsgIdent->emType )
	{
	case EMJOINTYPE_FIRST:
		{
			//	ĳ���� ���� ���� ���� ����.
			pGLChar->MsgGameJoin();
		}
		break;

	case EMJOINTYPE_MOVEMAP:
		{
			// Dynamic maps do not exist in the client's static MapList.  A normal
			// gate-out reply leaves the client on the old Field while the server has
			// already attached the character to (MID, instance SID).  Recreate the
			// instance on the client after it has connected to this target Field.
			if ( pGLChar->m_pLandMan && pGLChar->m_pLandMan->IsInstantMap() )
			{
				GLMSG::SNETREQ_CREATE_INSTANT_MAP_FB NetMsgInstantFB;
				NetMsgInstantFB.emFB = EMCHAR_CREATE_INSTANT_MAP_OK;
				NetMsgInstantFB.sBaseMapID = SNATIVEID ( pGLChar->m_sMapID.wMainID, 0 );
				NetMsgInstantFB.sInstantMapID = pGLChar->m_sMapID;
				NetMsgInstantFB.vPos = pGLChar->GetPosition();
				int nSendResult = SendAgent ( dwClient, (LPVOID) &NetMsgInstantFB );

				CConsoleMessage::GetInstance()->Write(
					_T("TRANSFER-TARGET: client-instance-create char:%u base:%u,0 map:%u,%u result:%d"),
					pGLChar->m_dwCharID, pGLChar->m_sMapID.wMainID,
					pGLChar->m_sMapID.wMainID, pGLChar->m_sMapID.wSubID, nSendResult );
				CDebugSet::ToFileWithTime("_transfer.txt",
					"TARGET client-instance-create char:%u base:%u,0 map:%u,%u result:%d",
					pGLChar->m_dwCharID, pGLChar->m_sMapID.wMainID,
					pGLChar->m_sMapID.wMainID, pGLChar->m_sMapID.wSubID, nSendResult );

				// For a cross-Field move the original direct-room handler runs on the
				// source Field, so its ACK cannot confirm the target connection.  ACK
				// only here, after the client has authenticated to the target Field and
				// the instance-create packet has been accepted for delivery.
				GLLandMan* pEventLand = GLGaeaServer::GetInstance().GetByMapID( pGLChar->m_sMapID );
				if ( nSendResult && pEventLand && pEventLand->m_bMonsterHuntMap )
				{
					GLMSG::SNETPC_MONSTER_HUNT_ROOM_ACK ack;
					ack.dwCharID = pGLChar->m_dwCharID;
					ack.sRoomMap = pGLChar->m_sMapID;
					ack.bSuccess = TRUE;
					SendAgent ( (LPVOID) &ack );
					CDebugSet::ToFileWithTime("_monsterhunt.txt",
						"Target identity ACK char:%u room:%u,%u field:%u",
						pGLChar->m_dwCharID, pGLChar->m_sMapID.wMainID,
						pGLChar->m_sMapID.wSubID, m_dwFieldServerID );
				}
				else if ( nSendResult && pEventLand && pEventLand->m_bAbyssInvasionMap )
				{
					GLMSG::SNETPC_ABYSS_ROOM_ACK ack;
					ack.dwCharID = pGLChar->m_dwCharID;
					ack.sRoomMap = pGLChar->m_sMapID;
					ack.bSuccess = TRUE;
					SendAgent ( (LPVOID) &ack );
					CDebugSet::ToFileWithTime("_abyssinvasion.txt",
						"Target identity ACK char:%u room:%u,%u field:%u",
						pGLChar->m_dwCharID, pGLChar->m_sMapID.wMainID,
						pGLChar->m_sMapID.wSubID, m_dwFieldServerID );
				}
			}
			else
			{
				// Normal map transfer confirmation.
				GLMSG::SNETREQ_GATEOUT_FB NetMsgGateOutFB;
				NetMsgGateOutFB.emFB = EMCHAR_GATEOUT_OK;
				NetMsgGateOutFB.sMapID = pGLChar->m_sMapID;
				NetMsgGateOutFB.vPos = pGLChar->GetPosition();
				SendAgent ( dwClient, (LPVOID) &NetMsgGateOutFB );
			}

			pGLChar->MsgFieldMoveReset ();
		}
		break;

	case EMJOINTYPE_REBIRTH:
		{
			//	��Ȱ Ȯ�� ������.
			GLMSG::SNETPC_REQ_REBIRTH_FB NetMsg;
			NetMsg.sMapID = pGLChar->m_sMapID;
			NetMsg.vPos = pGLChar->GetPosition();
			NetMsg.wNowHP = (WORD) pGLChar->GETHP();
			NetMsg.wNowMP = pGLChar->GETMP();
			NetMsg.wNowSP = pGLChar->GETSP();

			SendAgent ( dwClient, (LPVOID) &NetMsg );

			pGLChar->MsgFieldMoveReset ();
		}
		break;
	};
}

void CFieldServer::MsgSndCryptKey(DWORD dwClient)
{
	CRYPT_KEY ck = m_pClientManager->GetNewCryptKey(); // Get crypt key
			
	NET_CRYPT_KEY nck;	
	nck.nmg.nType   = NET_MSG_SND_CRYT_KEY;
	nck.ck			= ck;
	SendClient(dwClient, &nck);
	m_pClientManager->SetCryptKey(dwClient, ck); // Set crypt key
}

// Filed->Client
// �Ϲ��� ä�� ������ ����
void CFieldServer::MsgSndChatNormal(DWORD dwClient, const char* szName, const char* szMsg)
{
    if (szMsg == NULL) return;

    NET_CHAT nc;
	nc.nmg.nType = NET_MSG_CHAT;
	nc.emType    = CHAT_TYPE_NORMAL;
	::StringCchCopy(nc.szName, CHR_ID_LENGTH+1, szName);
	::StringCchCopyN(nc.szChatMsg, CHAT_MSG_SIZE+1, szMsg, CHAT_MSG_SIZE);
	SendClient(dwClient, (NET_MSG_GENERIC*) &nc);
}

// Agent->Field ���� ���� �α��� ��������
void CFieldServer::MsgLoginInfoAgent(MSG_LIST* pMsg)
{
    if (pMsg == NULL) return;

	DWORD dwClient = pMsg->dwClient;
	NET_LOGIN_FEEDBACK_DATA3* nlfd3 = reinterpret_cast<NET_LOGIN_FEEDBACK_DATA3*> (pMsg->Buffer);
	
	m_pClientManager->SetUserNum  (dwClient, nlfd3->nUserNum);
	m_pClientManager->SetUserID   (dwClient, nlfd3->szUserid);
	m_pClientManager->SetLoginTime(dwClient);
}

// Agent->Field : ĳ���� ����.
void CFieldServer::MsgGameJoinChar ( MSG_LIST* pMsg )
{
	if (pMsg == NULL)
	{
		CDebugSet::ToFileWithTime("_cfieldservermsg.txt", "MsgGameJoinChar: pMsg is NULL");
		return;
	}

	int nRetCode	= 0;
	DWORD dwItemNum = 0;

	NET_GAME_JOIN_FIELDSVR* pNgj = reinterpret_cast<NET_GAME_JOIN_FIELDSVR*> (pMsg->Buffer);
	
	DWORD dwClient = pMsg->dwClient; // Field's agent slot number	
	DWORD dwGaeaID = pNgj->dwGaeaID; // Agent's GaeaID
	DWORD dwChaNum = pNgj->nChaNum;  // Agent's Character Number
    __time64_t tPREMIUM = pNgj->tPREMIUM;
	__time64_t tCHATBLOCK = pNgj->tCHATBLOCK;
	
	//	������ ���� ����.
	m_pClientManager->SetGaeaID  ( dwClient, dwGaeaID );
	m_pClientManager->SetUserNum ( dwClient, pNgj->nUserNum );

	m_pClientManager->SetUserID ( dwClient, pNgj->szUID );
	const char* szUID = m_pClientManager->GetUserID(dwClient);

	m_pClientManager->SetSlotFieldAgent ( dwClient, dwClient );
	m_pClientManager->SetSlotAgentClient( dwClient, pNgj->dwSlotAgentClient);
    m_pClientManager->SetPremiumDate    ( dwClient, tPREMIUM );
	m_pClientManager->SetChatBlockDate  ( dwClient, tCHATBLOCK );


	// �±� ���̹� ī��( TH_PARAM�� define�Ǿ� ���� ������ 0�� �Ѿ�´�. )
	INT dwThaiCCafeClass = pNgj->dwThaiCCafeClass;

	// �߱� Game Time �� ����( CH_PARAME�� define�Ǿ� ���� ������ 0�� �Ѿ�´�. )
	SChinaTime sChinaTime = pNgj->sChinaTime;

	// �̺�Ʈ �ð� ( ó�� ������ Char�� �α����� �ð�, �����ߴ� Char�� �̺�Ʈ �����ð��� �Ѿ�´�. )
	SEventTime sEventTime = pNgj->sEventTime;
	//** Add EventTime

	// ��Ʈ�� Ž�� ���� �ý���
	SVietnamGainSystem sVietnamGainSystem = pNgj->sVietnamGainSystem;
	

	GLMSG::SNETJOIN2FIELDSERVER::SINFO sINFO;
	sINFO.m_emType			 = pNgj->emType;
	sINFO.m_sStartMap		 = pNgj->sStartMap;
	sINFO.m_dwStartGate		 = pNgj->dwStartGate;
	sINFO.m_vStartPos		 = pNgj->vStartPos;
	sINFO.m_dwActState		 = pNgj->dwActState;
	sINFO.m_bUseArmSub		 = pNgj->bUseArmSub;
	sINFO.m_dwThaiCCafeClass = pNgj->dwThaiCCafeClass;
	sINFO.m_nMyCCafeClass	 = pNgj->nMyCCafeClass;						// �����̽þ� PC�� �̺�Ʈ
	sINFO.m_sChinaTime		 = pNgj->sChinaTime;
	sINFO.m_sVietnamSystem	 = pNgj->sVietnamGainSystem;
	sINFO.m_sEventTime		 = pNgj->sEventTime;



	CGetChaInfoAndJoinField *pDBAction = new CGetChaInfoAndJoinField;
	pDBAction->Init( dwClient, pNgj->nUserNum, szUID, pNgj->dwUserLvl, tPREMIUM, tCHATBLOCK, m_nServerGroup, dwChaNum, sINFO );
	/*pDBAction->Init(dwClient, 
					pNgj->nUserNum, 
					szUID, 
					pNgj->dwUserLvl, 
					tPREMIUM, 
					tCHATBLOCK,
					pNgj->bUseArmSub,
					m_nServerGroup, 
					dwChaNum,
					dwThaiCCafeClass,
					sChinaTime,
					sEventTime, 
					sVietnamGainSystem );
	pDBAction->InitEx ( pNgj->sStartMap, pNgj->dwStartGate, pNgj->vStartPos, pNgj->emType, pNgj->dwActState );*/
	COdbcManager::GetInstance()->AddJob( pDBAction );
}

void CFieldServer::MsgFieldReqJoin ( MSG_LIST* pMsg )
{
	//*/*/*/*/*/*/*/*/
	if (pMsg == NULL) return;

	GLMSG::SNETJOIN2FIELDSERVER* pNgj = reinterpret_cast<GLMSG::SNETJOIN2FIELDSERVER*> (pMsg->Buffer);
	if (pNgj == NULL) return;

	//	[����] �� ȣ�� auto_ptr ������ ���� ���� ȣ��Ǿ�� �Ѵ�.
	//	�� �Լ����� Ż��ÿ� �ڵ����� ���ŵǰ� �Ѵ�. ( ������ ó���� ��ȿȭ. )
	//
	std::auto_ptr<SCHARDATA2> pCHAR_DATA ( pNgj->m_pCharData );
	if( !pCHAR_DATA.get() ) return;

	//	�������� ������ clientid.
	DWORD dwClientID = pNgj->m_dwClientID;

	//	Note : Ŭ���̾�Ʈ �������� ������ �Ͱ� Ʋ�� ��� ��ҵ�.
	DWORD dwUserID = (DWORD) m_pClientManager->GetUserNum(dwClientID);

	//	�ɸ����� ����� ID ��ȿ�� �˻�.
	//
	if ( dwUserID != (DWORD) pCHAR_DATA->GetUserID() )
	{
		// ĳ���� DB���� �о�� UserID�� �������� UserID�� ��ġ ���� ����
//		CConsoleMessage::GetInstance()->Write(_T("ERROR:Character UserID and Message UserID are unmatched %d : %d"), dwUserID, pCHAR_DATA->GetUserID() ); // TEST LANG ROEL
		return;
	}

	DWORD dwGaeaID = m_pClientManager->GetGaeaID(dwClientID);
	
	GLMSG::SNETJOIN2FIELDSERVER::SINFO &sINFO = pNgj->m_sINFO;

	INT dwThaiCCafeClass	= sINFO.m_dwThaiCCafeClass;
	// �����̽þ� PC�� �̺�Ʈ
	INT nMyCCafeClass		= sINFO.m_nMyCCafeClass;

#if defined(VN_PARAM) //vietnamtest%%%

	if( sINFO.m_sVietnamSystem.lastOffLineTime != 0 )
	{
		CTime crtTime	   = CTime::GetCurrentTime();
		CTime lastOffTime  = sINFO.m_sVietnamSystem.lastOffLineTime;
		// ���������� ��¥�� �ٸ��� �ʱ�ȭ �Ѵ�.
		bool bInitialize = FALSE; // �׽�Ʈ�� ������ �ʱ�ȭ �Ѵ�.

		// �⵵, ��, ��¥�� �ٸ��� �ʱ�ȭ �Ѵ�.
		if( lastOffTime.GetYear() != crtTime.GetYear() ||
			lastOffTime.GetMonth() != crtTime.GetMonth() ||
			lastOffTime.GetDay() != crtTime.GetDay() )
		{
			CConsoleMessage::GetInstance()->Write(_T("=-=-=-=-=- INFO:Vietnam Init =-=-=-=-=- gameTime %d"), sINFO.m_sVietnamSystem.gameTime );
			sINFO.m_sVietnamSystem.gameTime   = 0;
			sINFO.m_sVietnamSystem.loginTime  = crtTime.GetTime();
		}
	}

	pCHAR_DATA->m_sVietnamSystem = sINFO.m_sVietnamSystem;
#endif
#ifdef CH_PARAM_USEGAIN
	pCHAR_DATA->m_sChinaTime	 = sINFO.m_sChinaTime;
#endif

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
	if( CheckTracingUser( pCHAR_DATA->m_szUID, pCHAR_DATA->GetUserID() ) != -1 )
	{
		pCHAR_DATA->m_bTracingUser   = TRUE;
	}
#else
	pCHAR_DATA->m_bTracingUser   = FALSE;
#endif

	
	//	ĳ���� ����
	//

	//** Add EventTime
	PGLCHAR pGLChar;

	pGLChar = GLGaeaServer::GetInstance().CreatePC ( pCHAR_DATA.get(), dwClientID, dwGaeaID, FALSE,
							&sINFO.m_sStartMap, sINFO.m_dwStartGate, sINFO.m_vStartPos, sINFO.m_emType, dwThaiCCafeClass, 
							sINFO.m_sEventTime.loginTime, nMyCCafeClass );

	
	if ( !pGLChar )
	{
	//	CConsoleMessage::GetInstance()->Write(_T("ERROR:Initialized character instance failed")); //DISABLE TO LESS FLOOD ON SERVER
		return;
	}

	if( pGLChar->m_wLevel == 1 && pGLChar->m_vSavePos.x == 0.0f && pGLChar->m_vSavePos.z == 0.0f  )
	{
		CString strMessage;
		GLMSG::SNET_SERVER_GENERALCHAT netmsgchat;
		strMessage.Format( "#INTEXT:NEW_CHAR_WELCOME#%s\t%s\t%s", pGLChar->m_szName, COMMENT::CHARCLASS[CharClassToIndex(pGLChar->m_emClass)].c_str(), GLCONST_CHAR::strSCHOOLNAME[pGLChar->m_wSchool].c_str() );
		netmsgchat.SETTEXT(strMessage.GetString());
		netmsgchat.bNotify = true;
		netmsgchat.iColor = 9;
		SendAllClient(&netmsgchat);

		if( pGLChar->m_lnMoney != 0 )
		{
			CConsoleMessage::GetInstance()->Write(_T("#### ERROR:Money is not correct. Name %s Money %I64d ####"), pGLChar->m_szName, pGLChar->m_lnMoney);
			pGLChar->m_lnMoney = 0;
		}
	}



	//	Note : action state �Ӽ� ����.
	//
	GLMSG::SNETPC_ACTSTATE NetMsgInner;
	NetMsgInner.dwActState = sINFO.m_dwActState;
	pGLChar->MsgProcess ( (NET_MSG_GENERIC*) &NetMsgInner );

	//	Memo :	��/���� ���� ����
	pGLChar->m_bUseArmSub = sINFO.m_bUseArmSub;
	/*dmk14 daily quest*/
	pGLChar->QuestStartFromCharJOIN( EMQJ_JOIN );

	//	Agent �� �ɸ����� ���� ������ �˸�. ( Agent �� Client ���� ���ο� Field ������ �����ϰ� ��û. )
	//
	NET_GAME_JOIN_FIELDSVR_FB MsgJoinFB;
	MsgJoinFB.dwSlotFieldAgent = dwClientID;
	MsgJoinFB.emType = sINFO.m_emType;

	MsgJoinFB.dwFieldSVR = m_dwFieldServerID;
	MsgJoinFB.dwGaeaID = dwGaeaID;
	MsgJoinFB.nChaNum = (int) pCHAR_DATA->m_dwCharID;
	
	SendAgent ( dwClientID, &MsgJoinFB );

	/*
	//	���Ǽ����� ĳ�������� ����
	char* szUserID = m_pClientManager->GetUserID(dwClientID);

	NET_GAME_JOIN_OK ngjo;
	ngjo.nmg.dwSize	= sizeof(NET_GAME_JOIN_OK);
	ngjo.nmg.nType	= NET_MSG_GAME_JOIN_OK;
	ngjo.nUsrNum	= m_pClientManager->GetUserNum(dwClientID);								// ����� ������ȣ(DB)
	ngjo.nChaNum	= (int) pCHAR_DATA->m_dwCharID;											// ĳ���͹�ȣ(DB)
	ngjo.dwGaeaID	= pGLChar->m_dwGaeaID;													// ���̾� ID
	::StringCchCopyN(ngjo.szUserID,	 USR_ID_LENGTH+1, szUserID, USR_ID_LENGTH);				// ����� ID	
	::StringCchCopyN(ngjo.szChaName, CHR_ID_LENGTH+1, pCHAR_DATA->m_szName, CHR_ID_LENGTH);// ĳ���͸�
	
	SendSession((LPVOID) &ngjo);
	*/
}

void CFieldServer::MsgFieldReqJoin( DWORD dwClientID, SCHARDATA2 * pCHAR_DATA, GLMSG::SNETJOIN2FIELDSERVER::SINFO & sINFO )
{
	if( !pCHAR_DATA ) return;

	//	Note : Ŭ���̾�Ʈ �������� ������ �Ͱ� Ʋ�� ��� ��ҵ�.
	DWORD dwUserID = (DWORD) m_pClientManager->GetUserNum(dwClientID);

	//	�ɸ����� ����� ID ��ȿ�� �˻�.
	//
	if ( dwUserID != (DWORD) pCHAR_DATA->GetUserID() )
	{
		// ĳ���� DB���� �о�� UserID�� �������� UserID�� ��ġ ���� ����
//		CConsoleMessage::GetInstance()->Write(_T("ERROR:Character UserID and Message UserID are unmatched")); // TEST LANG ROEL
		return;
	}

	DWORD dwGaeaID = m_pClientManager->GetGaeaID(dwClientID);

	//	ĳ���� ����
	//
	PGLCHAR pGLChar = GLGaeaServer::GetInstance().CreatePC ( pCHAR_DATA, dwClientID, dwGaeaID, FALSE,
		&sINFO.m_sStartMap, sINFO.m_dwStartGate, sINFO.m_vStartPos, sINFO.m_emType );
	if ( !pGLChar )
	{
	//	CConsoleMessage::GetInstance()->Write(_T("ERROR:Initialized character instance failed")); // DISABLE TO LESS FLOOD ON SERVER
		return;
	}

	//	Note : action state �Ӽ� ����.
	//
	GLMSG::SNETPC_ACTSTATE NetMsgInner;
	NetMsgInner.dwActState = sINFO.m_dwActState;
	pGLChar->MsgProcess ( (NET_MSG_GENERIC*) &NetMsgInner );

	//	Memo :	��/���� ���� ����
	pGLChar->m_bUseArmSub = sINFO.m_bUseArmSub;
	/*dmk14 daily quest*/
	pGLChar->QuestStartFromCharJOIN( EMQJ_JOIN );

	//	Agent �� �ɸ����� ���� ������ �˸�. ( Agent �� Client ���� ���ο� Field ������ �����ϰ� ��û. )
	//
	NET_GAME_JOIN_FIELDSVR_FB MsgJoinFB;
	MsgJoinFB.dwSlotFieldAgent = dwClientID;
	MsgJoinFB.emType = sINFO.m_emType;

	MsgJoinFB.dwFieldSVR = m_dwFieldServerID;
	MsgJoinFB.dwGaeaID = dwGaeaID;
	MsgJoinFB.nChaNum = (int) pCHAR_DATA->m_dwCharID;

	SendAgent ( dwClientID, &MsgJoinFB );
}

void CFieldServer::MsgSndChatGlobal(char* szChatMsg)
{
    if (szChatMsg == NULL) return;

	DWORD dwSndBytes = 0;
	CConsoleMessage::GetInstance()->Write(szChatMsg);
	NET_CHAT_FB ncf;
	ncf.emType = CHAT_TYPE_GLOBAL;
	StringCchCopyN(ncf.szChatMsg, CHAT_MSG_SIZE+1, szChatMsg, CHAT_MSG_SIZE);
	SendAllClient(&ncf);
}

/*
void CFieldServer::MsgLogIn(MSG_LIST* pMsg)
{	
	if (pMsg == NULL) return;

	NET_LOGIN_DATA* nml;
	DWORD dwFlags = 0;
	DWORD dwSndBytes = 0;
	DWORD dwClient;
	
	nml = (NET_LOGIN_DATA *) pMsg->Buffer;	
	dwClient = pMsg->dwClient;
	
	// ����� id ����
	m_pClientManager->SetUserID(dwClient, nml->szUserid);
	
	// ���Ӽ��� -> ���Ǽ����� id / pwd ����
	SessionSndLoginInfo(nml->szUserid, nml->szPassword, dwClient);	
}
*/

void CFieldServer::MsgVersion(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

	DWORD					dwSndBytes = 0;
	NET_CLIENT_VERSION		ncv;

	DWORD dwClient			= pMsg->dwClient;

	ncv.nmg.dwSize			= sizeof(NET_CLIENT_VERSION);
	ncv.nmg.nType			= NET_MSG_VERSION_INFO;
	ncv.nGameProgramVer		= m_nVersion;
	ncv.nPatchProgramVer	= m_nPatchVersion;
	
	SendClient(dwClient, &ncv);
}

int CFieldServer::ExecuteCommand(char* strCmd)
{
    if (strCmd == NULL) return NET_ERROR;

	// ��ū���� �и��� �и���.
	// space
	char seps[]   = " ";
	char *token;
//	char strTemp[100];

	// Establish string and get the first token
	token = strtok(strCmd, seps);
	if (token && strcmp(token, "life") == 0)
	{
		char* action = strtok(NULL, seps);
		if (action && strcmp(action, "export-fresh-sql") == 0)
		{
			if (strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(AI_ADMIN_EXPORT_FRESH_PROFILES_SQL, 0);
			return InsertMsg(0, &request);
		}
		if (!action || strcmp(action, "help") == 0)
		{
			CConsoleMessage::GetInstance()->Write("RanLife: life population-create <template CharID> <count 1-500> | integrated-start <count 1-500> [radius 50-300] | integrated-stop/integrated-status | persist-create <template CharID> <name> | persist-load/persist-save/persist-unload <UserNum> | persist-status | summon/start <AI CharID> <marker CharID> | loadout <AI CharID> <template CharID> | hunt <AI CharID> [radius 50-300] | stop | status");
			return 0;
		}
		if (strcmp(action, "population-create") == 0)
		{
			char* templateText = strtok(NULL, seps);
			char* countText = strtok(NULL, seps);
			RanLife::UInt32 templateID = 0, count = 0;
			if (!RanLife::ParseAdminID(templateText, templateID) ||
				!RanLife::ParseAdminID(countText, count) || count == 0 ||
				count > SERVER_AI_MAX_COUNT || strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(AI_ADMIN_POPULATION_CREATE, templateID, NULL, count);
			return InsertMsg(0, &request);
		}
		if (strcmp(action, "integrated-start") == 0)
		{
			char* countText = strtok(NULL, seps);
			char* radiusText = strtok(NULL, seps);
			RanLife::UInt32 count = 0, radius = 150;
			if (!RanLife::ParseAdminID(countText, count) || count == 0 ||
				count > SERVER_AI_MAX_COUNT ||
				(radiusText && !RanLife::ParseAdminID(radiusText, radius)) ||
				radius < 50 || radius > 300 || strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(AI_ADMIN_INTEGRATED_START, 0, NULL, count);
			request.dwMarkerCharID = radius;
			return InsertMsg(0, &request);
		}
		if (strcmp(action, "integrated-stop") == 0 ||
			strcmp(action, "integrated-status") == 0)
		{
			if (strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(strcmp(action, "integrated-stop") == 0 ?
				AI_ADMIN_INTEGRATED_STOP : AI_ADMIN_INTEGRATED_STATUS, 0);
			return InsertMsg(0, &request);
		}
		if (strcmp(action, "persist-status") == 0)
		{
			if (strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(AI_ADMIN_PERSIST_STATUS, 0);
			return InsertMsg(0, &request);
		}
		if (strcmp(action, "persist-create") == 0)
		{
			char* templateText = strtok(NULL, seps);
			char* aiName = strtok(NULL, seps);
			RanLife::UInt32 templateID = 0;
			if (!RanLife::ParseAdminID(templateText, templateID) || !aiName || !aiName[0] ||
				strlen(aiName) >= CHAR_SZNAME || strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(AI_ADMIN_PERSIST_CREATE, templateID, aiName);
			return InsertMsg(0, &request);
		}
		if (strcmp(action, "persist-load") == 0 || strcmp(action, "persist-save") == 0 ||
			strcmp(action, "persist-unload") == 0)
		{
			char* userText = strtok(NULL, seps);
			RanLife::UInt32 userNum = 0;
			if (!RanLife::ParseAdminID(userText, userNum) || strtok(NULL, seps)) return NET_ERROR;
			DWORD persistAction = strcmp(action, "persist-load") == 0 ? AI_ADMIN_PERSIST_LOAD :
				(strcmp(action, "persist-save") == 0 ? AI_ADMIN_PERSIST_SAVE : AI_ADMIN_PERSIST_UNLOAD);
			SAI_ADMIN_LOCAL request(persistAction, userNum);
			return InsertMsg(0, &request);
		}
		if (strcmp(action, "stop") == 0 || strcmp(action, "status") == 0)
		{
			if (strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(strcmp(action, "stop") == 0 ? AI_ADMIN_LIFE_STOP : AI_ADMIN_LIFE_STATUS, 0);
			return InsertMsg(0, &request);
		}
		if (strcmp(action, "hunt") == 0)
		{
			char* actorText = strtok(NULL, seps);
			char* radiusText = strtok(NULL, seps);
			RanLife::UInt32 actorID = 0, radius = 150;
			if (!RanLife::ParseAdminID(actorText, actorID) ||
				(radiusText && !RanLife::ParseAdminID(radiusText, radius)) ||
				radius < 50 || radius > 300 || strtok(NULL, seps)) return NET_ERROR;
			SAI_ADMIN_LOCAL request(AI_ADMIN_LIFE_HUNT, actorID, NULL, radius);
			return InsertMsg(0, &request);
		}
		char* aiText = strtok(NULL, seps);
		char* markerText = strtok(NULL, seps);
		RanLife::UInt32 aiID = 0, markerID = 0;
		if ((strcmp(action, "start") != 0 && strcmp(action, "summon") != 0 &&
			 strcmp(action, "loadout") != 0) ||
			!RanLife::ParseAdminID(aiText, aiID) ||
			!RanLife::ParseAdminID(markerText, markerID) || strtok(NULL, seps)) return NET_ERROR;
		DWORD actionID = strcmp(action, "summon") == 0 ? AI_ADMIN_LIFE_SUMMON :
			(strcmp(action, "loadout") == 0 ? AI_ADMIN_LIFE_LOADOUT : AI_ADMIN_LIFE_START);
		SAI_ADMIN_LOCAL request(actionID, aiID);
		request.dwMarkerCharID = markerID;
		return InsertMsg(0, &request);
	}
	if (token && strcmp(token, "ai") == 0)
	{
		char* action = strtok(NULL, seps);
		char* idText = strtok(NULL, seps);
		if (!action || strcmp(action, "help") == 0)
		{
			CConsoleMessage::GetInstance()->Write("AI: ai spawn <template CharID> [name] | ai spawn-many <template CharID> <count> [prefix] | ai despawn <CharID|all> | ai status [CharID] | ai afk-start/afk-stop <CharID>");
			return 0;
		}

		if (strcmp(action, "despawn") == 0 && idText && strcmp(idText, "all") == 0)
		{
			SAI_ADMIN_LOCAL request(AI_ADMIN_DESPAWN_ALL, 0, NULL, 0);
			return InsertMsg(0, &request);
		}

		if (strcmp(action, "status") == 0 && !idText)
		{
			SAI_ADMIN_LOCAL request(AI_ADMIN_STATUS, 0);
			return InsertMsg(0, &request);
		}

		if (!idText)
		{
			CConsoleMessage::GetInstance()->Write("Usage: ai spawn <template CharID> [name] | ai spawn-many <template CharID> <count> [prefix] | ai despawn <CharID|all> | ai status [CharID] | ai afk-start/afk-stop <CharID>");
			return 0;
		}

		char* endId = NULL;
		unsigned long charId = strtoul(idText, &endId, 10);
		if (!endId || *endId != '\0' || charId == 0 || charId > 0xFFFFFFFFUL)
		{
			CConsoleMessage::GetInstance()->Write("Invalid CharID");
			return 0;
		}

		DWORD adminAction = AI_ADMIN_CHAR_STATUS;
		char* aiName = NULL;
		DWORD aiCount = 1;
		if (strcmp(action, "afk-start") == 0) adminAction = AI_ADMIN_AFK_START;
		else if (strcmp(action, "afk-stop") == 0) adminAction = AI_ADMIN_AFK_STOP;
		else if (strcmp(action, "spawn") == 0) { adminAction = AI_ADMIN_SPAWN; aiName = strtok(NULL, seps); }
		else if (strcmp(action, "spawn-many") == 0) adminAction = AI_ADMIN_SPAWN_MANY;
		else if (strcmp(action, "despawn") == 0) adminAction = AI_ADMIN_DESPAWN;
		else if (strcmp(action, "status") != 0)
		{
			CConsoleMessage::GetInstance()->Write("Unknown AI command; type ai help");
			return 0;
		}
		if (adminAction == AI_ADMIN_SPAWN_MANY)
		{
			char* countText = strtok(NULL, seps);
			char* endCount = NULL;
			unsigned long parsedCount = countText ? strtoul(countText, &endCount, 10) : 0;
			if (!countText || !endCount || *endCount != '\0' || parsedCount == 0 || parsedCount > SERVER_AI_MAX_COUNT)
			{
				CConsoleMessage::GetInstance()->Write("AI count must be 1-%u", SERVER_AI_MAX_COUNT);
				return 0;
			}
			aiCount = (DWORD)parsedCount;
			aiName = strtok(NULL, seps);
			if (aiName && strlen(aiName) > CHAR_SZNAME - 5)
			{
				CConsoleMessage::GetInstance()->Write("AI name prefix too long (max %u characters)", CHAR_SZNAME - 5);
				return 0;
			}
		}
		if (adminAction == AI_ADMIN_SPAWN && aiName && strlen(aiName) >= CHAR_SZNAME)
		{
			CConsoleMessage::GetInstance()->Write("AI name too long (max %u characters)", CHAR_SZNAME - 1);
			return 0;
		}
		SAI_ADMIN_LOCAL request(adminAction, (DWORD)charId, aiName, aiCount);
		return InsertMsg(0, &request);
	}
	while (token != NULL)
	{
		if (strcmp(token, "print_ip") == 0)
		{
			// SERVER_UTIL::CAddressChecker::GetInstance()->Save();
			return 0;
		}		
		// ���� ä�� ������, global
		if (strcmp(token, _T("chat")) == 0)
		{
			token = strtok(NULL, seps);
			if (token)
			{
				MsgSndChatGlobal(token);
				return 0;
			}
			else
			{
				return 0;
			}
		}
		//	Memo :	PROFILE ���.
		if( strcmp(token, "profile_on") == 0 )
		{
			g_bProfile = TRUE;
			CConsoleMessage::GetInstance()->Write("PROFILE ON");
			return 0;
		}
		//	Memo :	PROFILE ������.
		if( strcmp(token, "profile_off") == 0 )
		{
			g_bProfile = FALSE;
			CConsoleMessage::GetInstance()->Write("PROFILE OFF");
			return 0;
		}

		if (strcmp(token, "ipfilter_add_block") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->AddIPBlock( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "ipfilter_add_known") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->AddIPKnown( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "ipfilter_del_block") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->RemoveIPBlock( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "ipfilter_del_known") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->RemoveIPKnown( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if( strcmp(token, "ipfilter_save") == 0 )
		{
			CIPFilter::GetInstance()->DoListSave();
			return 0;
		}

		//iplimit
		if( strcmp(token, "iplimit_on") == 0 )
		{
			if ( m_pClientManager ){
				/*dmk14 blocker*/
				m_pClientManager->IPSetClientMax( CCfg::GetInstance()->GetIPClientMax(), true );
			}
			return 0;
		}

		if( strcmp(token, "iplimit_off") == 0 )
		{
			if ( m_pClientManager ){
				m_pClientManager->IPSetClientMax(0);
			}
			return 0;
		}

		if (strcmp(token, "iplimit_ip_remove") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				if ( m_pClientManager ){
					m_pClientManager->IPRemove( std::string(token) );
				}
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "iplimit_ip_clear") == 0)
		{
			if ( m_pClientManager ){
				m_pClientManager->IPClear();	
			}

			return 0;
		}

		if (strcmp(token, "iplimit_exclude_add") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				if ( m_pClientManager ){
					m_pClientManager->IPAddExcluded( std::string(token) );
				}

				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "iplimit_exclude_del") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				if ( m_pClientManager ){
					m_pClientManager->IPRemoveExcluded( std::string(token) );
				}

				return 0;
			}else{
				return 0;
			}
		}

		// Get next token
		token = strtok(NULL, seps);
	}	
	return 0;
}

//                        ,     
//                   ,   /^\     ___
//                  /^\_/   `...'  /`
//               ,__\    ,'     ~ (
//            ,___\ ,,    .,       \
//             \___ \\\ .'.'   .-.  )
//               .'.-\\\`.`.  '.-. (
//              / (==== ."".  ( o ) \
//            ,/u  `~~~'|  /   `-'   )
//           "")^u ^u^|~| `""".  ~_ /
//             /^u ^u ^\~\     ".  \\
//     _      /u^  u ^u  ~\      ". \\
//    ( \     )^ ^U ^U ^U\~\      ". \\
//   (_ (\   /^U ^ ^U ^U  ~|       ". `\
//  (_  _ \  )U ^ U^ ^U ^|~|        ". `\.
// (_  = _(\ \^ U ^U ^ U^ ~|          ".`.;
//(_ -(    _\_)U ^ ^ U^ ^|~|            ""
//(_    =   ( ^ U^ U^ ^ U ~|
//(_ -  ( ~  = ^ U ^U U ^|~/
// (_  =     (_^U^ ^ U^ U /
//  (_-   ~_(/ \^ U^ ^U^,"
//   (_ =  _/   |^ u^u."  
//    (_  (/    |u^ u.(   
//     (__/     )^u^ u/ 
//             /u^ u^(  
//            |^ u^ u/   
//            |u^ u^(       ____   
//            |^u^ u(    .-'    `-,
//             \^u ^ \  / ' .---.  \
//              \^ u^u\ |  '  `  ;  |
//               \u^u^u:` . `-'  ;  |
//                `-.^ u`._   _.'^'./
//                   "-.^.-```_=~._/
//                      `"------"'
// jgkim

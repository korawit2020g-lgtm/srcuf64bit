#include "stdafx.h"
#include "s_CAgentServer.h"
#include "RanLifeGMThaiFeedback.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeAdmissionPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"
#include "s_CRanLifeVirtualMsg.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMControlMessages.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMEvent.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMGuildControl.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeRestore.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterStateAgent.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterStatePolicy.h"
#include "../Lib_Client/G-Logic/GLServerAIConfig.h"
#include "../Lib_Engine/Common/StringUtils.h"
#include "RanFilter.h"
#include "s_CRandomNumber.h"  //Userpanel

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
	struct SRANLIFE_GM_PENDING
	{
		DWORD dwOperationID;
		DWORD dwAction;
		DWORD dwClientID;
		DWORD dwCharID;
		DWORD dwFieldServerID;
		DWORD dwStartedTick;
		DWORD dwFirstIdentity;
		DWORD dwCount;
		DWORD dwMapID;
		DWORD dwRadius, dwOwnerUser, dwOwnerField;
		OfflinePlayer::Transport::EndpointKey ownerEndpoint;
		int nChannel;
		DWORD dwNewlyCreatedMask[16];

		SRANLIFE_GM_PENDING ()
			: dwOperationID(0), dwAction(0), dwClientID(0),
			  dwCharID(0), dwFieldServerID(0), dwStartedTick(0),
			  dwFirstIdentity(0), dwCount(0), dwMapID(0), dwRadius(0), dwOwnerUser(0), dwOwnerField(0), nChannel(0)
		{ for (int index=0; index<16; ++index) dwNewlyCreatedMask[index]=0; }
	};

	typedef std::map<DWORD, SRANLIFE_GM_PENDING> RANLIFE_GM_PENDING_MAP;
	RANLIFE_GM_PENDING_MAP g_RanLifeGmPending;
	std::map<DWORD, DWORD> g_RanLifeGmLastCommand;
	DWORD g_dwRanLifeGmOperation = 0;
	// Bounded one-click requests. Only the owning Agent update thread reads or
	// writes these entries. No Field request or native registration is retried
	// after dispatch: the normal pending/acknowledgement path takes over.
	struct RanLifeAutoGuildRequest
	{
		DWORD leader, admin, adminUser, adminChar, client, field, map, profile;
		DWORD started, nextTry, lastNotice;
		int channel;
		char lastReport[RanLifeGm::DETAIL_BYTES], lastNotified[RanLifeGm::DETAIL_BYTES];
		OfflinePlayer::Transport::EndpointKey endpoint;
		RanLifeAutoGuildRequest() : leader(0), admin(0), adminUser(0), adminChar(0), client(0),
			field(0), map(0), profile(0), started(0), nextTry(0), lastNotice(0), channel(0)
		{ lastReport[0]=0; lastNotified[0]=0; }
	};
	std::map<DWORD,RanLifeAutoGuildRequest> g_RanLifeAutoGuild;
	bool RanLifeAutoGuildOwnerMatches(CClientManager* clients,const RanLifeAutoGuildRequest& q)
	{
		if(!clients || !clients->IsOnline(q.client) || clients->GetGaeaID(q.client)!=q.admin) return false;
		OfflinePlayer::Transport::EndpointKey current;
		if(!OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(clients,q.client,current) ||
		   !current.Same(q.endpoint) || OfflinePlayer::Transport::SharedAdapter().SuppressSend(clients,q.client)) return false;
		PGLCHARAG admin=GLAgentServer::GetInstance().GetChar(q.admin);
		return admin && admin->m_dwClientID==q.client && admin->m_dwUserID==q.adminUser &&
			admin->m_dwCharID==q.adminChar && UserPrivilegeRank(admin->m_dwUserLvl)>=USER_MASTER &&
			admin->m_nChannel==q.channel && admin->m_dwCurFieldSvr==q.field;
	}
	struct DesiredAgentState
	{
		std::vector<SRANLIFE_DBDESIRED> rows;
		RanLife::RestoreProof proof[500];
		RanLife::AdmissionSchedule admission;
		DWORD readTick, stepTick, logTick, cursor;
		bool attempted, valid;
		DesiredAgentState() : admission(GetTickCount() ^ 0x4147454eU),
			readTick(0), stepTick(0), logTick(0), cursor(0),
			attempted(false), valid(false) {}
	};
	std::map<const CAgentServer*, DesiredAgentState> g_RanLifeDesiredAgents;
	struct RanLifeRouteGrace
	{
		DWORD map, tick;
		RanLifeRouteGrace() : map(0), tick(0) {}
		RanLifeRouteGrace(DWORD value,DWORD now) : map(value), tick(now) {}
	};
	std::map<DWORD,RanLifeRouteGrace> g_RanLifeRouteGrace;
	std::map<DWORD,RanLife::HunterFieldStateAwayProof> g_RanLifeHunterAway;

	bool RanLifeExactMapMatches(GLAgentServer& server,DWORD mapID,DWORD fieldID)
	{
		if (fieldID>=FIELDSERVER_MAX) return false;
		SNATIVEID exactMap(mapID);
		// Legacy metadata lookup intentionally aliases submaps to main/0.
		// AI ownership additionally requires that exact runtime land to exist.
		return server.GetByMapID(exactMap)!=NULL && server.GetFieldServer(exactMap)==fieldID;
	}

	bool RanLifeSourceSlotMatches(DWORD slot, DWORD maxClient, DWORD field, DWORD channel)
	{
		if (field>=FIELDSERVER_MAX || channel>=MAX_CHANNEL_NUMBER) return false;
		const DWORD expected=channel*MAX_CHANNEL_NUMBER+field;
		return slot==expected || slot==maxClient+expected;
	}

	bool RanLifeScopedStart(DWORD action)
	{ return action>=GLMSG::RANLIFE_GM_HUNT_START && action<=GLMSG::RANLIFE_GM_AFK_START; }
	bool RanLifeScopedStop(DWORD action)
	{ return action>=GLMSG::RANLIFE_GM_HUNT_STOP && action<=GLMSG::RANLIFE_GM_AFK_STOP; }
	DWORD RanLifeScopedMode(DWORD action)
	{
		if (RanLifeScopedStart(action)) return action-GLMSG::RANLIFE_GM_HUNT_START+1;
		if (RanLifeScopedStop(action)) return action-GLMSG::RANLIFE_GM_HUNT_STOP+1;
		return 0;
	}

	DWORD NextRanLifeGmOperation ()
	{
		++g_dwRanLifeGmOperation;
		if (!g_dwRanLifeGmOperation) ++g_dwRanLifeGmOperation;
		return g_dwRanLifeGmOperation;
	}

	void SendRanLifeGmText ( CAgentServer& agent, DWORD dwClient,
		const char* szText )
	{
		if (!szText || !szText[0]) return;
        const std::string translated=RanLifeGmThai::Translate(szText);
        const char* remaining=translated.c_str();
        while (*remaining)
        {
            while (*remaining==' ') ++remaining;
            if (!*remaining) break;
            const DWORD length=DWORD(strlen(remaining));
            const DWORD part=RanLifeGm::MessageChunk(remaining,length,CHAT_MSG_SIZE);
            if (!part) break;
            NET_CHAT_FB feedback;
            memset(feedback.szName,0,sizeof(feedback.szName));
            memset(feedback.szChatMsg,0,sizeof(feedback.szChatMsg));
            feedback.emType=CHAT_TYPE_PRIVATE;
            StringCchCopyA(feedback.szName,CHR_ID_LENGTH+1,"RanLife");
            StringCchCopyNA(feedback.szChatMsg,CHAT_MSG_SIZE+1,remaining,part);
            agent.SendClient(dwClient,&feedback);
            remaining+=part;
        }
	}
}

namespace RanLifeGmControl
{
    void FinishGuild(CAgentServer& agent,DWORD admin,DWORD operation,bool ok,const char* text)
    {
        RANLIFE_GM_PENDING_MAP::iterator found=g_RanLifeGmPending.find(admin);
        if (found==g_RanLifeGmPending.end() || found->second.dwAction!=RanLifeGm::ACTION_GUILD_CREATE ||
            found->second.dwOperationID!=operation) return;
        const SRANLIFE_GM_PENDING state=found->second;
        g_RanLifeGmPending.erase(found);
        PGLCHARAG player=GLAgentServer::GetInstance().GetChar(admin);
        if (player && player->m_dwClientID==state.dwClientID && player->m_dwCharID==state.dwCharID &&
            UserPrivilegeRank(player->m_dwUserLvl)>=USER_MASTER)
            SendRanLifeGmText(agent,state.dwClientID,text);
        CConsoleMessage::GetInstance()->Write("RanLife GM guild final: op=%u admin=%u success=%u detail=%s",
            operation,admin,ok?1:0,text?text:"");
    }
}

bool RanLife::HunterFieldStateAway(UInt32 user,UInt32 generation)
{
	std::map<DWORD,RanLife::HunterFieldStateAwayProof>::const_iterator found=g_RanLifeHunterAway.find(user);
	return found!=g_RanLifeHunterAway.end() && found->second.Active(generation,GetTickCount());
}

void CAgentServer::RanLifeDesiredFrame()
{
    const DWORD now=GetTickCount();
    for (RANLIFE_GM_PENDING_MAP::iterator probe=g_RanLifeGmPending.begin();probe!=g_RanLifeGmPending.end();)
    {
        const SRANLIFE_GM_PENDING expired=probe->second;
        if (expired.dwAction!=RanLifeGm::ACTION_HUNT_PREFLIGHT || DWORD(now-expired.dwStartedTick)<30000U)
        { ++probe; continue; }
        const DWORD admin=probe->first;
        g_RanLifeGmPending.erase(probe++);
        PGLCHARAG owner=GLAgentServer::GetInstance().GetChar(admin);
        OfflinePlayer::Transport::EndpointKey endpoint;
        if (owner && m_pClientManager->IsOnline(expired.dwClientID) &&
            m_pClientManager->GetGaeaID(expired.dwClientID)==admin &&
            owner->m_dwClientID==expired.dwClientID && owner->m_dwCharID==expired.dwCharID &&
            owner->m_dwUserID==expired.dwOwnerUser && owner->m_nChannel==expired.nChannel &&
            UserPrivilegeRank(owner->m_dwUserLvl)>=USER_MASTER &&
            OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,expired.dwClientID,endpoint) &&
            endpoint.Same(expired.ownerEndpoint) &&
            !OfflinePlayer::Transport::SharedAdapter().SuppressSend(m_pClientManager,expired.dwClientID))
            SendRanLifeGmText(*this,expired.dwClientID,"Hunt timed out: no Field response; nothing saved");
    }
	// Commands commit SQL first. Do not compete with their in-flight shadow
	// bookkeeping; expired/failed commands leave intent for this worker.
	for (RANLIFE_GM_PENDING_MAP::const_iterator i=g_RanLifeGmPending.begin();
		i!=g_RanLifeGmPending.end(); ++i)
		if (i->second.dwAction!=GLMSG::RANLIFE_GM_STATUS &&
			i->second.dwAction!=RanLifeGm::ACTION_GUILD_CREATE &&
			DWORD(now-i->second.dwStartedTick)<30000) return;
	DesiredAgentState& state=g_RanLifeDesiredAgents[this];
	COdbcManager* db=COdbcManager::GetInstance();
	if (!state.attempted || DWORD(now-state.readTick)>=5000)
	{
		state.attempted=true; state.readTick=now;
		std::vector<SRANLIFE_DBDESIRED> fresh;
		state.valid=db && db->ListRanLifeDesiredStates(fresh)==DB_OK;
		if (state.valid)
		{
			state.rows.swap(fresh);
			for (size_t i=0;i<state.rows.size();++i)
				state.admission.Observe(state.rows[i].dwUserNum,
					static_cast<RanLife::AdmissionRevision>(state.rows[i].llRevision),
					state.rows[i].bActive!=FALSE,now);
		}
		else if (!state.logTick || DWORD(now-state.logTick)>=60000)
		{
			state.logTick=now;
			CConsoleMessage::GetInstance()->Write(
				"RanLife Agent restore paused: SQL desired-state unavailable; sessions retained");
		}
	}
	if (!state.valid || state.rows.empty()) return;
	const DWORD maintenance=DWORD(now-state.stepTick)>=1000 ? 32U : 0U;
	if (maintenance) state.stepTick=now;
	// Admission is independent of the slow maintenance cursor. Scan only the
	// bounded cached rows in memory; consume the gap BEFORE the fresh PK read,
	// so failed SQL/load attempts cannot turn into a query on every frame.
	DWORD candidate=DWORD(-1),longestWait=0;
	for (DWORD i=0;i<state.rows.size();++i)
	{
		const SRANLIFE_DBDESIRED& row=state.rows[i];
		if (!row.bActive || !row.dwMode ||
			!state.admission.Ready(row.dwUserNum,
				static_cast<RanLife::AdmissionRevision>(row.llRevision),now) ||
			m_RanLifeVirtualSessions.FindByUser(row.dwUserNum)) continue;
		const RanLife::AdmissionTicket* ticket=state.admission.Find(row.dwUserNum);
		const DWORD waited=now-ticket->due;
		if (candidate==DWORD(-1) || waited>longestWait)
		{ candidate=i; longestWait=waited; }
	}
	if (candidate!=DWORD(-1) && !state.admission.TryAdmit(
		state.rows[candidate].dwUserNum,
		static_cast<RanLife::AdmissionRevision>(state.rows[candidate].llRevision),now))
		candidate=DWORD(-1);
	const DWORD admissions=candidate!=DWORD(-1) ? 1U : 0U;
	for (DWORD checked=0; checked<maintenance+admissions &&
		checked<state.rows.size()+admissions; ++checked)
	{
		const bool admission=admissions && checked==0;
		const SRANLIFE_DBDESIRED& cached=state.rows[admission ? candidate :
			state.cursor++ % state.rows.size()];
		if (!cached.dwMode || !cached.llRevision) continue;
		SRANLIFE_DBDESIRED desired;
		if (!db || db->GetRanLifeDesiredState(cached.dwUserNum,desired)!=DB_OK) continue;
		const DWORD user=desired.dwUserNum;
		if (user<20000 || user>20499) continue;
		state.admission.Observe(user,static_cast<RanLife::AdmissionRevision>(desired.llRevision),
			desired.bActive!=FALSE,now);
		const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(user);
		if (desired.bActive && !RanLifeExactMapMatches(GLAgentServer::GetInstance(),
			desired.dwMapID,desired.dwFieldServerID))
		{
			if (record)
			{
				const RanLife::VirtualSessionKey key=record->key;
				RanLifeVirtualTeardown(key,false); // Drop only the invalid Agent shadow, never unload Field.
			}
			continue; // Preserve SQL intent; never create a fallback-map shadow.
		}
		PGLCHARAG actor=record ? GLAgentServer::GetInstance().GetCharID(desired.dwCharNum) : NULL;
		RanLife::RestoreProof& proof=state.proof[user-20000];
		if (record && proof.generation!=record->key.generation)
			proof.Reset(record->key.generation,now);
		std::map<DWORD,RanLifeRouteGrace>::iterator grace=g_RanLifeRouteGrace.find(user);
		const bool routeGrace=grace!=g_RanLifeRouteGrace.end() &&
			DWORD(now-grace->second.tick)<15000 && actor &&
			actor->m_sCurMapID.dwID==grace->second.map;
		if (grace!=g_RanLifeRouteGrace.end() && !routeGrace)
			g_RanLifeRouteGrace.erase(grace);
		std::map<DWORD,RanLife::HunterFieldStateAwayProof>::iterator away=g_RanLifeHunterAway.find(user);
		const bool supplyGrace=record && actor && desired.dwMode==1 &&
			away!=g_RanLifeHunterAway.end() && away->second.Matches(record->key.generation,
				actor->m_sCurMapID.dwID,desired.dwMapID,RanLife::AdmissionRevision(desired.llRevision),now);
		if(away!=g_RanLifeHunterAway.end() && !supplyGrace)g_RanLifeHunterAway.erase(away);
		const bool binding=record && actor && actor->m_dwUserID==user &&
			actor->m_dwGaeaID==record->binding.agentGaeaId &&
			(actor->m_sCurMapID.dwID==desired.dwMapID ||
				(desired.dwMode==1 && (routeGrace || supplyGrace || (RanLife::GMEventAgentDesiredMatches(m_RanLifeVirtualSessions,user,desired.dwMapID,desired.dwRadius,desired.llRevision) &&
                RanLife::GMEventAgentMapMatches(m_RanLifeVirtualSessions,user,actor->m_sCurMapID.dwID))))) &&
			actor->m_dwCurFieldSvr==desired.dwFieldServerID &&
			actor->m_nChannel==int(desired.dwChannel);
		const RanLife::RestoreAction action=RanLife::DecideRestoreShadow(true,true,
			desired.bActive!=FALSE,record!=NULL,record && record->IsOnline(),binding,
			record && proof.proven && proof.Expired(record->key.generation,now),proof.ProbeDue(now));
		if (action==RanLife::RESTORE_KEEP) continue;
		if (action==RanLife::RESTORE_DROP_SHADOW || action==RanLife::RESTORE_RESET_SHADOW)
		{
			const RanLife::VirtualSessionKey key=record->key;
			RanLifeVirtualTeardown(key,false); // Agent-only repair, never unload Field.
			record=NULL;
		}
		if (!desired.bActive) continue;
		if (!record)
		{
			// A never-proven shadow can wait through a long randomized Field
			// queue; it is not READY and must not churn on the 45-second TTL.
			// The fresh revision must still match the ticket consumed above.
			if (!admission || desired.llRevision!=cached.llRevision) continue;
			DWORD created[16]={0};
			if (!RanLifeVirtualOnlineRange(user,1,desired.dwFieldServerID,
				int(desired.dwChannel),desired.dwMapID,created)) continue;
			record=m_RanLifeVirtualSessions.FindByUser(user);
			if (!record) continue;
			proof.Reset(record->key.generation,now);
			CConsoleMessage::GetInstance()->Write(
				"RanLife Agent restore: user=%u mode=%u map=%u/%u generation=%u",
				user,desired.dwMode,desired.dwMapID & 65535U,desired.dwMapID >> 16,
				record->key.generation);
		}
		SRANLIFE_FIELD_READY_REQUEST request(user,desired.dwCharNum,record->key.generation);
		SendFieldSvr(int(desired.dwFieldServerID),&request,int(desired.dwChannel));
		proof.SentProbe(now);
	}
}

int CAgentServer::InsertMsg(int nClient, void* pMsg)
{
	if (NULL != pMsg) {
		NET_MSG_GENERIC* pNmg = (NET_MSG_GENERIC*) pMsg;
		m_pRecvMsgManager->MsgQueueInsert(nClient, pNmg, pNmg->dwSize);
	}
	return 0;
}

int CAgentServer::InsertLocalMsg(int nClient, void* pMsg)
{
	if (NULL != pMsg) {
		NET_MSG_GENERIC* pNmg = (NET_MSG_GENERIC*) pMsg;
		return m_pRecvMsgManager->MsgQueueInsert(
			nClient, pNmg, pNmg->dwSize, true) ? 0 : NET_ERROR;
	}
	return NET_ERROR;
}

// Runs on the same Agent update thread as authenticated GM message dispatch.
// This uses the same native party gate, event preflight and Field reply tracking
// as the original command; it never invents a network message or bypasses them.
void CAgentServer::RanLifeAutoGuildFrame(DWORD now)
{
    static DWORD nextTick=0;
    if(g_RanLifeAutoGuild.empty() || (LONG)(now-nextTick)<0) return;
    nextTick=now+500;
    for(std::map<DWORD,RanLifeAutoGuildRequest>::iterator it=g_RanLifeAutoGuild.begin();
        it!=g_RanLifeAutoGuild.end();++it)
    {
        RanLifeAutoGuildRequest& q=it->second;
        if((LONG)(now-q.nextTry)<0)continue;
        q.nextTry=now+5000;
        if(!RanLifeAutoGuildOwnerMatches(m_pClientManager,q))
        {
            g_RanLifeAutoGuild.erase(it); // disconnected, privilege changed, or owner moved Field/channel
            return;
        }
        if(DWORD(now-q.started)>=600000U)
        {
            if(q.lastReport[0]) SendRanLifeGmText(*this,q.client,q.lastReport);
            SendRanLifeGmText(*this,q.client,"Guild auto timed out: request was not sent to the event");
            g_RanLifeAutoGuild.erase(it);
            return;
        }
        SNATIVEID map(q.map);
        if(!RanLifeGm::Valid(RanLifeGm::ACTION_EVENT_PLAN,q.map,16,q.profile) ||
           RanLifeGm::EventGuildLeader(q.profile)!=q.leader || q.field>=FIELDSERVER_MAX ||
           GLAgentServer::GetInstance().GetFieldServer(map)!=q.field ||
           !RanLifeExactMapMatches(GLAgentServer::GetInstance(),q.map,q.field))
        {
            SendRanLifeGmText(*this,q.client,"Guild auto stopped: event map or profile changed");
            g_RanLifeAutoGuild.erase(it);
            return;
        }
        // Preserve ordinary GM mutation serialization. An uncertain earlier
        // Field acknowledgement never causes the same request to be retried.
        bool busy=false;
        for(RANLIFE_GM_PENDING_MAP::iterator m=g_RanLifeGmPending.begin();m!=g_RanLifeGmPending.end();)
        {
            if(m->second.dwAction==GLMSG::RANLIFE_GM_STATUS) { ++m; continue; }
            if(m->second.dwAction==RanLifeGm::ACTION_GUILD_CREATE || DWORD(now-m->second.dwStartedTick)<30000U)
            { busy=true; break; }
            if(m->second.dwAction==RanLifeGm::ACTION_EVENT_PLAN)
                RanLife::GMEventAgentFinishPlan(m_RanLifeVirtualSessions,m->second.dwOperationID,true);
            g_RanLifeGmPending.erase(m++);
        }
        if(busy)return;
        bool waitable=false, blockedMember=false;
        char report[RanLifeGm::DETAIL_BYTES]={0};
        if(!RanLifeGMGuildPartiesReady(q.leader,RanLifeGm::EventLevel(q.profile),q.map,
            q.field,q.channel,report,sizeof(report),&waitable,&blockedMember))
        {
            StringCchCopyA(q.lastReport,sizeof(q.lastReport),report);
            if(waitable && blockedMember && strcmp(q.lastNotified,report)!=0 && DWORD(now-q.lastNotice)>=30000U)
            {
                SendRanLifeGmText(*this,q.client,report);
                StringCchCopyA(q.lastNotified,sizeof(q.lastNotified),report);
                CConsoleMessage::GetInstance()->Write("RanLife PvP wait: leader=%u %s",q.leader,report);
                q.lastNotice=now;
            }
            if(!waitable)
            {
                SendRanLifeGmText(*this,q.client,report);
                SendRanLifeGmText(*this,q.client,"Guild auto stopped: request was not sent to the event");
                g_RanLifeAutoGuild.erase(it);
            }
            return;
        }
        // This call rechecks native event phase, exact guild, all 16 live AI,
        // desired assignments and capacity before it registers participants.
        // The database-backed party check may have taken time. Verify the GM
        // again before the native registration side effects begin.
        if(!RanLifeAutoGuildOwnerMatches(m_pClientManager,q))
        { g_RanLifeAutoGuild.erase(it); return; }
        PGLCHARAG admin=GLAgentServer::GetInstance().GetChar(q.admin);
        RanLifeGm::EventPlanRequest plan;
        plan.base.dwOperationID=NextRanLifeGmOperation();
        DWORD first=0;
        if(!RanLife::GMEventAgentPreflight(*this,m_RanLifeVirtualSessions,admin,
            RanLifeGm::ACTION_EVENT_PLAN,q.map,16,q.profile,report,sizeof(report),
            &first,plan.generations,plan.base.dwOperationID))
        {
            SendRanLifeGmText(*this,q.client,report);
            SendRanLifeGmText(*this,q.client,"Guild auto stopped: request was not sent to the event");
            g_RanLifeAutoGuild.erase(it);
            return;
        }
        // If the GM disconnected while preflight was registering AI, undo only
        // this operation's new registrations and do not send a Field request.
        if(!RanLifeAutoGuildOwnerMatches(m_pClientManager,q))
        {
            RanLife::GMEventAgentFinishPlan(m_RanLifeVirtualSessions,plan.base.dwOperationID,false);
            g_RanLifeAutoGuild.erase(it);
            return;
        }
        plan.base.dwAction=RanLifeGm::ACTION_EVENT_PLAN;
        plan.base.dwAdminGaeaID=q.admin;
        plan.base.dwTemplateCharID=q.map;
        plan.base.dwCount=16;
        plan.base.dwRadius=q.profile;
        plan.base.dwFirstIdentity=first;
        SRANLIFE_GM_PENDING pending;
        pending.dwOperationID=plan.base.dwOperationID; pending.dwAction=plan.base.dwAction;
        pending.dwClientID=q.client; pending.dwCharID=q.adminChar; pending.dwFieldServerID=q.field;
        pending.dwStartedTick=now; pending.dwFirstIdentity=first; pending.dwCount=16;
        pending.dwMapID=q.map; pending.nChannel=q.channel;
        g_RanLifeGmPending[q.admin]=pending;
        const int sent=SendFieldSvr((int)q.field,&plan.base,q.channel);
        if(sent!=NET_OK)
        {
            g_RanLifeGmPending.erase(q.admin);
            RanLife::GMEventAgentFinishPlan(m_RanLifeVirtualSessions,plan.base.dwOperationID,false);
            SendRanLifeGmText(*this,q.client,"Control request was not acknowledged by Field; query control/guild status before retry");
        }
        else
        {
            if(report[0])SendRanLifeGmText(*this,q.client,report);
            char feedback[CHAT_MSG_SIZE+1]={0};
            _snprintf(feedback,CHAT_MSG_SIZE,"RanLife command accepted by Agent (op=%u); waiting for Field",plan.base.dwOperationID);
            feedback[CHAT_MSG_SIZE]=0;
            SendRanLifeGmText(*this,q.client,feedback);
        }
        g_RanLifeAutoGuild.erase(it); // no retries after any dispatch result
        return;
    }
}
int CAgentServer::MsgProcess(MSG_LIST* pMsg)
{	
	if (pMsg == NULL) return 0;

	DWORD dwClient=0, dwGaeaID=0;
	NET_MSG_GENERIC* nmg = (NET_MSG_GENERIC*) pMsg->Buffer;
	if (nmg == NULL || nmg->dwSize > NET_DATA_BUFSIZE) return NET_ERROR;
	if (!OfflinePlayer::Transport::SharedAdapter().AllowQueuedDispatch(pMsg)) return NET_OK;
	if (ProcessOfflinePlayer(pMsg)) return NET_OK;
	if (!pMsg->bLocalOrigin && OfflinePlayerBlocks(pMsg->dwClient)) return NET_OK;
	if (nmg->nType==NET_MSG_GCTRL_CLUB_NEW_DB2AGT)
	{
		if (!pMsg->bLocalOrigin || nmg->dwSize!=sizeof(GLMSG::SNET_CLUB_NEW_DB2AGT)) return NET_ERROR;
		// Virtual slots are not indexes into the real client-manager array.
		return SUCCEEDED(GLAgentServer::GetInstance().MsgProcess(nmg,pMsg->dwClient,GAEAID_NULL)) ? NET_OK : NET_ERROR;
	}

	// Console controls are serialized through the owning Agent worker.  Never
	// accept this private command type from a socket/Field/Session connection.
	if (pMsg->bLocalOrigin && nmg->nType == NET_MSG_RANLIFE_AGENT_ADMIN_LOCAL)
	{
		if (nmg->dwSize != sizeof(SRANLIFE_AGENT_ADMIN_LOCAL)) return NET_ERROR;
		SRANLIFE_AGENT_ADMIN_LOCAL* request =
			(SRANLIFE_AGENT_ADMIN_LOCAL*)nmg;
		switch (request->dwAction)
		{
		case RANLIFE_AGENT_ADMIN_ONLINE:
			CConsoleMessage::GetInstance()->Write("RanLife: use map-scoped GM commands to persist a deployment");
			break;
		case RANLIFE_AGENT_ADMIN_OFFLINE:
			if (!COdbcManager::GetInstance()->StopRanLifeDesiredStates(
				DWORD(-1),DWORD(-1),0,DWORD(-1))) return NET_ERROR;
			RanLifeVirtualOfflinePopulation();
			break;
		case RANLIFE_AGENT_ADMIN_STATUS:
			RanLifeVirtualStatus();
			break;
		default:
			return NET_ERROR;
		}
		return NET_OK;
	}
	if (nmg->nType == NET_MSG_RANLIFE_AGENT_ADMIN_LOCAL) return NET_ERROR;
	dwClient = pMsg->dwClient;
	// Instance feedback may change authoritative map/party state: Field lane only.
	if (nmg->nType == NET_MSG_GCTRL_CREATE_INSTANT_MAP_FB)
	{
		const DWORD maxClient=(DWORD)m_nMaxClient;
		if (pMsg->bLocalOrigin || nmg->dwSize!=sizeof(GLMSG::SNETREQ_CREATE_INSTANT_MAP_FB) ||
			dwClient<maxClient+NET_RESERVED_SLOT || dwClient>=maxClient*2 ||
			!m_pClientManager->IsFieldOnline(dwClient) ||
			!m_pClientManager->IsOnline(dwClient-maxClient) ||
			m_pClientManager->GetGaeaID(dwClient)!=m_pClientManager->GetGaeaID(dwClient-maxClient))
			return NET_ERROR;
	}
	dwGaeaID = m_pClientManager->GetGaeaID ( dwClient );

	if (nmg->nType == NET_MSG_GM_RANLIFE_C2A)
	{
		if (pMsg->bLocalOrigin || dwClient < NET_RESERVED_SLOT ||
			IsRanLifeVirtualClient(dwClient) ||
			nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_C2A))
			return NET_ERROR;

		PGLCHARAG pAdmin = GLAgentServer::GetInstance().GetChar(dwGaeaID);
		if (!pAdmin || pAdmin->m_dwClientID != dwClient ||
			UserPrivilegeRank(pAdmin->m_dwUserLvl) < USER_MASTER)
		{
			SendRanLifeGmText(*this, dwClient,
				"RanLife denied: USER_MASTER required");
			return NET_OK;
		}

		const DWORD now = GetTickCount();
		RANLIFE_GM_PENDING_MAP::iterator pending =
			g_RanLifeGmPending.find(dwGaeaID);
		const bool guildStatus=((GLMSG::SNET_GM_RANLIFE_C2A*)nmg)->dwAction==RanLifeGm::ACTION_GUILD_STATUS;
		if (pending != g_RanLifeGmPending.end() && !guildStatus)
		{
			if (pending->second.dwAction==RanLifeGm::ACTION_GUILD_CREATE || (DWORD)(now - pending->second.dwStartedTick) < 30000)
			{
				SendRanLifeGmText(*this, dwClient,
					"RanLife busy: wait for the previous server response");
				return NET_OK;
			}
			// A timed-out Field reply is unknown. Keep native registration and
			// release the provisional operation marker for status/retry.
			if (pending->second.dwAction==RanLifeGm::ACTION_EVENT_PLAN)
				RanLife::GMEventAgentFinishPlan(m_RanLifeVirtualSessions,pending->second.dwOperationID,true);
			g_RanLifeGmPending.erase(pending);
		}
		std::map<DWORD, DWORD>::iterator last =
			g_RanLifeGmLastCommand.find(dwGaeaID);
		if (last != g_RanLifeGmLastCommand.end() &&
			(DWORD)(now - last->second) < 500)
		{
			SendRanLifeGmText(*this, dwClient,
				"RanLife throttled: wait before sending another command");
			return NET_OK;
		}

		GLMSG::SNET_GM_RANLIFE_C2A* request =
			(GLMSG::SNET_GM_RANLIFE_C2A*)nmg;
		const bool validCreate = request->dwAction == GLMSG::RANLIFE_GM_CREATE &&
			request->dwTemplateCharID && request->dwTemplateCharID <= 0x7fffffff &&
			request->dwCount &&
			request->dwCount <= RanLife::VIRTUAL_SESSION_LIMIT && !request->dwRadius;
		const bool validCreateAuto = request->dwAction == GLMSG::RANLIFE_GM_CREATE_AUTO &&
			!request->dwTemplateCharID && request->dwCount &&
			request->dwCount <= RanLife::VIRTUAL_SESSION_LIMIT && !request->dwRadius;
		const bool validStart = request->dwAction == GLMSG::RANLIFE_GM_START &&
			!request->dwTemplateCharID && request->dwCount &&
			request->dwCount <= RanLife::VIRTUAL_SESSION_LIMIT &&
			request->dwRadius >= 50 && request->dwRadius <= 300;
		const bool validSimple =
			(request->dwAction == GLMSG::RANLIFE_GM_STOP ||
			 request->dwAction == GLMSG::RANLIFE_GM_STATUS) &&
			!request->dwTemplateCharID && !request->dwCount && !request->dwRadius;
		const bool validList = request->dwAction == GLMSG::RANLIFE_GM_LIST &&
			!request->dwTemplateCharID && request->dwCount >= 1 &&
			request->dwCount <= 50 && !request->dwRadius;
		const DWORD scopedMode=RanLifeScopedMode(request->dwAction);
		const bool scopedStart=RanLifeScopedStart(request->dwAction);
		const bool scopedStop=RanLifeScopedStop(request->dwAction);
		const SNATIVEID targetMap(request->dwTemplateCharID);
		const bool scopedMap=scopedMode && targetMap.wMainID<65535 && targetMap.wSubID<65535 &&
			(scopedMode==1 || targetMap==SNATIVEID(22,0));
		const bool validScoped=scopedMap && ((scopedStart && request->dwCount &&
			request->dwCount<=(scopedMode==1 ? 450U : 25U) &&
			(scopedMode==1 ? request->dwRadius>=50 && request->dwRadius<=300 : !request->dwRadius)) ||
			(scopedStop && !request->dwCount && !request->dwRadius));
		const bool validControl=RanLifeGm::Valid(request->dwAction,request->dwTemplateCharID,request->dwCount,request->dwRadius);
		if ((!validCreate && !validCreateAuto && !validStart && !validSimple && !validList && !validScoped && !validControl) ||
			pAdmin->m_dwCurFieldSvr >= FIELDSERVER_MAX || pAdmin->m_nChannel < 0)
		{
			SendRanLifeGmText(*this, dwClient,
				"RanLife denied: invalid command or no active Field");
			return NET_OK;
		}

		// A validated stop cancels waiting submissions too. Already-dispatched
		// operations stay with the original acknowledgement/timeout handling.
		if (request->dwAction==GLMSG::RANLIFE_GM_STOP)
			g_RanLifeAutoGuild.clear();
		else if (request->dwAction==RanLifeGm::ACTION_EVENT_STOP)
		{
			for(std::map<DWORD,RanLifeAutoGuildRequest>::iterator q=g_RanLifeAutoGuild.begin();q!=g_RanLifeAutoGuild.end();)
			{
				if(q->second.map==request->dwTemplateCharID && q->second.channel==pAdmin->m_nChannel)
					g_RanLifeAutoGuild.erase(q++);
				else ++q;
			}
		}
		if (request->dwAction == GLMSG::RANLIFE_GM_LIST)
		{
			const DWORD pageSize = 10;
			const DWORD total = m_RanLifeVirtualSessions.Count();
			const DWORD pages = total ? (total + pageSize - 1) / pageSize : 1;
			const DWORD page = request->dwCount;
			if (page > pages)
			{
				char invalidPage[CHAT_MSG_SIZE+1] = {0};
				_snprintf(invalidPage, CHAT_MSG_SIZE,
					"RanLife list page=%u is out of range; available=1-%u",
					page, pages);
				invalidPage[CHAT_MSG_SIZE] = 0;
				SendRanLifeGmText(*this, dwClient, invalidPage);
				return NET_OK;
			}

			char summary[CHAT_MSG_SIZE+1] = {0};
			_snprintf(summary, CHAT_MSG_SIZE,
				"RanLife online page=%u/%u sessions=%u online=%u ready=%u",
				page, pages, total, m_RanLifeVirtualSessions.OnlineCount(),
				m_RanLifeVirtualSessions.ReadyCount());
			summary[CHAT_MSG_SIZE] = 0;
			SendRanLifeGmText(*this, dwClient, summary);

			const DWORD first = (page - 1) * pageSize;
			const DWORD lastEntry = first + pageSize;
			DWORD found = 0;
			for (DWORD ordinal=0; ordinal<RanLife::VIRTUAL_SESSION_LIMIT; ++ordinal)
			{
				const RanLife::VirtualSessionRecord* record =
					m_RanLifeVirtualSessions.FindByUser(
						RANLIFE_VIRTUAL_USER_BASE + ordinal);
				if (!record) continue;
				const DWORD position = found++;
				if (position < first || position >= lastEntry) continue;

				PGLCHARAG actor = GLAgentServer::GetInstance().GetCharID(
					record->identity.charId);
				const bool ready = record->IsReady() && actor &&
					actor->m_dwCharID == record->identity.charId;
				const char* status = ready ? "ON" :
					(record->IsOnline() ? "WAIT" : "OFF");
				char line[CHAT_MSG_SIZE+1] = {0};
				_snprintf(line, CHAT_MSG_SIZE,
					"#%u %s %s Lv%u CharID=%u Field=%u",
					position + 1, record->identity.name, status,
					actor ? (DWORD)actor->m_wLevel : 0,
					record->identity.charId,
					ready ? record->binding.fieldServerId : 0);
				line[CHAT_MSG_SIZE] = 0;
				SendRanLifeGmText(*this, dwClient, line);
			}
			g_RanLifeGmLastCommand[dwGaeaID] = now;
			CConsoleMessage::GetInstance()->Write(
				"RanLife GM list: user=%u char=%u page=%u/%u sessions=%u online=%u ready=%u",
				pAdmin->m_dwUserID, pAdmin->m_dwCharID, page, pages, total,
				m_RanLifeVirtualSessions.OnlineCount(),
				m_RanLifeVirtualSessions.ReadyCount());
			return NET_OK;
		}

		if (request->dwAction==RanLifeGm::ACTION_GUILD_STATUS)
		{
			char report[RanLifeGm::DETAIL_BYTES]={0};
			RanLifeGMGuild::Status(request->dwTemplateCharID,report,sizeof(report));
			SendRanLifeGmText(*this,dwClient,report);
			g_RanLifeGmLastCommand[dwGaeaID]=now;
			return NET_OK;
		}

		// Serialize mutation acknowledgements across all GMs. A READY session
		// cannot be reused by a second start while an earlier stop is in flight.
		if (request->dwAction != GLMSG::RANLIFE_GM_STATUS && request->dwAction != GLMSG::RANLIFE_GM_LIST)
		{
			RANLIFE_GM_PENDING_MAP::iterator mutation=g_RanLifeGmPending.begin();
			while (mutation!=g_RanLifeGmPending.end())
			{
				if (mutation->second.dwAction==GLMSG::RANLIFE_GM_STATUS) { ++mutation; continue; }
				if (mutation->second.dwAction==RanLifeGm::ACTION_GUILD_CREATE || (DWORD)(now-mutation->second.dwStartedTick)<30000)
				{
					SendRanLifeGmText(*this,dwClient,"RanLife busy: another GM mutation is awaiting Field acknowledgement");
					return NET_OK;
				}
				// Expiry invalidates correlation only; never infer that actors failed.
				g_RanLifeGmPending.erase(mutation++);
			}
		}

		if (request->dwAction == GLMSG::RANLIFE_GM_START)
		{
			SendRanLifeGmText(*this, dwClient,
				"Use /ranlife_hunt, /ranlife_shop or /ranlife_afk; map-scoped SQL configuration is required");
			return NET_OK;
		}
		if (request->dwAction == GLMSG::RANLIFE_GM_STOP &&
			!COdbcManager::GetInstance()->StopRanLifeDesiredStates(
				DWORD(-1),DWORD(-1),0,DWORD(-1)))
		{
			SendRanLifeGmText(*this,dwClient,"RanLife stop rejected: SQL intent was not saved; runtime retained");
			return NET_OK;
		}

		DWORD targetField=pAdmin->m_dwCurFieldSvr;
		DWORD firstIdentity=0;
		DWORD newlyCreated[16]={0};
		if (validScoped)
		{
			SNATIVEID mutableMap=targetMap;
			targetField=GLAgentServer::GetInstance().GetFieldServer(mutableMap);
			if (targetField>=FIELDSERVER_MAX)
			{
				SendRanLifeGmText(*this,dwClient,"RanLife denied: target map has no registered Field");
				return NET_OK;
			}
			if (scopedStart)
			{
				if (!RanLifeExactMapMatches(GLAgentServer::GetInstance(),request->dwTemplateCharID,targetField))
				{
					SendRanLifeGmText(*this,dwClient,"RanLife denied: exact target map is not loaded by Agent");
					return NET_OK; // Reject before writing any desired assignment.
				}
                if (scopedMode==1)
                {
                    // Ask the authoritative Field before persisting a hunt intent.
                    // The probe never allocates identities or changes SQL.
                    if (pAdmin->m_nChannel<0 || DWORD(pAdmin->m_nChannel)>=MAX_CHANNEL_NUMBER)
                    { SendRanLifeGmText(*this,dwClient,"Hunt denied: cannot verify the GM session"); return NET_OK; }
                    if (!RanLife::ValidHuntMap(request->dwTemplateCharID))
                    { SendRanLifeGmText(*this,dwClient,"Hunt denied: market map 22/0 cannot be used for hunting"); return NET_OK; }
                    SRANLIFE_GM_PENDING probe;
                    probe.dwOperationID=NextRanLifeGmOperation();
                    probe.dwAction=RanLifeGm::ACTION_HUNT_PREFLIGHT;
                    probe.dwClientID=dwClient; probe.dwCharID=pAdmin->m_dwCharID;
                    probe.dwOwnerUser=pAdmin->m_dwUserID; probe.dwOwnerField=pAdmin->m_dwCurFieldSvr;
                    probe.dwFieldServerID=targetField; probe.dwStartedTick=now;
                    probe.dwCount=request->dwCount; probe.dwMapID=request->dwTemplateCharID;
                    probe.dwRadius=request->dwRadius; probe.nChannel=pAdmin->m_nChannel;
                    if (!OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,dwClient,probe.ownerEndpoint) ||
                        OfflinePlayer::Transport::SharedAdapter().SuppressSend(m_pClientManager,dwClient))
                    { SendRanLifeGmText(*this,dwClient,"Hunt denied: cannot verify the GM session"); return NET_OK; }
                    GLMSG::SNET_GM_RANLIFE_A2F check;
                    check.dwAction=probe.dwAction; check.dwOperationID=probe.dwOperationID;
                    check.dwAdminGaeaID=dwGaeaID; check.dwTemplateCharID=probe.dwMapID;
                    check.dwCount=probe.dwCount; check.dwRadius=probe.dwRadius; check.dwFirstIdentity=0;
                    g_RanLifeGmPending[dwGaeaID]=probe;
                    g_RanLifeGmLastCommand[dwGaeaID]=now;
                    if (SendFieldSvr((int)targetField,&check,probe.nChannel)!=NET_OK)
                    {
                        g_RanLifeGmPending.erase(dwGaeaID);
                        SendRanLifeGmText(*this,dwClient,"Hunt denied: cannot contact the target Field; nothing saved");
                        return NET_OK;
                    }
                    SendRanLifeGmText(*this,dwClient,"Checking the selected map for live monsters; please wait");
                    return NET_OK;
                }
				firstIdentity=scopedMode==2 ? 20000 : 20025;
				COdbcManager* db=COdbcManager::GetInstance();
				const bool assigned=db && db->SetRanLifeDesiredRange(scopedMode,firstIdentity,request->dwCount,
					request->dwTemplateCharID,request->dwRadius,targetField,DWORD(pAdmin->m_nChannel));
				if (!assigned)
				{
					SendRanLifeGmText(*this,dwClient,
						"RanLife start rejected: check school availability, existing assignments and leases");
					return NET_OK;
				}
				// SQL is the authority for sparse school cohorts. Both restore
				// workers admit individuals with independent bounded random gaps;
				// never run the old synchronous whole-range login/load here.
				g_RanLifeDesiredAgents[this].attempted=false;
				g_RanLifeGmLastCommand[dwGaeaID]=now;
				SendRanLifeGmText(*this,dwClient,"SQL assignment saved; randomized admission queued; use /ranlife_status");
				return NET_OK;
			}
			else
			{
				char stopReason[RanLifeGm::DETAIL_BYTES]={0};
				if (!COdbcManager::GetInstance()->StopRanLifeDesiredStates(
					targetField,DWORD(pAdmin->m_nChannel),scopedMode,request->dwTemplateCharID,
					stopReason,sizeof(stopReason)))
				{
					SendRanLifeGmText(*this,dwClient,stopReason[0] ? stopReason :
						"RanLife stop rejected: SQL intent was not saved; runtime retained");
					return NET_OK;
				}
			}
		}

        RanLifeGm::EventPlanRequest eventPlan;
        const bool profiledEvent=request->dwAction==RanLifeGm::ACTION_EVENT_PLAN;
        if (profiledEvent) eventPlan.base.dwOperationID=NextRanLifeGmOperation();
        if (validControl)
        {
            g_RanLifeGmLastCommand[dwGaeaID]=now;
            char report[RanLifeGm::DETAIL_BYTES]={0};
            if (request->dwAction==RanLifeGm::ACTION_GUILD_CREATE)
            {
                const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(request->dwTemplateCharID);
                PGLCHARAG leader=record && record->IsReady() ?
                    GLAgentServer::GetInstance().GetCharID(record->identity.charId) : NULL;
                if (!leader || leader->m_dwUserID!=request->dwTemplateCharID ||
                    leader->m_dwCharID!=request->dwTemplateCharID || leader->m_nChannel!=pAdmin->m_nChannel)
                { SendRanLifeGmText(*this,dwClient,"Guild: selected AI leader is not ready in this channel"); return NET_OK; }
                targetField=leader->m_dwCurFieldSvr;
                if (targetField>=FIELDSERVER_MAX)
                { SendRanLifeGmText(*this,dwClient,"Guild: AI leader has no active Field"); return NET_OK; }
            }
            else
            {
                SNATIVEID map(request->dwTemplateCharID);
                targetField=GLAgentServer::GetInstance().GetFieldServer(map);
                if (targetField>=FIELDSERVER_MAX || !RanLifeExactMapMatches(GLAgentServer::GetInstance(),map.dwID,targetField))
                { SendRanLifeGmText(*this,dwClient,"Control: exact target map is not loaded"); return NET_OK; }
                if (request->dwAction==RanLifeGm::ACTION_PARTY)
                {
                    RanLifeGMPartyPlan(map.dwID,request->dwCount,request->dwRadius,targetField,pAdmin->m_nChannel,
                        report,sizeof(report));
                    SendRanLifeGmText(*this,dwClient,report);
                    return NET_OK;
                }
                if (request->dwAction==RanLifeGm::ACTION_EVENT_STATUS)
                {
                    RanLifeGMPartyStatus(map.dwID,targetField,pAdmin->m_nChannel,report,sizeof(report));
                    SendRanLifeGmText(*this,dwClient,report); report[0]=0;
                }
                const DWORD guildLeader=RanLifeGm::EventGuildLeader(request->dwRadius);
                if (profiledEvent && guildLeader && request->dwCount==16)
                {
                    if(pAdmin->m_dwCurFieldSvr!=targetField)
                    { SendRanLifeGmText(*this,dwClient,"event blocked: destination must be native and on the GM/current AI Field"); return NET_OK; }
                    OfflinePlayer::Transport::EndpointKey ownerEndpoint;
                    if(!OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,dwClient,ownerEndpoint) ||
                       OfflinePlayer::Transport::SharedAdapter().SuppressSend(m_pClientManager,dwClient))
                    { SendRanLifeGmText(*this,dwClient,"Guild auto stopped: owner connection cannot be verified"); return NET_OK; }
                    std::map<DWORD,RanLifeAutoGuildRequest>::iterator queued=g_RanLifeAutoGuild.find(guildLeader);
                    if(queued!=g_RanLifeAutoGuild.end())
                    {
                        const RanLifeAutoGuildRequest& q=queued->second;
                        if(q.admin==dwGaeaID && q.adminChar==pAdmin->m_dwCharID && q.client==dwClient &&
                           q.map==map.dwID && q.profile==request->dwRadius && q.channel==pAdmin->m_nChannel && q.endpoint.Same(ownerEndpoint))
                            SendRanLifeGmText(*this,dwClient,"Guild auto already queued: waiting for two parties");
                        else
                            SendRanLifeGmText(*this,dwClient,"Guild auto busy: this guild already has a queued request");
                        return NET_OK;
                    }
                    if(g_RanLifeAutoGuild.size()>=6)
                    { SendRanLifeGmText(*this,dwClient,"Guild auto busy: queue is full"); return NET_OK; }
                    bool waitable=false, blockedMember=false;
                    if(!RanLifeGMGuildPartiesReady(guildLeader,RanLifeGm::EventLevel(request->dwRadius),map.dwID,
                        targetField,pAdmin->m_nChannel,report,sizeof(report),&waitable,&blockedMember))
                    {
                        if(!waitable) { SendRanLifeGmText(*this,dwClient,report); return NET_OK; }
                        RanLifeAutoGuildRequest q;
                        q.leader=guildLeader; q.admin=dwGaeaID; q.adminUser=pAdmin->m_dwUserID;
                        q.adminChar=pAdmin->m_dwCharID; q.client=dwClient; q.field=targetField;
                        q.map=map.dwID; q.profile=request->dwRadius; q.started=now; q.nextTry=now+5000;
                        q.channel=pAdmin->m_nChannel; q.endpoint=ownerEndpoint; q.lastNotice=now;
                        StringCchCopyA(q.lastReport,sizeof(q.lastReport),report);
                        if(blockedMember) StringCchCopyA(q.lastNotified,sizeof(q.lastNotified),report);
                        g_RanLifeAutoGuild[guildLeader]=q;
                        if(blockedMember) SendRanLifeGmText(*this,dwClient,report);
                        SendRanLifeGmText(*this,dwClient,"Guild auto queued: preparing two parties; no need to submit again");
                        return NET_OK;
                    }
                }
                if (!RanLife::GMEventAgentPreflight(*this,m_RanLifeVirtualSessions,pAdmin,request->dwAction,
                    map.dwID,request->dwCount,request->dwRadius,report,sizeof(report),&firstIdentity,
                    profiledEvent ? eventPlan.generations : NULL,eventPlan.base.dwOperationID))
                { SendRanLifeGmText(*this,dwClient,report); return NET_OK; }
                if (report[0]) SendRanLifeGmText(*this,dwClient,report);
            }
        }

		GLMSG::SNET_GM_RANLIFE_A2F legacyFieldRequest;
		GLMSG::SNET_GM_RANLIFE_A2F& fieldRequest=profiledEvent ? eventPlan.base : legacyFieldRequest;
		fieldRequest.dwAction = request->dwAction;
		if (!profiledEvent) fieldRequest.dwOperationID = NextRanLifeGmOperation();
		fieldRequest.dwAdminGaeaID = dwGaeaID;
		fieldRequest.dwTemplateCharID = request->dwTemplateCharID;
		fieldRequest.dwCount = request->dwCount;
		fieldRequest.dwRadius = request->dwRadius;
		fieldRequest.dwFirstIdentity=firstIdentity;

        if (request->dwAction==RanLifeGm::ACTION_GUILD_CREATE)
        {
            char report[RanLifeGm::DETAIL_BYTES]={0};
            PGLCHARAG leader=GLAgentServer::GetInstance().GetCharID(request->dwTemplateCharID);
            if (!RanLifeGMGuild::Arm(*this,m_RanLifeVirtualSessions,leader,fieldRequest.dwOperationID,
                dwGaeaID,report,sizeof(report)))
            { SendRanLifeGmText(*this,dwClient,report); return NET_OK; }
        }

		SRANLIFE_GM_PENDING state;
		state.dwOperationID = fieldRequest.dwOperationID;
		state.dwAction = fieldRequest.dwAction;
		state.dwClientID = dwClient;
		state.dwCharID = pAdmin->m_dwCharID;
		state.dwFieldServerID = targetField;
		state.dwStartedTick = now;
		state.dwFirstIdentity=firstIdentity;
		state.dwCount=request->dwCount;
		state.dwMapID=request->dwTemplateCharID;
		state.nChannel=pAdmin->m_nChannel;
		for (int maskWord=0; maskWord<16; ++maskWord) state.dwNewlyCreatedMask[maskWord]=newlyCreated[maskWord];
		g_RanLifeGmPending[dwGaeaID] = state;
		g_RanLifeGmLastCommand[dwGaeaID] = now;

		const int commandSend=(validScoped || validControl) ? SendFieldSvr((int)targetField,&fieldRequest,pAdmin->m_nChannel) :
			SendFieldSvr((int)pAdmin->m_dwCurFieldSvr,&fieldRequest,pAdmin->m_nChannel);
		if (commandSend != NET_OK)
		{
			g_RanLifeGmPending.erase(dwGaeaID);
			if (profiledEvent) RanLife::GMEventAgentFinishPlan(m_RanLifeVirtualSessions,fieldRequest.dwOperationID,false);
			if (request->dwAction == GLMSG::RANLIFE_GM_START)
				RanLifeVirtualOfflinePopulation();
			else if (scopedStart) RanLifeVirtualOfflineMask(newlyCreated,false);
			SendRanLifeGmText(*this, dwClient,validControl ?
				"Control request was not acknowledged by Field; query control/guild status before retry" :
				"Field unavailable; saved mode intent will reconcile automatically");
			return NET_OK;
		}

		char feedback[CHAT_MSG_SIZE+1] = {0};
		if (request->dwAction == GLMSG::RANLIFE_GM_STATUS)
			_snprintf(feedback, CHAT_MSG_SIZE,
				"Agent sessions=%u online=%u ready=%u; Field status requested (op=%u)",
				m_RanLifeVirtualSessions.Count(),
				m_RanLifeVirtualSessions.OnlineCount(),
				m_RanLifeVirtualSessions.ReadyCount(), fieldRequest.dwOperationID);
		else
			_snprintf(feedback, CHAT_MSG_SIZE,
				"RanLife command accepted by Agent (op=%u); waiting for Field",
				fieldRequest.dwOperationID);
		feedback[CHAT_MSG_SIZE] = 0;
		SendRanLifeGmText(*this, dwClient, feedback);
		CConsoleMessage::GetInstance()->Write(
			"RanLife GM agent: user=%u char=%u op=%u action=%u field=%u channel=%d",
			pAdmin->m_dwUserID, pAdmin->m_dwCharID,
			fieldRequest.dwOperationID, fieldRequest.dwAction,
			targetField, pAdmin->m_nChannel);
		return NET_OK;
	}
	// Field sockets use completion keys in the mirrored range
	// (MaxClient + FieldID), not the reserved server-slot range.  Dispatch
	// RanLife server replies before the ordinary client relay switch.
	if (nmg->nType == NET_MSG_GM_RANLIFE_F2A ||
		nmg->nType == NET_MSG_RANLIFE_FIELD_READY ||
		nmg->nType == NET_MSG_RANLIFE_FIELD_STATE)
	{
		ServerMsgProcess(pMsg);
		return NET_OK;
	}
	
	// ผญน๖ฐฃ ล๋ฝล ธฝรม๖
	if ( (dwClient < NET_RESERVED_SLOT) && (dwClient >= 0) )
	{
		ServerMsgProcess( pMsg );
		return NET_OK;
	}

	switch (nmg->nType)
	{
	case NET_MSG_HEARTBEAT_CLIENT_ANS:
		{
			NET_HEARTBEAT_CLIENT_ANS* nmg2 = ( NET_HEARTBEAT_CLIENT_ANS* ) nmg;
			TCHAR* szEncKey = m_pClientManager->GetEncKey( pMsg->dwClient );
			if ( _tcslen( szEncKey ) > 0  )
			{				
				TCHAR szEncryptKey[ENCRYPT_KEY+1];
				memcpy( szEncryptKey, nmg2->szEnCrypt, sizeof(TCHAR) * ENCRYPT_KEY+1 );
				
				m_Tea.decrypt (szEncryptKey, ENCRYPT_KEY+1);
				if ( _tcscmp( szEncryptKey, szEncKey ) )
				{
					CConsoleMessage::GetInstance()->Write( _T("Error HeartBit Error %s, %s , UserID : %s, CloseClient( %d )"), 
															   szEncryptKey, szEncKey, m_pClientManager->GetUserID( pMsg->dwClient ), pMsg->dwClient );					
					break;
				}
			}

			m_pClientManager->SetEncKey( pMsg->dwClient, nmg2->szEnCrypt );
			m_pClientManager->SetHeartBeat( pMsg->dwClient );
		}
		break;

	// Client->Agent : ทฮฑืภฮ ฟไรป ตฅภฬลธภฯถง...		
	// Taiwan / Hongkong
	case NET_MSG_LOGIN_2 :					MsgLogIn( pMsg );					break;
	// China
	case CHINA_NET_MSG_LOGIN:				ChinaMsgLogin( pMsg );				break;
	//Userpanel
	case CHINA_NET_MSG_PIN:					MsgChangePin ( pMsg );			break;
	case CHINA_NET_MSG_PASS:					MsgChangePass ( pMsg );			break;
	case CHINA_NET_MSG_PASS2:					MsgChangePass2 ( pMsg );			break;
	case CHINA_NET_MSG_EMAIL:					MsgChangeEmail ( pMsg );			break;
	case CHINA_NET_MSG_TOPUP:					MsgTopUp ( pMsg );			break;
	case CHINA_NET_MSG_RESETPASS:				MsgResetPass ( pMsg ); break;
	case CHINA_NET_MSG_RESETPIN:				MsgResetPin ( pMsg ); break;
	case CHINA_NET_MSG_RESETPASS2:				MsgResetPass2 ( pMsg ); break;
	case CHINA_NET_MSG_GT2VP:					MsgGameTimeCVT ( pMsg );			break;
	case CHINA_NET_MSG_PP2VP:					MsgPremiumPointCVT ( pMsg );			break;
	// Thailand ทฮฑืภฮ ฟไรป 
	case THAI_NET_MSG_LOGIN :
        { // Legacy provider route has no PCID; do not permit a ban bypass.
            NET_LOGIN_FEEDBACK_DATA rejected;
            rejected.nResult=EM_LOGIN_FB_SUB_FAIL;
            SendClient(pMsg->dwClient,&rejected);
        }
        break;	
	case DAUM_NET_MSG_LOGIN :
        { // Legacy provider route has no PCID; do not permit a ban bypass.
            NET_LOGIN_FEEDBACK_DATA rejected;
            rejected.nResult=EM_LOGIN_FB_SUB_FAIL;
            SendClient(pMsg->dwClient,&rejected);
        }
        break;
	case TERRA_NET_MSG_LOGIN :
        { // Legacy provider route has no PCID; do not permit a ban bypass.
            NET_LOGIN_FEEDBACK_DATA rejected;
            rejected.nResult=EM_LOGIN_FB_SUB_FAIL;
            SendClient(pMsg->dwClient,&rejected);
        }
        break;
	case GSP_NET_MSG_LOGIN :
        { // Legacy provider route has no PCID; do not permit a ban bypass.
            NET_LOGIN_FEEDBACK_DATA rejected;
            rejected.nResult=EM_LOGIN_FB_SUB_FAIL;
            SendClient(pMsg->dwClient,&rejected);
        }
        break;
	case EXCITE_NET_MSG_LOGIN :
        { // Legacy provider route has no PCID; do not permit a ban bypass.
            NET_LOGIN_FEEDBACK_DATA rejected;
            rejected.nResult=EM_LOGIN_FB_SUB_FAIL;
            SendClient(pMsg->dwClient,&rejected);
        }
        break;
	// ภฯบป ผญบ๑ฝบป็ ภฬภ(Gonzo)ฟก ต๛ธฅ ร฿ฐก
	case JAPAN_NET_MSG_LOGIN :
        { // Legacy provider route has no PCID; do not permit a ban bypass.
            NET_LOGIN_FEEDBACK_DATA rejected;
            rejected.nResult=EM_LOGIN_FB_SUB_FAIL;
            SendClient(pMsg->dwClient,&rejected);
        }
        break;
	case GS_NET_MSG_LOGIN :
        { // Legacy provider route has no PCID; do not permit a ban bypass.
            NET_LOGIN_FEEDBACK_DATA rejected;
            rejected.nResult=EM_LOGIN_FB_SUB_FAIL;
            SendClient(pMsg->dwClient,&rejected);
        }
        break;

	// Daum 2ย๗ ฦะฝบฟ๖ตๅ รผลฉ
	case DAUM_NET_MSG_PASSCHECK:			DaumMsgPassCheck( pMsg );			break;	
	// ธปทนภฬม๖พฦ 2ย๗ ฦะฝบฟ๖ตๅ รผลฉ
	case TERRA_NET_MSG_PASSCHECK:			TerraMsgPassCheck( pMsg );			break;

	// ภฯบป 2ย๗ ฦะฝบฟ๖ร๗ รผลฉ
	case EXCITE_NET_MSG_PASSCHECK:			ExciteMsgPassCheck( pMsg );			break;

	// Client->Agent : ป๕ทฮฟ๎ ฤณธฏลอ ปผบ
	case NET_MSG_CHA_NEW :					MsgCreateCharacter( pMsg );			break;
	case NET_MSG_REQ_RAND_KEY:				MsgSndRandomNumber( dwClient );		break;
	// Client->Agent : ป็ฟ๋ภฺ (ต๐ฝบวรทนภฬฟ๋)  ฤณธฏลอ ฑโรสมคบธ ฟไรป
	case NET_MSG_REQ_CHA_BAINFO :			MsgSndChaBasicBAInfo (pMsg);		break;
	// Client->Agent : ฦฏมคฤณธฏภว ฑโรสมคบธ ฟไรป (ทฮบ๑ ต๐ฝบวรทนภฬฟ๋)
	case NET_MSG_REQ_CHA_BINFO : 			MsgSndChaBasicInfo(pMsg);			break;
	// Client->Agent : ฤณธฏลอ ป่มฆ
	case NET_MSG_CHA_DEL :					MsgSndChaDelInfo( pMsg );			break;

	/* 2nd password verification */
	case NET_MSG_ACCT_VERIFY :				MsgVerifyAccount( pMsg );			break;

	case DAUM_NET_MSG_CHA_DEL :				DaumMsgSndChaDelInfo(pMsg);			break;
	case TERRA_NET_MSG_CHA_DEL :			TerraMsgSndChaDelInfo(pMsg);		break;
	case EXCITE_NET_MSG_CHA_DEL :			ExciteMsgSndChaDelInfo(pMsg);		break;
	case GSP_NET_MSG_CHA_DEL:				GspMsgSndChaDelInfo( pMsg );		break;
	case JAPAN_NET_MSG_CHA_DEL:				JapanMsgSndChaDelInfo(pMsg);		break;
	case GS_NET_MSG_CHA_DEL:				GsMsgSndChaDelInfo(pMsg);			break;

	// Client->Agent : ฤณธฏลอ ผฑลรศฤ มถภฮ
	case NET_MSG_LOBBY_GAME_JOIN : 			MsgGameJoin(pMsg);					break;
	// DB ฝบทนตๅ->ฟกภฬมฏฦฎผญน๖ : DBฟกผญ ภะพ๎ม๘ มคบธทฮ ฤษธฏลอ มขผำ ฝรตต.
	case NET_MSG_AGENT_REQ_JOIN:			MsgAgentReqJoin(pMsg);				break;
	// Field->Agent : ฤณธฏลอฐก มถภฮว฿ภฝ 
	case MET_MSG_GAME_JOIN_FIELDSVR_FB :	MsgLobbyCharJoinField(pMsg);		break;		
	// Apex Data ธผผม๖	// Apex ภ๛ฟ๋
	case NET_MSG_APEX_DATA:					MsgApexData(pMsg);					break;
	// Apex ภ๛ฟ๋( ศซฤแ )
	case NET_MSG_APEX_RETURN:				MsgApexReturn(pMsg);				break;
	
	// GameGuard ภฮม๕ฟ๋ ธผผม๖
	case NET_MSG_GAMEGUARD_ANSWER:			MsgGameGuardAnswer(pMsg);			break;
	// GameGuard ภฮม๕ฟ๋ ธผผม๖ #1
	case NET_MSG_GAMEGUARD_ANSWER_1:		MsgGameGuardAnswerFirst( pMsg );	break;
	// GameGuard ภฮม๕ฟ๋ ธผผม๖ #2
	case NET_MSG_GAMEGUARD_ANSWER_2:		MsgGameGuardAnswerSecond( pMsg );	break;
	// วสตๅผญน๖ฟอ ลฌถ๓ภฬพ๐ฦฎฟกผญ นภบ ร฿ภ๛ ทฮฑืธฆ ย๏ดยดู.
	case NET_MSG_LOG_UPDATE_TRACING_CHARACTER: MsgTracingLogPrint( pMsg );		break;

	/*register page, Juver, 2017/11/18 */
	case NET_MSG_REGISTER_INIT:				RegisterInit( pMsg );				break;
	case NET_MSG_REGISTER_ACTION:			RegisterAction( pMsg );				break;

	case NET_MSG_GCTRL_ACTSTATE:
	case NET_MSG_CHAT:
	case NET_MSG_GCTRL_REQ_REBIRTH:
	case NET_MSG_GCTRL_REQ_RECALL_AG:
	case NET_MSG_REQ_MUST_LEAVE_MAP_AG:
	case NET_MSG_GCTRL_REQ_TELEPORT_AG:
	case NET_MSG_GCTRL_REGEN_GATE_FB:
	case NET_MSG_GCTRL_CREATE_INSTANT_MAP_FB:
	case NET_MSG_GCTRL_REQ_GATEOUT_FB:
	case NET_MSG_GCTRL_REQ_REBIRTH_FB:
	case NET_MSG_GCTRL_REQ_SERVER_CLUB_BATTLE_REMAIN_AG:
	case NET_MSG_GCTRL_REQ_SERVER_CLUB_DEATHMATCH_REMAIN_AG:
	
	case NET_MSG_GCTRL_PARTY_LURE:
	case NET_MSG_GCTRL_PARTY_LURE_TAR_ANS:
	case NET_MSG_GCTRL_PARTY_SECEDE:
	case NET_MSG_GCTRL_PARTY_AUTHORITY:
	case NET_MSG_GCTRL_PARTY_DISSOLVE:
	/*PartySearch - Added By Bubu*/
	case NET_MSG_GCTRL_PARTY_SEARCH_LURE:
	case NET_MSG_GCTRL_PARTY_SEARCH_LURE_TAR_ANS:

	case NET_MSG_GCTRL_CONFRONT:
	case NET_MSG_GCTRL_CONFRONT_ANS:
	case NET_MSG_GCTRL_CONFRONT_END2_AGT:
	case NET_MSG_GCTRL_CONFRONT_FB:
	
	case NET_MSG_GCTRL_CLUB_NEW_2AGT:
	case NET_MSG_GCTRL_CLUB_NEW_DB2AGT:
	case NET_MSG_GCTRL_CLUB_RANK_2AGT:
	case NET_MSG_GCTRL_CLUB_MEMBER_DB2DEL:
	case NET_MSG_CHARPOS_FROMDB2AGT:

	case NET_MSG_GCTRL_CLUB_DISSOLUTION:
	case NET_MSG_GCTRL_CLUB_MEMBER_REQ_2AGT:
	case NET_MSG_GCTRL_CLUB_MEMBER_DEL:
	case NET_MSG_GCTRL_CLUB_MEMBER_SECEDE:
	case NET_MSG_GCTRL_CLUB_AUTHORITY_REQ:
	case NET_MSG_GCTRL_CLUB_AUTHORITY_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_MARK_INFO:
	case NET_MSG_GCTRL_CLUB_MARK_CHANGE:

	case NET_MSG_GCTRL_CLUB_COMMISSION:
	case NET_MSG_GCTRL_CLUB_NOTICE_REQ:
	case NET_MSG_GCTRL_CLUB_SUBMASTER:

	case NET_MSG_REQ_FRIENDLIST:
	case NET_MSG_REQ_FRIENDADD:
	case NET_MSG_REQ_FRIENDADD_ANS:
	case NET_MSG_REQ_FRIENDDEL:
	case NET_MSG_REQ_FRIENDBLOCK:

	case NET_MSG_GCTRL_2_FRIEND_REQ:

	case NET_MSG_SERVER_CTRL_WEATHER:
	case NET_MSG_SERVER_CTRL_WEATHER2:
	case NET_MSG_SERVER_CTRL_GENITEMHOLD:
	case NET_MSG_SERVER_CTRL_TIME:
	case NET_MSG_SERVER_CTRL_MONTH:


	/////////////////////////////////////////
	// ภฬบฅฦฎ ฐทร 
	case NET_MSG_GM_EVENT_ITEM_GEN:
	case NET_MSG_GM_EVENT_ITEM_GEN_END:

	case NET_MSG_GM_EVENT_MONEY_GEN:
	case NET_MSG_GM_EVENT_MONEY_GEN_END:

	case NET_MSG_GM_EVENT_EXP:				
	case NET_MSG_GM_EVENT_EXP_END:		

	case NET_MSG_GM_EVENT_EX:
	case NET_MSG_GM_EVENT_EX_END:

	case NET_MSG_GM_LIMIT_EVENT_BEGIN:
	case NET_MSG_GM_LIMIT_EVENT_END:
	case NET_MSG_GM_LIMIT_EVENT_RESTART:
	case NET_MSG_GM_LIMIT_EVENT_TIME_REQ:

	case NET_MSG_CYBERCAFECLASS_UPDATE:

	case NET_MSG_GM_VIEWWORKEVENT:

	/////////////////////////////////////////
	case NET_MSG_GM_BIGHEAD:
	case NET_MSG_GM_BIGHAND:
	case NET_MSG_GM_MOVE2GATE:
	case NET_MSG_GM_MOVE2MAPPOS:
	case NET_MSG_GM_SHOWMETHEMONEY:
	case NET_MSG_GM_SET_PRIVATE_MARKET:		/*private market set, Juver, 2018/01/02 */
	case NET_MSG_GM_SET_MEGAPHONE:			/*megaphone set, Juver, 2018/01/02 */

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	//case NET_MSG_GM_FREEPK:
	/////////////////////////////////////////////////////////////////////////////

	case NET_MSG_GM_VIEWALLPLAYER:
	case NET_MSG_GM_GENCHAR:
	case NET_MSG_GM_MOVE2CHAR:
	case NET_MSG_GM_MOB_GEN:
	case NET_MSG_GM_MOB_GEN_EX:
	case NET_MSG_GM_MOB_DEL_EX:
	case NET_MSG_GM_MOB_DEL:
	case NET_MSG_GM_MOB_LEVEL:
	case NET_MSG_GM_MOB_LEVEL_CLEAR:
	case NET_MSG_GM_WHERE_NPC:
	case NET_MSG_GM_PRINT_CROWLIST:

	case NET_MSG_GM_GETWHISPERMSG:
	case NET_MSG_GCTRL_REQ_TAXI:

	case NET_MSG_GM_CHAT_BLOCK_UACCOUNT:
	case NET_MSG_GM_CHAT_BLOCK_CHARNAME:
	case NET_MSG_GM_CHAT_BLOCK_CHARID:
	case NET_MSG_GM_CHAR_INFO_4NAME:
	case NET_MSG_GM_CHAR_INFO_4CHARID:

	case NET_MSG_USER_CHAR_INFO_4NAME:

	case NET_MSG_BLOCK_DETECTED:
	case NET_MSG_GM_KICK_USER:

	case NET_MSG_CHAT_LOUDSPEAKER_AGT:
	case NET_MSG_GCTRL_INVEN_RENAME_AGTBRD:
	case NET_MSG_SMS_PHONE_NUMBER_AGTBRD:

	case NET_MSG_GCTRL_CLUB_ALLIANCE_REQ:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_DEL_REQ:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_SEC_REQ:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_DIS_REQ:

	case NET_MSG_GCTRL_CLUB_BATTLE_REQ:
	case NET_MSG_GCTRL_CLUB_BATTLE_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_BATTLE_ARMISTICE_REQ:
	case NET_MSG_GCTRL_CLUB_BATTLE_ARMISTICE_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_BATTLE_SUBMISSION_REQ:

	case NET_MSG_GCTRL_ALLIANCE_BATTLE_REQ:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_REQ_ANS:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_ARMISTICE_REQ:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_ARMISTICE_REQ_ANS:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_SUBMISSION_REQ:

	case NET_MSG_GCTRL_UPDATE_STARTCALL:

	case NET_MSG_SMS_SEND:
	case NET_MSG_SMS_SEND_FROM_DB:

	case NET_MSG_GM_WARNING_MSG:
	case NET_MSG_GCTRL_PUTON_CHANGE_AG:


	case NET_MSG_REQ_FRIEND_CLUB_OPEN:

	case NET_MSG_MARKET_CHECKTIME:
		/*get process command, Juver, 2017/06/08 */
	case NET_MSG_GM_CHAR_GETPROC:
	case NET_MSG_GM_CHAR_GETPROC_UPDATE:
	case NET_MSG_GM_CHAR_GETPROC_UPDATE_COMPLETE:

	case NET_QBOX_OPTION_REQ_AG:
	case NET_MSG_REQ_ATTENDLIST:
	case NET_MSG_REQ_ATTENDANCE:
	/*PartySearch - Added By Bubu*/
	case NET_MSG_GCTRL_GET_PARTYLIST:

		/*game stats, Juver, 2017/06/21 */
	case NET_MSG_GCTRL_PING_PACKET:
	
		/*event map move, Juver, 2017/08/25 */
	case NET_MSG_GM_MOVE2_MAPPOS:

	case NET_MSG_DROPCHAR_TOAGENT:
		//fastrevive fix
	case NET_MSG_GCTRL_DEATHTIMER_AG:

		/*pvp tyranny, Juver, 2017/08/25 */
	case NET_MSG_GCTRL_TYRANNY_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_TYRANNY_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_TYRANNY_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_TYRANNY_C2A_TOWER_INFO_REQ:

	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_INFO_REQ:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_ENTER_REQ:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_REJOIN_REQ:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_INFO_REQ:
		/*ufdev emperium 22-07-69*/
	case NET_MSG_GCTRL_EMPERIUM_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_EMPERIUM_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_EMPERIUM_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_EMPERIUM_C2A_EMPERIUM_INFO_REQ:

		/*school wars, Juver, 2018/01/19 */
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_SCORE_INFO_REQ:

		/*pvp capture the flag, Juver, 2018/01/27 */
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_SCORE_INFO_REQ:
	case NET_MSG_SPEEDHACK_DETECTED:
	case NET_MSG_GCTRL_PVP_CONTROL:
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING:
	/////////////////////////////////////////////////////////////////////////////
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	case NET_MSG_GCTRL_FREE_PK_C2A_PARTICIPATE_REQ:

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CharView
	case NET_MSG_GCTRL_REQ_CHAR_VIEW:
	/////////////////////////////////////////////////////////////////////////////
		{
			//	Note : ธธพเ (dwMAX_CLIENT) บธดู ลซ ID ถ๓ธ้ วสตๅ ผญน๖ฟกผญ ตตย๘วฯฟดภฝ.
			//		ภฬ IDธฆ ลฌถ๓ภฬพ๐ฦฎ IDทฮ บฏศฏ.
			DWORD dwAgentClient = dwClient;
			DWORD dwMAX_CLIENT = (DWORD) m_pClientManager->GetMaxClient();
			if ( dwMAX_CLIENT <= dwAgentClient )	dwAgentClient -= dwMAX_CLIENT;

			GLAgentServer::GetInstance().MsgProcess ( nmg, dwAgentClient, dwGaeaID );
		}
		break;


	case NET_MSG_GM_WHERE_PC_MAP:			MsgGmwherePcMap ( nmg, dwClient, dwGaeaID );	break;
	case NET_MSG_SERVER_PLAYERKILLING_MODE:	MsgGmPkMode ( nmg, dwClient, dwGaeaID );		break;

	case NET_MSG_VIETNAM_TIME_RESET:		MsgVietTimeReset( nmg, dwClient, dwGaeaID );  break; //vietnamtest%%% && vietnamtest2

	
	case NET_MSG_GCTRL_FIELDSVR_OUT_FB:
		{
			DWORD dwAgentClient = dwClient - m_pClientManager->GetMaxClient();
			MsgFieldSvrOutFb ( nmg, dwAgentClient, dwGaeaID );
		}
		break;

	case NET_MSG_GCTRL_REBIRTH_OUT_FB:
		{
			DWORD dwAgentClient = dwClient - m_pClientManager->GetMaxClient();
			MsgReBirthOutFb ( nmg, dwAgentClient, dwGaeaID );
		}
		break;

	case NET_MSG_GCTRL_REQ_RECALL_FB:
		{
			DWORD dwAgentClient = dwClient - m_pClientManager->GetMaxClient();
			MsgReCallFb ( nmg, dwAgentClient, dwGaeaID );
		}
		break;
	case NET_MSG_GCTRL_REQ_TELEPORT_FB:
		{
			DWORD dwAgentClient = dwClient - m_pClientManager->GetMaxClient();
			MsgTeleportFb ( nmg, dwAgentClient, dwGaeaID );
		}
		break;
	case NET_MSG_GCTRL_INVEN_PREMIUMSET_FB:
		{
			DWORD dwAgentClient = dwClient - m_pClientManager->GetMaxClient();
			MsgPremiumSetFb ( nmg, dwAgentClient, dwGaeaID );
		}
		break;

	default:
		{
			/*ufdev anti wpe 15-06-69*/
			if ( !nmg )
				break;
			if ( nmg->dwSize > NET_DATA_BUFSIZE || nmg->dwSize < sizeof(NET_MSG_GENERIC) )
				break;

			if (pMsg->dwClient >= (DWORD) m_nMaxClient)
			{
				DWORD dwAgentClient = pMsg->dwClient - m_pClientManager->GetMaxClient();
				if ( dwAgentClient < NET_RESERVED_SLOT )
					break;
				if ( !m_pClientManager->IsOnline( dwAgentClient ) )
					break;
				m_pClientManager->Send( dwAgentClient, (LPVOID) pMsg->Buffer );
			}
			else
			{
				if ( pMsg->dwClient < NET_RESERVED_SLOT || pMsg->dwClient >= (DWORD) m_nMaxClient )
					break;
				if ( !m_pClientManager->IsFieldOnline( pMsg->dwClient ) )
					break;
				m_pClientManager->Send( pMsg->dwClient + m_pClientManager->GetMaxClient(), (LPVOID) pMsg->Buffer );
			}
		}
		break;
	}
	return 0;
}

void CAgentServer::ServerMsgProcess(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

	DWORD dwClient = pMsg->dwClient;
	NET_MSG_GENERIC *nmg = (NET_MSG_GENERIC *) pMsg->Buffer;
	
	if (nmg == NULL) return;

	//if (dwClient == m_dwSession)
	//{
	//	SessionMsgProcess( pMsg );
	//}
	//else
	//{	
	//	OtherMsgProcess( pMsg );
	//}

	switch ( dwClient )
	{
	case NET_RESERVED_SESSION:
		SessionMsgProcess( pMsg );
		break;	
	default :
		OtherMsgProcess( pMsg );
		break;
	}
}

void CAgentServer::OtherMsgProcess(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;
	
	DWORD dwClient = pMsg->dwClient;
	NET_MSG_GENERIC *nmg = (NET_MSG_GENERIC *) pMsg->Buffer;

	if (nmg == NULL) return;
	if(nmg->nType==NET_MSG_RANLIFE_FIELD_STATE)
	{
		const bool reserved=dwClient<NET_RESERVED_SLOT && m_pClientManager->IsOnline(dwClient) &&
			m_pClientManager->GetSlotType(dwClient)==NET_SLOT_FLDSVR;
		const bool mirrored=dwClient>=(DWORD)m_nMaxClient && m_pClientManager->IsFieldOnline(dwClient);
		if(pMsg->bLocalOrigin || nmg->dwSize!=sizeof(SRANLIFE_FIELD_STATE) || (!reserved && !mirrored))return;
		const SRANLIFE_FIELD_STATE* update=(const SRANLIFE_FIELD_STATE*)nmg;
		if(update->dwVersion!=SRANLIFE_FIELD_STATE::VERSION || update->dwUserNum<20050 ||
			update->dwUserNum>20499 || update->dwCharNum!=update->dwUserNum || !update->dwGeneration ||
			update->dwLevel<1 || update->dwLevel>RanLifeGm::EVENT_MAX_LEVEL || update->dwFlags>SRANLIFE_FIELD_STATE::POTION_VISIT ||
			!RanLifeSourceSlotMatches(dwClient,DWORD(m_nMaxClient),update->dwFieldServerID,update->dwChannel))return;
		const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(update->dwUserNum);
		PGLCHARAG actor=GLAgentServer::GetInstance().GetCharID(update->dwCharNum);
		if(!record || !record->IsReady() || record->key.generation!=update->dwGeneration ||
			record->identity.userId!=update->dwUserNum || record->identity.charId!=update->dwCharNum ||
			record->binding.fieldServerId!=update->dwFieldServerID || record->binding.fieldAgentSlot!=update->dwFieldSlot ||
			!actor || actor->m_dwUserID!=update->dwUserNum || actor->m_dwCharID!=update->dwCharNum ||
			actor->m_dwClientID!=record->binding.agentClientSlot || actor->m_dwGaeaID!=record->binding.agentGaeaId ||
			actor->m_dwCurFieldSvr!=update->dwFieldServerID || actor->m_nChannel!=int(update->dwChannel) ||
			GLAgentServer::GetInstance().GetChar(actor->m_dwGaeaID)!=actor ||
			GLAgentServer::GetInstance().GetFieldServer(SNATIVEID(update->dwMapID))!=update->dwFieldServerID ||
			!(RanLife::HunterFieldStateMapAllowed(update->dwMapID,update->dwDesiredMapID,update->dwFlags,actor->m_wSchool) ||
              (!update->dwFlags && RanLife::GMEventAgentMapMatches(m_RanLifeVirtualSessions,update->dwUserNum,update->dwMapID))))return;
		const RanLife::AdmissionRevision revision=RanLife::AdmissionRevision(update->dwRevisionLow) |
			(RanLife::AdmissionRevision(update->dwRevisionHigh)<<32);
		SRANLIFE_DBDESIRED desired;COdbcManager* db=COdbcManager::GetInstance();
		if(!revision || !db || db->GetRanLifeDesiredState(update->dwUserNum,desired)!=DB_OK ||
			!desired.bActive || desired.dwMode!=1 || desired.dwUserNum!=update->dwUserNum ||
			desired.dwCharNum!=update->dwCharNum ||
			desired.dwMapID!=update->dwDesiredMapID || desired.dwFieldServerID!=update->dwFieldServerID ||
			desired.dwChannel!=update->dwChannel || desired.llRevision<=0 ||
			RanLife::AdmissionRevision(desired.llRevision)!=revision ||
            (!update->dwFlags && update->dwMapID!=update->dwDesiredMapID &&
             !RanLife::GMEventAgentDesiredMatches(m_RanLifeVirtualSessions,update->dwUserNum,
                 desired.dwMapID,desired.dwRadius,desired.llRevision)))return;
		const DWORD now=GetTickCount();
		if(update->dwFlags)
			g_RanLifeHunterAway[update->dwUserNum].Observe(update->dwGeneration,update->dwMapID,
				update->dwDesiredMapID,revision,now);
		else g_RanLifeHunterAway.erase(update->dwUserNum);
		actor->m_wLevel=WORD(update->dwLevel);
		SNATIVEID map(update->dwMapID);actor->SetCurrentField(update->dwFieldServerID,map);
		RanLife::RestoreProof& proof=g_RanLifeDesiredAgents[this].proof[update->dwUserNum-20000];
		if(proof.generation!=record->key.generation)proof.Reset(record->key.generation,now);
		proof.Accept(update->dwGeneration,now);
		return;
	}
	if (nmg->nType == NET_MSG_GM_RANLIFE_F2A)
	{
		const bool reservedFieldSource = dwClient < NET_RESERVED_SLOT &&
			m_pClientManager->IsOnline(dwClient) &&
			m_pClientManager->GetSlotType(dwClient) == NET_SLOT_FLDSVR;
		const bool mirroredFieldSource = dwClient >= (DWORD)m_nMaxClient &&
			m_pClientManager->IsFieldOnline(dwClient);
		const bool fieldSource = reservedFieldSource || mirroredFieldSource;
		const bool detailReply=nmg->dwSize==sizeof(RanLifeGm::Reply);
		const bool guildReply=nmg->dwSize==sizeof(RanLifeGMGuild::GuildValidated);
		if (pMsg->bLocalOrigin ||
			(nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_F2A) && !detailReply && !guildReply) || !fieldSource)
		{
			CConsoleMessage::GetInstance()->Write(
				"RanLife GM feedback rejected: slot=%u local=%u size=%u expected=%u field=%u",
				dwClient, pMsg->bLocalOrigin ? 1 : 0, nmg->dwSize,
				(DWORD)sizeof(GLMSG::SNET_GM_RANLIFE_F2A), fieldSource ? 1 : 0);
			return;
		}

		GLMSG::SNET_GM_RANLIFE_F2A* feedback =
			(GLMSG::SNET_GM_RANLIFE_F2A*)nmg;
		if ((detailReply && (!RanLifeGm::IsControl(feedback->dwAction) ||
			!memchr(((RanLifeGm::Reply*)nmg)->detail,0,RanLifeGm::DETAIL_BYTES))) ||
			(guildReply && feedback->dwAction!=RanLifeGm::ACTION_GUILD_CREATE) ||
			(feedback->dwAction==RanLifeGm::ACTION_GUILD_CREATE && !guildReply) ||
			(RanLifeGm::IsEvent(feedback->dwAction) && !detailReply)) return;
		RANLIFE_GM_PENDING_MAP::iterator found =
			g_RanLifeGmPending.find(feedback->dwAdminGaeaID);
		if (found == g_RanLifeGmPending.end() ||
			found->second.dwOperationID != feedback->dwOperationID ||
			found->second.dwAction != feedback->dwAction ||
			found->second.dwFieldServerID != feedback->dwFieldServerID)
		{
			CConsoleMessage::GetInstance()->Write(
				"RanLife GM feedback ignored: admin=%u op=%u action=%u field=%u",
				feedback->dwAdminGaeaID, feedback->dwOperationID,
				feedback->dwAction, feedback->dwFieldServerID);
			return;
		}

		const SRANLIFE_GM_PENDING state = found->second;
		if (!RanLifeSourceSlotMatches(dwClient,DWORD(m_nMaxClient),
			state.dwFieldServerID,DWORD(state.nChannel))) return;
		const DWORD scopedMode=RanLifeScopedMode(feedback->dwAction);
		const bool scopedStart=RanLifeScopedStart(feedback->dwAction);
		const bool scopedStop=RanLifeScopedStop(feedback->dwAction);
		bool validMask=true;
		for (DWORD ordinal=0; ordinal<512; ++ordinal)
		{
			if (!(feedback->dwScopedMask[ordinal/32] & (DWORD(1)<<(ordinal%32)))) continue;
			const DWORD user=20000+ordinal;
			const bool selected=scopedStart ? user>=state.dwFirstIdentity && user-state.dwFirstIdentity<state.dwCount :
				(scopedStop && (scopedMode==1 ? user>=20050 && user<=20499 :
				 (scopedMode==2 ? user>=20000 && user<=20024 : user>=20025 && user<=20049)));
			if (!selected) { validMask=false; break; }
			const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(user);
			PGLCHARAG scopedActor=record ? GLAgentServer::GetInstance().GetCharID(record->identity.charId) : NULL;
			if (scopedActor && scopedActor->m_nChannel!=state.nChannel) { validMask=false; break; }
			if (record && record->IsReady() && record->binding.fieldServerId!=state.dwFieldServerID)
			{ validMask=false; break; }
		}
		if (!validMask)
		{
			CConsoleMessage::GetInstance()->Write("RanLife GM feedback rejected: invalid scoped identity mask op=%u",feedback->dwOperationID);
			return; // Unknown result: retain sessions until an authoritative retry/status.
		}
        if (feedback->dwAction==RanLifeGm::ACTION_HUNT_PREFLIGHT)
        {
            // Consume the correlated reply once. Timeout, a changed GM session,
            // or any invalid proof can never write a hunt assignment.
            g_RanLifeGmPending.erase(found);
            if (detailReply || guildReply || DWORD(GetTickCount()-state.dwStartedTick)>=30000U ||
                feedback->dwRequested!=state.dwCount || (feedback->bSuccess!=FALSE && feedback->bSuccess!=TRUE)) return;
            PGLCHARAG owner=GLAgentServer::GetInstance().GetChar(feedback->dwAdminGaeaID);
            OfflinePlayer::Transport::EndpointKey endpoint;
            if (!owner || !m_pClientManager->IsOnline(state.dwClientID) ||
                m_pClientManager->GetGaeaID(state.dwClientID)!=feedback->dwAdminGaeaID ||
                owner->m_dwClientID!=state.dwClientID || owner->m_dwCharID!=state.dwCharID ||
                owner->m_dwUserID!=state.dwOwnerUser || owner->m_dwCurFieldSvr!=state.dwOwnerField ||
                owner->m_nChannel!=state.nChannel || UserPrivilegeRank(owner->m_dwUserLvl)<USER_MASTER ||
                !OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,state.dwClientID,endpoint) ||
                !endpoint.Same(state.ownerEndpoint) ||
                OfflinePlayer::Transport::SharedAdapter().SuppressSend(m_pClientManager,state.dwClientID)) return;
            if (!feedback->bSuccess || !RanLife::ValidHuntMap(state.dwMapID) ||
                !RanLifeExactMapMatches(GLAgentServer::GetInstance(),state.dwMapID,state.dwFieldServerID))
            {
                SendRanLifeGmText(*this,state.dwClientID,"Hunt denied: selected map has no usable live monsters or Field; nothing saved");
                return;
            }
            char reason[RanLifeGm::DETAIL_BYTES]={0};
            COdbcManager* db=COdbcManager::GetInstance();
            if (!db || !db->SetRanLifeDesiredHunt(state.dwCount,state.dwMapID,state.dwRadius,
                state.dwFieldServerID,DWORD(state.nChannel),reason,sizeof(reason)))
            {
                SendRanLifeGmText(*this,state.dwClientID,reason[0] ? reason : "Hunt denied: assignment not saved");
                return;
            }
            g_RanLifeDesiredAgents[this].attempted=false;
            SendRanLifeGmText(*this,state.dwClientID,"SQL assignment saved; randomized admission queued; use /ranlife_status");
            return;
        }
		if (guildReply)
		{
			RanLifeGMGuild::ReceiveValidated(*this,m_RanLifeVirtualSessions,*(RanLifeGMGuild::GuildValidated*)nmg);
			return;
		}
		g_RanLifeGmPending.erase(found);
		if (feedback->dwAction==RanLifeGm::ACTION_EVENT_PLAN)
			RanLife::GMEventAgentFinishPlan(m_RanLifeVirtualSessions,feedback->dwOperationID,feedback->bSuccess!=FALSE);
		if (scopedStart)
		{
			DWORD rejectedNew[16]={0};
			for (DWORD word=0; word<16; ++word)
				rejectedNew[word]=state.dwNewlyCreatedMask[word] & ~feedback->dwScopedMask[word];
			RanLifeVirtualOfflineMask(rejectedNew,false);
		}
		else if (scopedStop) RanLifeVirtualOfflineMask(feedback->dwScopedMask,false);
		else if (feedback->dwAction == GLMSG::RANLIFE_GM_START &&
			!feedback->bSuccess && feedback->dwLoaded == 0)
			RanLifeVirtualOfflinePopulation();
		else if (feedback->dwAction == GLMSG::RANLIFE_GM_STOP && feedback->bSuccess)
			RanLifeVirtualOfflinePopulation();

		PGLCHARAG pAdmin = GLAgentServer::GetInstance().GetChar(
			feedback->dwAdminGaeaID);
		const bool adminConnected = pAdmin && pAdmin->m_dwCharID == state.dwCharID &&
			pAdmin->m_dwClientID == state.dwClientID;
		if (adminConnected)
		{
			char text[CHAT_MSG_SIZE+1] = {0};
			_snprintf(text, CHAT_MSG_SIZE,
				"Field result=%s registry=%u loaded=%u registered=%u running=%u",
				feedback->bSuccess ? "ok" : "incomplete", feedback->dwRegistry,
				feedback->dwLoaded, feedback->dwRegistered, feedback->dwRunning);
			text[CHAT_MSG_SIZE] = 0;
			if (detailReply && ((RanLifeGm::Reply*)nmg)->detail[0])
				SendRanLifeGmText(*this,state.dwClientID,((RanLifeGm::Reply*)nmg)->detail);
			else SendRanLifeGmText(*this, state.dwClientID, text);
			if (scopedStart || scopedStop)
			{
				DWORD scopedCount=0;
				for (DWORD ordinal=0; ordinal<500; ++ordinal)
					if (feedback->dwScopedMask[ordinal/32] & (DWORD(1)<<(ordinal%32))) ++scopedCount;
				const char* modeName=scopedMode==1 ? "hunt" : (scopedMode==2 ? "shop" : "afk");
				char scopedText[CHAT_MSG_SIZE+1]={0};
				if (scopedStart)
					_snprintf(scopedText,CHAT_MSG_SIZE,"Mode=%s map=%u/%u accepted=%u requested=%u",
						modeName,state.dwMapID & 65535U,state.dwMapID >> 16,scopedCount,state.dwCount);
				else
					_snprintf(scopedText,CHAT_MSG_SIZE,"Mode=%s map=%u/%u unloaded=%u",
						modeName,state.dwMapID & 65535U,state.dwMapID >> 16,scopedCount);
				scopedText[CHAT_MSG_SIZE]=0;
				SendRanLifeGmText(*this,state.dwClientID,scopedText);
				SendRanLifeGmText(*this,state.dwClientID,
					feedback->bSuccess ? "Scoped command completed; other AI groups retained" :
					"Scoped command incomplete; accepted identities retained, unrelated groups unchanged");
			}

			if (feedback->dwAction == GLMSG::RANLIFE_GM_STOP && feedback->bSuccess)
				SendRanLifeGmText(*this, state.dwClientID,
					"Agent offline accepted; Field save/unload is queued");
			else if (feedback->dwAction == GLMSG::RANLIFE_GM_START &&
				feedback->bSuccess)
				SendRanLifeGmText(*this, state.dwClientID,
					"Start accepted; readiness handshake continues; use /ranlife_status");
			else if (feedback->dwAction == GLMSG::RANLIFE_GM_START &&
				feedback->dwLoaded > 0)
				SendRanLifeGmText(*this, state.dwClientID,
					"Partial Field load retained; no population rollback; use /ranlife_status");
		}

		CConsoleMessage::GetInstance()->Write(
			"RanLife GM feedback: admin=%u op=%u action=%u field=%u result=%s registry=%u loaded=%u registered=%u running=%u",
			feedback->dwAdminGaeaID, feedback->dwOperationID,
			feedback->dwAction, feedback->dwFieldServerID,
			feedback->bSuccess ? "ok" : "incomplete", feedback->dwRegistry,
			feedback->dwLoaded, feedback->dwRegistered, feedback->dwRunning);
		return;
	}
	if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY)
	{
		if (nmg->dwSize != sizeof(SRANLIFE_FIELD_READY)) return;
		SRANLIFE_FIELD_READY* ready = (SRANLIFE_FIELD_READY*)nmg;
		const RanLife::VirtualSessionRecord* record =
			m_RanLifeVirtualSessions.FindByUser(ready->dwUserNum);
		PGLCHARAG actor = GLAgentServer::GetInstance().GetCharID(
			ready->dwCharNum);
		const bool reservedFieldSource = dwClient < NET_RESERVED_SLOT &&
			m_pClientManager->IsOnline(dwClient) &&
			m_pClientManager->GetSlotType(dwClient) == NET_SLOT_FLDSVR;
		const bool mirroredFieldSource = dwClient >= (DWORD)m_nMaxClient &&
			m_pClientManager->IsFieldOnline(dwClient);
		const bool fieldSource = !pMsg->bLocalOrigin &&
			(reservedFieldSource || mirroredFieldSource);
		SRANLIFE_DBDESIRED desired;
		const bool desiredMatches=COdbcManager::GetInstance()->GetRanLifeDesiredState(
			ready->dwUserNum,desired)==DB_OK && desired.bActive &&
			desired.dwCharNum==ready->dwCharNum && desired.dwFieldServerID==ready->dwFieldServerID;
		const bool identityMatches = fieldSource && desiredMatches && record && actor &&
			record->identity.charId == ready->dwCharNum &&
			actor->m_dwUserID == ready->dwUserNum &&
			actor->m_dwGaeaID == record->binding.agentGaeaId &&
			actor->m_dwCurFieldSvr == ready->dwFieldServerID &&
			actor->m_nChannel==int(desired.dwChannel) &&
			RanLifeSourceSlotMatches(dwClient,DWORD(m_nMaxClient),
				ready->dwFieldServerID,desired.dwChannel);
		if (identityMatches && ready->dwGeneration == 0)
		{
			SRANLIFE_FIELD_READY_REQUEST request(record->identity.userId,
				record->identity.charId, record->key.generation);
			SendFieldSvr(int(ready->dwFieldServerID),&request,int(desired.dwChannel));
			return;
		}
		const bool marked = identityMatches &&
			ready->dwGeneration == record->key.generation &&
			RanLifeVirtualMarkReady(
			record->key, ready->dwFieldServerID, ready->dwFieldAgentSlot);
		if (marked && ready->dwUserNum>=20000 && ready->dwUserNum<=20499)
		{
			RanLife::RestoreProof& proof=g_RanLifeDesiredAgents[this].proof[ready->dwUserNum-20000];
			if (proof.generation!=record->key.generation) proof.Reset(record->key.generation,GetTickCount());
			proof.Accept(ready->dwGeneration,GetTickCount());
		}
		CConsoleMessage::GetInstance()->Write(
			"RanLife Agent ready: user=%u char=%u field=%u slot=%u generation=%u result=%s",
			ready->dwUserNum, ready->dwCharNum, ready->dwFieldServerID,
			ready->dwFieldAgentSlot, ready->dwGeneration,
			marked ? "ok" : "ignored");
		return;
	}

	if (nmg->nType == NET_MSG_FIELDSVR_CHARCHK_FB)
	{
		if (nmg->dwSize != sizeof(GLMSG::SNETPC_FIELDSVR_CHARCHK_FB)) return;
		const bool reservedFieldSource = dwClient < NET_RESERVED_SLOT &&
			m_pClientManager->IsOnline(dwClient) &&
			m_pClientManager->GetSlotType(dwClient) == NET_SLOT_FLDSVR;
		const bool mirroredFieldSource = dwClient >= (DWORD)m_nMaxClient &&
			m_pClientManager->IsFieldOnline(dwClient);
		if (pMsg->bLocalOrigin || (!reservedFieldSource && !mirroredFieldSource)) return;
		GLAgentServer::GetInstance().MsgProcess(nmg, dwClient, GAEAID_NULL);
		return;
	}

	switch (nmg->nType)
	{
	case NET_MSG_HEARTBEAT_SERVER_ANS:
		m_pClientManager->SetHeartBeat( dwClient );
		break;
	case NET_MSG_GCTRL_REQ_GATEOUT:
	case NET_MSG_GCTRL_REQ_GENITEM_AGT:
	case NET_MSG_SERVER_GENERALCHAT:
	case NET_MSG_ALLIANCE_BATTLE_BEGIN:
	case NET_MSG_ALLIANCE_BATTLE_BEGIN_REFUSE:
	case NET_MSG_ALLIANCE_BATTLE_OVER_ARMISTICE:
	case NET_MSG_ALLIANCE_BATTLE_OVER_ARMISTICE_RESULT:
	case NET_MSG_ALLIANCE_BATTLE_OVER_DRAW:
	case NET_MSG_ALLIANCE_BATTLE_OVER_SUBMISSION:
	case NET_MSG_ALLIANCE_BATTLE_OVER_WIN:
	case NET_MSG_ALLIANCE_BATTLE_RESULT:
	case NET_MSG_CLUB_BATTLE_BEGIN:
	case NET_MSG_CLUB_BATTLE_BEGIN_REFUSE:
	case NET_MSG_CLUB_BATTLE_OVER_ARMISTICE:
	case NET_MSG_CLUB_BATTLE_OVER_ARMISTICE_RESULT:
	case NET_MSG_CLUB_BATTLE_OVER_DRAW:
	case NET_MSG_CLUB_BATTLE_OVER_SUBMISSION:
	case NET_MSG_CLUB_BATTLE_OVER_WIN:
	case NET_MSG_CLUB_BATTLE_RESULT:
	case NET_MSG_CLUB_DEATHMATCH_END_RANKING:
	case NET_MSG_EMCONFRONT_END_CDRAWN:
	case NET_MSG_EMCONFRONT_END_CWIN:
	case NET_MSG_EMCONFRONT_END_PDRAWN:
	case NET_MSG_EMCONFRONT_END_PWIN:
	case NET_MSG_EMCONFRONT_START_PARTY:
	case NET_MSG_EMCROWACT_KNOCK:
	case NET_MSG_EMCROWACT_REPULSE:
	case NET_MSG_EMGUIDCLUB_CERTIFIED:
	case NET_MSG_BRIGHT_EVENT_MSG:
	case NET_MSG_GCTRL_CONFRONTPTY_CHECKMBR_AGT:
	case NET_MSG_GCTRL_CONFRONTCLB_CHECKMBR_AGT:
	case NET_MSG_GCTRL_CLUB_CERTIFIED_AGT:
	case NET_MSG_GCTRL_CLUB_INCOME_MONEY_AGT:
	case NET_MSG_GCTRL_CLUB_INCOME_UP:
	case NET_MSG_PK_STREAK_ANNOUNCER_BRD:
	//case NET_MSG_GCTRL_CLUB_INCOME_FB:
	case NET_MSG_GCTRL_2_FRIEND_AG:
	case NET_MSG_GM_MOVE2CHAR_AG:
	case NET_MSG_GM_CHAR_INFO_FLD_FB:
	case NET_MSG_USER_CHAR_INFO_FLD_FB:
	case NET_MSG_GCTRL_CLUB_CD_CERTIFY_ING_BRD:
	case NET_MSG_GCTRL_CLUB_CD_CERTIFY_BRD:
	case NET_MSG_GCTRL_CLUB_BATTLE_KILL_UPDATE_AGT:
	case NET_MSG_GCTRL_CLUB_BATTLE_LAST_KILL_UPDATE_AGT:
	case NET_MSG_GCTRL_REQ_TAXI_NPCPOS_FB:
	case NET_MSG_GCTRL_CREATE_INSTANT_MAP_REQ:
	case NET_MSG_GCTRL_CREATE_INSTANT_MAP_DEL:
	case NET_MSG_GCTRL_NPC_COMMISSION:

	/*PartySearch - Added By Bubu*/
	case NET_MSG_GCTRL_REQ_PARTY_SEARCH_UPDATE:
	
	/*pvp tyranny, Juver, 2017/08/25 */
	case NET_MSG_GCTRL_TYRANNY_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_TYRANNY_F2A_RANKINFO_PC:
	case NET_MSG_GCTRL_TYRANNY_F2A_TOWER_CAPTURE:
	case NET_MSG_GCTRL_TYRANNY_F2A_TOWER_SCORE:
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_ROOM_ACK:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_ACK:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_WAVE_STATE:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_END:

		/*activity system, Juver, 2017/10/30 */
	case NET_MSG_GCTRL_ACTIVITY_NOTIFY_AGENT:

		//baron
	case NET_MSG_GCTRL_RANDOMBOX_OPEN_ANNOUNCEMENT:
		/*school wars, Juver, 2018/01/19 */
	case NET_MSG_GCTRL_SCHOOLWARS_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_SCHOOLWARS_F2A_SCORE_UPDATE:
	case NET_MSG_GCTRL_SCHOOLWARS_F2A_RANKINFO_PC:

		/*pvp capture the flag, Juver, 2018/01/26 */
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_RANKINFO_PC:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_KILL_UPDATE:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_CAPTURE_UPDATE:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_FLAG_HOLD:

		/*ufdev emperium 22-07-69*/
	case NET_MSG_GCTRL_EMPERIUM_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_EMPERIUM_F2A_RANKINFO_PC:
	case NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_SCORE:
	case NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_CAPTURE:
	
	/*Codex System, Jhoniex 2/14/2024 */
	case NET_MSG_GCTRL_CODEX_NOTIFY_AGENT:
	

	case NET_MSG_GCTRL_REQ_CLOSE_CLIENT_AGT:

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_KILL_UPDATE:
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_RICH_UPDATE:

		/*9-30-23, Guild Real Time Update - ufdev*/
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_GUILD_UPDATE:
	/////////////////////////////////////////////////////////////////////////////
	
	/*re-coded LG-7 Global Ranking by DevArt22*/
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_BR_UPDATE:
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_SW_UPDATE:
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_AR_UPDATE:
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_SH_UPDATE:
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_EX_UPDATE:
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_SC_UPDATE:
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_AS_UPDATE:

	/* 7-3-23, pk resurrection - ufdev*/
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_RESU_UPDATE:

	/* 8-7-23 MMR System - ufdev */
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_MMR_UPDATE:

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	case NET_MSG_GCTRL_FREE_PK_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_FREE_PK_F2AC_RANKING_UPDATE:
	/////////////////////////////////////////////////////////////////////////////

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CharView
	case NET_MSG_GCTRL_REQ_CHAR_VIEW_FLD:
	/////////////////////////////////////////////////////////////////////////////

		GLAgentServer::GetInstance().MsgProcess( nmg, dwClient, GAEAID_NULL );
		break;

	default :
		break;
	};
}

void CAgentServer::MsgSndRandomNumber( DWORD dwClient )
{
	/*int nRandomNumber = m_pClientManager->GetRandomPassNumber( dwClient );
	if ( nRandomNumber <= 0 )
	{
		nRandomNumber = SERVER_UTIL::makeRandomNumber( MAX_RANDOM_PASSWORD_NUM );
		m_pClientManager->SetRandomPassNumber( dwClient, nRandomNumber );
	}*/
   //Userpanel	
	TCHAR* szRandomString = m_pClientManager->GetRandomString(dwClient);
		
		SERVER_UTIL::CRandomNumber random;
		CString str;
		if ( random.GenerateRandomString( str, USR_CAPTCHA, 1, 1, 2 ) )
		{
			m_pClientManager->SetRandomString( dwClient, str.GetString() );
			//CConsoleMessage::GetInstance()->Write( "Generation Status : TRUE, random generating..." );
			NET_RANDOMPASS_NUMBER tempMsg;
			StringCchCopy( tempMsg.szRandomString, USR_CAPTCHA+1, str  );
			//CConsoleMessage::GetInstance()->Write( "Generated Captcha : %s" , str );
			SendClient(dwClient, &tempMsg);
		}
		else
		{
			//CConsoleMessage::GetInstance()->Write( "Generation Status : FALSE" );
		}
}

void CAgentServer::MsgSndCryptKey(DWORD dwClient)
{
	CRYPT_KEY ck = m_pClientManager->GetNewCryptKey(); // Get crypt key
	
	m_pClientManager->SetCryptKey(dwClient, ck); // Set crypt key
	
	NET_CRYPT_KEY nck;
	nck.ck = ck;
	
	// In Taiwan some user can't receive crypt key
	// Send crypt key 3 times.
	SendClient(dwClient, &nck);
	// SendClient(dwClient, &nck);
	// SendClient(dwClient, &nck);
}

// ฐิภำผญน๖->ลฌถ๓ภฬพ๐ฦฎ
// ภฯนภ๛ รคฦร ธฝรม๖ ภผ
void CAgentServer::MsgSndChatNormal(DWORD dwClient, const char* szName, const char* szMsg)
{
	if ( (szName == NULL) || (szMsg == NULL) ) return;

    NET_CHAT nc;
	nc.nmg.nType = NET_MSG_CHAT;
	nc.emType    = CHAT_TYPE_NORMAL;
	::StringCchCopy(nc.szName, CHR_ID_LENGTH+1, szName);
	::StringCchCopy(nc.szChatMsg, CHAT_MSG_SIZE+1, szMsg);

	SendClient(dwClient, (NET_MSG_GENERIC*) &nc);
}

///////////////////////////////////////////////////////////////////////////////
// ลฌถ๓ภฬพ๐ฦฎ->ฐิภำผญน๖ : ฤณธฏลอ ผฑลรศฤ มถภฮ
void CAgentServer::MsgGameJoin(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

	DWORD dwClient = pMsg->dwClient;

	// nProtect ผญน๖ ภฮม๕ภป ป็ฟ๋วัดูธ้ ฤณธฏลอฐก มขผำวาถง ภฮม๕ภฬ ฟิดยม๖ รผลฉวัดู.	
	if (m_bGameGuardInit == true && 
		m_bGameGuardAuth == true)
	{
		if ( m_pClientManager->nProtectFirstAuthPass( dwClient ) == false )		
		{
			// nProtect ภฮม๕ ฝวฦะ
			// ฟฌฐแภป มพทแฝรลฒดู.
			CloseClient(dwClient);
			return;
		}
		else
		{
			// ว๖ภ็ nProtect นฑโป๓ลยถ๓ธ้
			if (m_bHeartBeat == false)
			{
				// ดูฝร วัน๘ ภฮม๕ฤ๕ธฎ ภผ
				NET_GAMEGUARD_AUTH nga;
				// ภฮม๕ป๓ลยธฆ ธฎผย ฝรลฒดู.
				m_pClientManager->nProtectResetAuth(dwClient);
				// ฐิภำฐกตๅ ภฮม๕ ฤ๕ธฎ ฐกมฎฟภฑโ มุบ๑
				if (m_pClientManager->nProtectSetAuthQuery(dwClient) == true)
				{
					// ฐิภำฐกตๅ ภฮม๕ ฤ๕ธฎ ภผ
					nga.ggad = m_pClientManager->nProtectGetAuthQuery(dwClient);
					SendClient(dwClient, &nga);
				}
			}
		}
	}

	// ภฮม๕ภป ล๋ฐ๚วฯม๖ พสภบ ป๓ลยฟกผญ ฤณธฏลอ มคบธฟไรปวิ
	if (m_pClientManager->IsAccountPass(dwClient) == false)
	{
		CConsoleMessage::GetInstance()->Write(
			                                  _T("INFO:MsgGameJoin IsAccountPass false"));
		CloseClient(dwClient);
		return;
	}

	NET_GAME_JOIN* pNgj = reinterpret_cast<NET_GAME_JOIN*> (pMsg->Buffer);

	if (pNgj == NULL) return;	
	DWORD dwChaNum  = (DWORD) pNgj->nChaNum;
	DWORD dwUserID  = (DWORD) m_pClientManager->GetUserNum(dwClient);
	DWORD dwUserLvl = (DWORD) m_pClientManager->GetUserType(dwClient);
    __time64_t tPREMIUM   = m_pClientManager->GetPremiumDate(dwClient);
    __time64_t tCHATBLOCK = m_pClientManager->GetChatBlockDate(dwClient);
    
	// ฤณธฏลอ น๘ศฃ ผผฦร
	m_pClientManager->SetChaNum(dwClient, dwChaNum);

	//	Note : db actionฟก ฤษธฏลอ มคบธ ฐกมฎฟภฑโ ฟนพเ, ภฬศฤ ฤษธฏลอ มขผำ.
	//
	CGetChaInfoAndJoin *pDBAction = new CGetChaInfoAndJoin;
	pDBAction->Init ( dwClient, dwUserID, dwUserLvl, tPREMIUM, tCHATBLOCK, (DWORD)m_nServerGroup, dwChaNum );
	COdbcManager::GetInstance()->AddJob ( pDBAction );
}

void CAgentServer::MsgAgentReqJoin(MSG_LIST* pMsg)
{
	if (pMsg == NULL)			return;
	GLMSG::SNETJOIN2AGENTSERVER* pNgj = reinterpret_cast<GLMSG::SNETJOIN2AGENTSERVER*> (pMsg->Buffer);
	if (pNgj == NULL)			return;

	//	[มึภว] ภฬ ศฃรโ auto_ptr ฑธนฎภฬ ฐกภๅ ธีภ๚ ศฃรโตวพ๎พ฿ วัดู.
	//	ภฬ วิผ๖ฟกผญ ลปรโฝรฟก ภฺตฟภธทฮ มฆฐลตวฐิ วัดู. ( ธฝรม๖ รณธฎศฤ นซศฟศญ. )
	//
	std::auto_ptr<GLCHARAG_DATA> pCHAR_DATA ( pNgj->m_pCharAgData );
	if ( !pCHAR_DATA.get() )	return;

	//	ธฝรม๖ฐก ภดตศ clientid.
	DWORD dwClientID = pNgj->m_dwClientID;
	if ( !m_pClientManager->IsAccountPass(dwClientID) ) return;

	//	Note : ลฌถ๓ภฬพ๐ฦฎ ธดฯมฎฟก ผณมคตศ ฐอฐ๚ ฦฒธฑ ฐๆฟ์ ร๋ผาตส.
	DWORD dwCharNum = (DWORD) m_pClientManager->GetChaNum(dwClientID);
	if ( dwCharNum!=pCHAR_DATA->m_dwCharID )
	{
		CConsoleMessage::GetInstance()->Write( _T("ERROR:dwCharNum!=pCHAR_DATA->m_dwCharID") );
		return;
	}

	// strcpy ( pCHAR_DATA->m_szUserName, m_pClientManager->GetUserID(dwClientID) );
	StringCchCopy(pCHAR_DATA->m_szUserName, USR_ID_LENGTH+1, m_pClientManager->GetUserID(dwClientID));
	strcpy(pCHAR_DATA->m_szIp, m_pClientManager->GetClientIP(dwClientID));

	int nChannel = m_pClientManager->GetChannel(dwClientID);

	bool bPKCHANNEL = CCfg::GetInstance()->IsPkChannel ( nChannel );

	if ( !bPKCHANNEL && (pCHAR_DATA->m_nBright < GLCONST_CHAR::sPK_STATE[0].nPKPOINT) )
	{
		//	มขผำ ฝรตตภฺฟกฐิ  ธฝรม๖ธฆ บธณภดฯดู.
		GLMSG::SNETLOBBY_CHARJOIN_FB NetMsgFB;
		NetMsgFB.emCharJoinFB = EMCJOIN_FB_PKPOINT;
		m_pClientManager->SendClient( dwClientID, &NetMsgFB );
		return;
	}

	INT dwThaiCCafeClass	= 0;
	// ธปทนภฬฝรพฦ PCนๆ ภฬบฅฦฎ
	INT nMyCCafeClass		= 0;

#if defined(TH_PARAM)
	dwThaiCCafeClass = m_pClientManager->GetThaiClass(dwClientID);
#endif

	// ธปทนภฬฝรพฦ PCนๆ ภฬบฅฦฎ
#if defined(MYE_PARAM) || defined(MY_PARAM)
	nMyCCafeClass = m_pClientManager->GetMyClass(dwClientID);
#endif

	// ม฿ฑน ดฉภ๛ ฝรฐฃ ผยฦร
	SChinaTime sChinaTime;
	sChinaTime.Init();

	// ว๖ภ็ ม฿ฑนภฬ พฦดฯด๕ถ๓ตต ภฬบฅฦฎ ฝรฐฃภป ภงวุ ว๖ภ็ ทฮฑืภฮวั ฝรฐฃภป ฑธวัดู.
	// ว๖ภ็ ทฮฑืภฮวั ฝรฐฃ
	CTime crtTime			   = CTime::GetCurrentTime();
	sChinaTime.loginTime	   = crtTime.GetTime();

	//////////////////////////////////////////////////////////////////////////
	// ม฿ฑน ลฝดะ นๆฝร ฝรฝบล ฐ่ป๊
#ifdef CH_PARAM_USEGAIN //chinaTest%%%
	// ภ๛ฟ๋ ด๋ป๓ภฮม๖ พฦดัม๖
	sChinaTime.userAge   = m_pClientManager->GetChinaUserAge( dwClientID );

	// ฐิภำ วรทนภฬ ดฉภ๛ ฝรฐฃ
	sChinaTime.gameTime		   = m_pClientManager->GetChinaGameTime(dwClientID);

	// ฟภวมถ๓ภฮ ดฉภ๛ ฝรฐฃ
	sChinaTime.offlineTime     = m_pClientManager->GetChinaOfflineTime(dwClientID);
	CTimeSpan offlineSpan( 0, sChinaTime.offlineTime / 60, sChinaTime.offlineTime % 60, 0 );

	// ธถม๖ธท ทฮฑืฟภวม ฝรฐฃ
	sChinaTime.lastOffLineTime = m_pClientManager->GetLastLoginDate(dwClientID);

	// ว๖ภ็ ฐิภำ ดฉภ๛ ฝรฐฃ
	sChinaTime.currentGameTime = 0;

	if( sChinaTime.lastOffLineTime != 0 )
	{
		CTime lastOffTime		   = sChinaTime.lastOffLineTime;	
		CTimeSpan totalOffTime = (crtTime - lastOffTime) + offlineSpan;
		CTimeSpan totalGameTime( 0, (int)sChinaTime.gameTime / 60, (int)sChinaTime.gameTime % 60, 0 );
		// ทฮฑืฟภวมวั ฝรฐฃภฬ 5ฝรฐฃบธดู ลฉฐลณช ฐฐภธธ้ ดฉภ๛ฝรฐฃภป รสฑโศญวัดู.
		if( totalOffTime.GetTotalHours() >= 5 )		
		//if( totalOffTime.GetTotalMinutes() >= 3 )		
		{
			sChinaTime.offlineTime	   = 0;
			sChinaTime.gameTime		   = 0;
			sChinaTime.lastOffLineTime = 0;
			sChinaTime.currentGameTime = 0;


			m_pClientManager->SetChinaOfflineTime(dwClientID, 0 );
			m_pClientManager->SetChinaGameTime(dwClientID, 0 );
		}else{
			if( totalGameTime.GetTotalHours() >= 5 && sChinaTime.userAge != 1 )
			//if( totalGameTime.GetTotalMinutes() >= 1 && sChinaTime.userAge != 1 )
			{
				// ม฿ฑน ทฮฑืภฮฝร วรทนภฬ ดฉภ๛ฝรฐฃภฬ 5ฝรฐฃภฬ ณัฐํ ฟภวมถ๓ภฮ ดฉภ๛ฝรฐฃภฬ 5ฝรฐฃภฬ ตวม๖ พสพาภป ฐๆฟ์ ฟกทฏ ธฝรม๖ธฆ บธณฝดู.
				GLMSG::SNETLOBBY_CHARJOIN_CHINA_ERROR NetMsg;
				m_pClientManager->SendClient( dwClientID, &NetMsg );
				return;

			}else{
				m_pClientManager->SetChinaOfflineTime(dwClientID, (int)totalOffTime.GetTotalMinutes() );
			}
		}
	}else{
		sChinaTime.offlineTime	   = 0;
		sChinaTime.gameTime		   = 0;
		sChinaTime.lastOffLineTime = 0;
		sChinaTime.currentGameTime = 0;
	}



#endif

	//////////////////////////////////////////////////////////////////////////
	// บฃฦฎณฒ ลฝดะ นๆม๖ ฝรฝบล ฐ่ป๊
	SVietnamGainSystem sVietnamTime;
	sVietnamTime.Init();
#if defined(VN_PARAM) //vietnamtest%%%
	// ว๖ภ็ ทฮฑืภฮวั ฝรฐฃ
	crtTime					   = CTime::GetCurrentTime();
	sVietnamTime.loginTime	   = crtTime.GetTime();

	// ฐิภำ วรทนภฬ ดฉภ๛ ฝรฐฃ
	sVietnamTime.gameTime		 = m_pClientManager->GetVTGameTime(dwClientID);

	// ธถม๖ธท ทฮฑืฟภวม ฝรฐฃ
	sVietnamTime.lastOffLineTime = m_pClientManager->GetLastLoginDate(dwClientID);

	// ว๖ภ็ ฐิภำ ดฉภ๛ ฝรฐฃ
	sVietnamTime.currentGameTime = 0;

	if( sVietnamTime.lastOffLineTime != 0 )
	{
		CTime lastOffTime		   = sVietnamTime.lastOffLineTime;	
		// ฟภวมถ๓ภฮวั ณฏยฅฐก ดูธฃธ้ รสฑโศญ วัดู.
		bool bInitialize = FALSE; // ลืฝบฦฎทฮ นซมถฐว รสฑโศญ วัดู.

		// ณโตต, ด, ณฏยฅฐก ดูธฃธ้ รสฑโศญ วัดู.
		if( lastOffTime.GetYear() != crtTime.GetYear() ||
			lastOffTime.GetMonth() != crtTime.GetMonth() ||
			lastOffTime.GetDay() != crtTime.GetDay()  )
		{
//			CConsoleMessage::GetInstance()->Write( _T("INFO:Vietnam Accumulation Time Init Last Off Time Month %d, Day %d CharID[%s], CharAccount[%s]" ), 
//												   lastOffTime.GetMonth(), lastOffTime.GetDay(), pCHAR_DATA->m_szName, pCHAR_DATA->m_szUserName  );
			bInitialize = TRUE;
		}

		if( sVietnamTime.gameTime < 0 )
		{
//			CConsoleMessage::GetInstance()->Write( _T("INFO:Vietnam GameTime not correct value...") );
			bInitialize = TRUE;
		}
			
		if( bInitialize )
		{
			sVietnamTime.gameTime		 = 0;
			sVietnamTime.lastOffLineTime = 0;
			sVietnamTime.currentGameTime = 0;

			m_pClientManager->SetVTGameTime(dwClientID, 0 );

		}
	}else{
		sVietnamTime.gameTime		 = 0;
		sVietnamTime.lastOffLineTime = 0;
		sVietnamTime.currentGameTime = 0;

		m_pClientManager->SetVTGameTime(dwClientID, 0 );
	}


	pCHAR_DATA->m_sVietnamSystem = sVietnamTime;

#endif

	if( CheckTracingUser( pCHAR_DATA->m_szUserName, pCHAR_DATA->m_dwUserID ) != -1 )
	{
		pCHAR_DATA->m_bTracingUser   = TRUE;
	}


	//*/*/*/*
	//	ฤณธฏลอ ปผบ
	PGLCHARAG pChar = GLAgentServer::GetInstance().CreatePC( pCHAR_DATA.get(), dwClientID, nChannel, dwThaiCCafeClass, sChinaTime, nMyCCafeClass );
	if ( !pChar )
	{
		//	มขผำ ฝรตตภฺฟกฐิ  ธฝรม๖ธฆ บธณภดฯดู.
		GLMSG::SNETLOBBY_CHARJOIN_FB NetMsgFB;
		NetMsgFB.emCharJoinFB = EMCJOIN_FB_ERROR;
		m_pClientManager->SendClient ( dwClientID, &NetMsgFB );

		CConsoleMessage::GetInstance()->Write( _T("ERROR:Initialize character instance failed") );
		CConsoleMessage::GetInstance()->Write( _T("ClientID[%u], Channel[%d]"), dwClientID, nChannel );
		CConsoleMessage::GetInstance()->Write( _T("CharIP[%s], CharIDNum[%u], UserIDNum[%u], CharID[%s], CharAccount[%s]"),
			pCHAR_DATA->m_szIp,
			pCHAR_DATA->m_dwCharID,
			pCHAR_DATA->m_dwUserID,
			pCHAR_DATA->m_szName,
			pCHAR_DATA->m_szUserName );
		return;
	}
	

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
	if( pCHAR_DATA->m_bTracingUser )
	{
		CDebugSet::ToTracingFile( pCHAR_DATA->m_szUserName, "Character Select!, [%s][%s], IP:[%s], Channel:[%d], UserNum:[%u], CharNum:[%u]",
								  pCHAR_DATA->m_szUserName, pCHAR_DATA->m_szName, pCHAR_DATA->m_szIp, pChar->m_nChannel, pCHAR_DATA->m_dwUserID, pCHAR_DATA->m_dwCharID );
	}
#endif


	//	ฐกภฬพฦผญน๖ฟก มคบธ ผผฦร
	m_pClientManager->SetGaeaID( dwClientID, pChar->m_dwGaeaID );
	
	// ฤณธฏลอ ป๓ลย ฟยถ๓ภฮ
	CSetCharacterOnline* pDBAction = new CSetCharacterOnline(
											m_pClientManager->GetChaNum(dwClientID) );
	COdbcManager::GetInstance()->AddJob(pDBAction);	
	
	// User DB ฟก วรทนภฬ ม฿ภฮ ฤณธฏลอ ภฬธงภป ผผฦรวัดู.
	if( pChar != NULL )
	{	
		CUserUpdateCha* pAction2 = new CUserUpdateCha(
										m_pClientManager->GetUserNum( dwClientID),
										pChar->m_szName );
										
		COdbcManager::GetInstance()->AddUserJob( (CDbAction*) pAction2 );
	}
	///////////////////////////////////////////////////////////////////////////
	// ผผผวผญน๖ทฮ ฤณธฏลอมคบธ ภผ
	/*
	NET_GAME_JOIN_OK ngjo;
	ngjo.nmg.dwSize	= sizeof(NET_GAME_JOIN_OK);
	ngjo.nmg.nType	= NET_MSG_GAME_JOIN_OK;
	ngjo.nUsrNum	= pChar->m_dwUserID;
	ngjo.nChaNum	= pChar->m_dwCharID;
	ngjo.dwGaeaID	= pChar->m_dwGaeaID;
	::StringCchCopyN ( ngjo.szUserID, USR_ID_LENGTH, m_pClientManager->GetUserID(dwClientID), USR_ID_LENGTH);
	::StringCchCopyN ( ngjo.szChaName, CHR_ID_LENGTH, pCHAR_DATA->m_szName, CHR_ID_LENGTH);

	// ผผผวผญน๖ทฮ ภผ
	SendSession((LPVOID) &ngjo);
	*/
}


///////////////////////////////////////////////////////////////////////////////
// Field->Agent : ฤณธฏลอฐก ฐิภำฟก มถภฮว฿ภฝ
int CAgentServer::MsgLobbyCharJoinField(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return NET_ERROR;

	DWORD dwClient = pMsg->dwClient - (DWORD) m_nMaxClient;
	NET_GAME_JOIN_FIELDSVR_FB* pMsgJoinFB = (NET_GAME_JOIN_FIELDSVR_FB*) pMsg->Buffer;

	if (pMsgJoinFB == NULL) return NET_ERROR;

	int nChannel = m_pClientManager->GetChannel(dwClient);
    
	F_SERVER_INFO* pField = CCfg::GetInstance()->GetFieldServer ( (int) pMsgJoinFB->dwFieldSVR, nChannel );
	
	// Check GaeaID
	if ( pMsgJoinFB->dwGaeaID != m_pClientManager->GetGaeaID(dwClient) )		return NET_ERROR;
	m_pClientManager->SetSlotFieldAgent ( dwClient, pMsgJoinFB->dwSlotFieldAgent );
	
	NET_CONNECT_CLIENT_TO_FIELD MsgConnect;
	MsgConnect.dwGaeaID = m_pClientManager->GetGaeaID(dwClient);
	MsgConnect.dwSlotFieldAgent = m_pClientManager->GetSlotFieldAgent(dwClient);
	MsgConnect.emType = pMsgJoinFB->emType;

	::StringCchCopy( MsgConnect.szServerIP, MAX_IP_LENGTH+1, pField->szServerIP );
	MsgConnect.nServicePort = pField->nServicePort;

    // m_pClientManager->GetChaNum(dwClient);

	return SendClient ( dwClient, &MsgConnect );
}

///////////////////////////////////////////////////////////////////////////////
// Agent->Client
// ลฌถ๓ภฬพ๐ฦฎฐก ฤณธฏลอ ผฑลร ศญธ้ฟกผญ ต๐ฝบวรทนภฬ วุพ฿วา
// ฤณธฏลอภว ฐํภฏน๘ศฃธฆ ภผวัดู.
void CAgentServer::MsgSndChaBasicBAInfo(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

	DWORD dwSndBytes   = 0;	
	int nUserNum       = 0;
	int nSvrGrp        = 0;
	int nServerChannel = 0;
//	int nChannel;
	DWORD dwClient     = pMsg->dwClient;

	// ภฮม๕ภป ล๋ฐ๚วฯม๖ พสภบ ป๓ลยฟกผญ ฤณธฏลอ มคบธฟไรปวิ
	if (m_pClientManager->IsAccountPass(dwClient) == false)
	{
		CConsoleMessage::GetInstance()->Write(
			                                  _T("INFO:MsgSndChaBasicBAInfo IsAccountPass false"));
		CloseClient(dwClient);
		return;
	}

	NET_CHA_REQ_BA_INFO* pNcrbi = reinterpret_cast<NET_CHA_REQ_BA_INFO*> (pMsg->Buffer);

	/*
	nChannel = pNcrbi->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= MAX_CHANNEL_NUMBER)
	{
		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:MsgSndChaBasicBAInfo Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.		
		CloseClient(dwClient);
		CConsoleMessage::GetInstance()->Write(
											  _T("CH(%d) is FULL"),
			                                  nChannel);
		return;
	}
	else
	{
		// Full ภฬ พฦดาฐๆฟ์ วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
		IncreaseChannelUser(nChannel);
		// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
		m_pClientManager->SetChannel(dwClient,nChannel);                
	}
	*/

	nUserNum = m_pClientManager->GetUserNum(dwClient);
	if (nUserNum < 1) // ฤกธํภ๛ ฟกทฏ, วใฐกตวม๖ พสภบ ป็ฟ๋ภฺ น๘ศฃ
	{
		CConsoleMessage::GetInstance()->Write(_T("ERROR:MsgSndChaBasicBAInfo nUserNum(%d)"),
			                                  nUserNum);
		return;
	}

	nSvrGrp = m_nServerGroup;

	CGetChaBAInfo* pAction = new CGetChaBAInfo(nUserNum, 
											   nSvrGrp, 
											   dwClient, 
											   m_pClientManager->GetClientIP(dwClient),		
											   m_pClientManager->GetClientPort(dwClient));
	COdbcManager::GetInstance()->AddJob((CDbAction*) pAction);	
}

void CAgentServer::MsgSndChaBasicBAInfoBack(NET_CHA_BBA_INFO* pStruct, DWORD dwClient, const char* szUserIP, USHORT uPort)
{
	// IP/PORT ฐก ตฟภฯวาถงธธ รณธฎ
	if ( (strcmp(szUserIP, m_pClientManager->GetClientIP(dwClient)) == 0) &&
		 (m_pClientManager->GetClientPort(dwClient) == uPort) )
	{
		SendClient(dwClient, pStruct);
	}
}

void CAgentServer::MsgSndChaBasicInfo(DWORD dwClient, int nChaNum)
{
	// วุลทภป ล๋วุผญ nChaNum ภป 0 ภธทฮ ธธต้ผ๖ ภึภฝ	
	if (nChaNum <= 0) 
	{
		return;
	}

	// ภฮม๕ภป ล๋ฐ๚วฯม๖ พสภบ ป๓ลยฟกผญ ฤณธฏลอ มคบธฟไรปวิ
	if (m_pClientManager->IsAccountPass(dwClient) == false)
	{
		CConsoleMessage::GetInstance()->Write(
			                                  _T("INFO:MsgSndChaBasicInfo IsAccountPass false"));
		CloseClient(dwClient);
		return;
	}

	int nUserNum = m_pClientManager->GetUserNum(dwClient);

	CGetChaBInfo* pAction = new CGetChaBInfo(nUserNum,
		                                     nChaNum, 
											 dwClient, 
											 m_pClientManager->GetClientIP(dwClient),		
											 m_pClientManager->GetClientPort(dwClient));
	COdbcManager::GetInstance()->AddJob((CDbAction*) pAction);
}

void CAgentServer::MsgSndChaBasicInfoBack(GLMSG::SNETLOBBY_CHARINFO* snci, DWORD dwClient, const char* szUserIP, USHORT uPort)
{
	EMCHARCLASS emCharClass = snci->Data.m_emClass;

	if( emCharClass == GLCC_EXTREME_M || emCharClass == GLCC_EXTREME_W )
	{
		snci->Data.m_sExperience.lnMax = GLOGICEX::GLNEEDEXP2( snci->Data.m_wLevel );
	}
	else
	{
		snci->Data.m_sExperience.lnMax = GLOGICEX::GLNEEDEXP( snci->Data.m_wLevel );
	}

	SendClient(dwClient, snci);
}

void CAgentServer::MsgSndChaBasicInfo(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

	DWORD dwSndBytes = 0;
	DWORD dwClient = pMsg->dwClient;
	INT nChaNum = 0;
	INT nUsrNum = 0;
	INT nSvrGrp = 0;

	NET_CHA_BA_INFO* ncbi;
	ncbi = (NET_CHA_BA_INFO*) pMsg->Buffer;

	if (ncbi == NULL) return;

	nChaNum = ncbi->nChaNum;

	MsgSndChaBasicInfo(dwClient, nChaNum);
}

void CAgentServer::MsgSndChatGlobal(char* szChatMsg)
{
	if (szChatMsg == NULL) return;

	DWORD dwSndBytes = 0;
	CConsoleMessage::GetInstance()->WriteConsole( szChatMsg );
	NET_CHAT_CTRL_FB ncf;
	ncf.emType = CHAT_TYPE_GLOBAL;
	::StringCchCopy(ncf.szChatMsg, GLOBAL_CHAT_MSG_SIZE+1, szChatMsg);
	SendAllClient(&ncf);
}

void CAgentServer::MsgVersion(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

	NET_CLIENT_VERSION		ncv;
	DWORD dwClient			= pMsg->dwClient;
	ncv.nmg.nType			= NET_MSG_VERSION_INFO;
	ncv.nGameProgramVer		= m_nVersion;
	ncv.nPatchProgramVer	= m_nPatchVersion;	
	SendClient(dwClient, &ncv);
}

// ป๕ทฮฟ๎ ฤณธฏลอธฆ ปผบวัดู.
void CAgentServer::MsgCreateCharacter( MSG_LIST* pMsg )
{
	if (pMsg == NULL) return;

	DWORD			dwClient		= 0;
	NET_NEW_CHA*	nnc				= NULL;
	NET_NEW_CHA_FB	nncfd;
	DWORD			dwSndBytes		= 0;
	int				nUesrNum		= 0;
	int				nIndex			= 0;
	int				nExtremeM		= 0; // ฑุฐญบฮ ณฒภฺ ปผบ ฐนผ๖
	int				nExtremeW		= 0; // ฑุฐญบฮ ฟฉภฺ ปผบ ฐนผ๖
	int				nExtremeCheck	= 0; // ฑุฐญบฮ ปผบ ฐกดษ รผลฉบฏผ๖
	int				nSvrGrp			= 0;
	int				nChaNum			= 0;
    WORD            wChaRemain		= 0;

	dwClient = pMsg->dwClient;
	
	// ภฮม๕ภป ล๋ฐ๚วฯม๖ ธ๘วิ	
	if (m_pClientManager->IsAccountPass(dwClient) == false) 
	{
		CloseClient(dwClient);
		return;
	}

    if (m_bTestServer) // ลืฝบฦฎ ผญน๖ถ๓ธ้
	{
        nncfd.wChaRemain = m_pClientManager->GetChaTestRemain(dwClient);
    }
    else
    {
        nncfd.wChaRemain = m_pClientManager->GetChaRemain(dwClient);
    }

	nncfd.nmg.nType = NET_MSG_CHA_NEW_FB;

	// ฤณธฏลอ ฐนผ๖ มฆวั, ธธต้ ผ๖ ภึดย ฤณธฏลอ พ๘ภฝ
	if ( (nncfd.wChaRemain <= 0) || (nncfd.wChaRemain > MAX_CHAR_LENGTH) )
	{
		nncfd.nResult  = EM_CHA_NEW_FB_SUB_MAX;
		nncfd.nChaNum  = 0;
		SendClient(dwClient, &nncfd);
		return;
	}
	
	nnc = reinterpret_cast<NET_NEW_CHA*> (pMsg->Buffer);

	// ฤณธฏลอ ภฮตฆฝบ
	nIndex = nnc->nIndex;
	
	// ฤณธฏลอ ภฮตฆฝบ ฟภท๙, ฤณธฏลอ ธธต้ ผ๖ พ๘ภฝ.
	if (nIndex < 0 || nIndex >= GLCI_NUM_8CLASS )	
	{
		nChaNum = -1; // ฤณธฏลอ ฟกทฏ
		nncfd.nResult = EM_CHA_NEW_FB_SUB_LENGTH; // ฑภฺผ๖ มฆวั
		SendClient(dwClient, &nncfd);
		return;
	}	

	// ฤณธฏลอธํ
	CString strChaName(nnc->szChaName);
	strChaName.Trim(_T(" ")); // พีตฺ ฐ๘น้มฆฐล

	// ฝบฦไภฬฝบ รฃฑโ, ฤณธฏลอภฬธง 4ฑภฺ ภฬวฯ ฟกทฏ, ฤณธฏลอ ธธต้ ผ๖ พ๘ภฝ.
	if ((strChaName.FindOneOf(" ") != -1) || (strChaName.GetLength() < 4)) 
	{
		nChaNum = -1; // ฤณธฏลอภฬธง ฟกทฏ
		nncfd.nResult = EM_CHA_NEW_FB_SUB_LENGTH; // ฑภฺผ๖ มฆวั
		SendClient(dwClient, &nncfd);
		return;
	}

	BOOL bFILTER0 = STRUTIL::CheckString( strChaName );
	BOOL bFILTER1 = CRanFilter::GetInstance().NameFilter( strChaName );
	if ( bFILTER0 || bFILTER1 )
	{
		nChaNum = -1; // ฤณธฏลอภฬธง ฟกทฏ
		nncfd.nResult = EM_CHA_NEW_FB_SUB_BAD_NAME; // ฑภฺผ๖ มฆวั
		SendClient(dwClient, &nncfd);
		return;
	}

	if ( nnc->fScaleRange < SCALERANGE_MIN || nnc->fScaleRange > SCALERANGE_MAX )
	{
		nChaNum = -1;
		nncfd.nResult = EM_CHA_NEW_FB_SUB_BAD_SCALE;
		SendClient(dwClient, &nncfd);
		return;
	}

#ifdef TH_PARAM	
	// ลยฑนพ๎ นฎภฺ มถวี รผลฉ 
	if ( !m_pCheckString ) return;

	if ( !m_pCheckString(strChaName) )
	{
		nChaNum = -1; // ฤณธฏลอภฬธง ฟกทฏ
		nncfd.nResult = EM_CHA_NEW_FB_SUB_THAICHAR_ERROR; // ฑภฺผ๖ มฆวั
		SendClient(dwClient, &nncfd);
		return;
	}
#endif

#ifdef VN_PARAM
	// บฃฦฎณฒ นฎภฺ มถวี รผลฉ 
	if( STRUTIL::CheckVietnamString( strChaName ) )
	{
		nChaNum = -1; // ฤณธฏลอภฬธง ฟกทฏ
		nncfd.nResult = EM_CHA_NEW_FB_SUB_VNCHAR_ERROR; // ฑภฺผ๖ มฆวั
		SendClient(dwClient, &nncfd);
		return;
	}

#endif 



	// ฑุฐญบฮ ปผบ ฐกดษ รผลฉ
	if( GLCI_EXTREME_M == nIndex )
	{
		// ผญน๖ฟก ภ๚ภๅตศ ฑุฐญบฮ ปผบ รผลฉ บฏผ๖ นพฦฟภฑโ	
		nExtremeM = m_pClientManager->GetExtremeM( dwClient );

		// ฑุฐญบฮ ณฒภฺ ปผบภป บาฐกวา ฐๆฟ์, nnc->wSex(ฟฉภฺ) = 0
		if( 0 >= nExtremeM )
		{
			nncfd.nResult = EM_CHA_NEW_FB_SUB_MAX;
			SendClient(dwClient, &nncfd);
			return;
		}

		// ฑุฐญบฮ ปผบ ฐกดษภป ผณมควัดู.
		nExtremeCheck = 1;
		m_pClientManager->SetExtremeCheckM( dwClient, nExtremeCheck );		
	}
	else if( GLCI_EXTREME_W == nIndex )
	{
		nExtremeW = m_pClientManager->GetExtremeW( dwClient );

		// ฑุฐญบฮ ฟฉภฺ ปผบภฬ บาฐกวา ฐๆฟ์, nnc->wSex(ณฒภฺ) = 1
		if( 0 >= nExtremeW )
		{
			nncfd.nResult = EM_CHA_NEW_FB_SUB_MAX;
			SendClient(dwClient, &nncfd);
			return;
		}

		// ฑุฐญบฮ ปผบ ฐกดษภป ผณมควัดู.
		nExtremeCheck = 1;
		m_pClientManager->SetExtremeCheckW( dwClient, nExtremeCheck );
	}

	//jdevtodo
	//enable later when new classes are ready
	if ( nIndex == GLCI_EXTREME_M || nIndex == GLCI_EXTREME_W ||

		nIndex == GLCI_ASSASSIN_M || nIndex == GLCI_ASSASSIN_W ||
		nIndex == GLCI_TRICKER_M || nIndex == GLCI_TRICKER_M )
	{
		nncfd.nResult = EM_CHA_NEW_FB_SUB_MAX;
		SendClient(dwClient, &nncfd);
		return;
	}


	if (m_bTestServer) // ลืฝบฦฎ ผญน๖ถ๓ธ้
	{
		m_pClientManager->SetChaTestRemain(dwClient, nncfd.wChaRemain-1);
	}
	else // มคฝฤ ผญน๖ ถ๓ธ้...
	{
		m_pClientManager->SetChaRemain(dwClient, nncfd.wChaRemain-1);
	}

	CCreateNewCharacter* pAction = new CCreateNewCharacter(
											nIndex, 
                                            m_pClientManager->GetUserNum(dwClient),
                                            m_nServerGroup,
                                            strChaName,
                                            nnc->wSchool,
                                            nnc->wHair,
                                            nnc->wFace,
											nnc->wHairColor,
											nnc->wSex,
											nnc->fScaleRange,
                                            dwClient,
                                            m_pClientManager->GetClientIP(dwClient),
                                            m_pClientManager->GetClientPort(dwClient) );
    COdbcManager::GetInstance()->AddJob( (CDbAction*) pAction );
}

void CAgentServer::MsgCreateCharacterBack(
	int nChaNum,
    DWORD dwClient,
    DWORD dwUserNum,
    const char* szUserIP,
    USHORT uPort )
{	
    NET_NEW_CHA_FB	nncfd;
    
    nncfd.nmg.nType = NET_MSG_CHA_NEW_FB;
	nncfd.nChaNum   = 0;

	WORD wChaRemain		= 0;
	int	 nExtremeM		= 0;
	int  nExtremeW		= 0;
	int	 nExtremeDBM	= 0;
	int  nExtremeDBW	= 0;
	int  nExtremeCheckM = 0;
	int  nExtremeCheckW = 0;
	
	if (nChaNum > 0) // ฤณธฏลอ ปผบ ผบฐ๘
	{
		nncfd.nChaNum = nChaNum;
		nncfd.nResult = EM_CHA_NEW_FB_SUB_OK;

		// ทฮม๗ป๓ภว ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ นพฦฟยดู.
		nExtremeM = m_pClientManager->GetExtremeM( dwClient );
		nExtremeW = m_pClientManager->GetExtremeW( dwClient );

		// DBฟฌป๊ป๓ภว ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ นพฦฟยดู.
		nExtremeDBM = m_pClientManager->GetExtremeDBM( dwClient );
		nExtremeDBW = m_pClientManager->GetExtremeDBW( dwClient );
		
		// ฑุฐญบฮ ปผบ ฐกดษภป ฐกมฎฟยดู.
		nExtremeCheckM = m_pClientManager->GetExtremeCheckM( dwClient );
		nExtremeCheckW = m_pClientManager->GetExtremeCheckW( dwClient );

		// ฑุฐญบฮ ณฒ/ฟฉ ภฯ ฐๆฟ์ 1ภป ปซฐชภป ผณมควัดู.
		if( EXTREME_OK == nExtremeCheckM )
		{			
			if(nExtremeDBW < 0)
			{
				nExtremeDBW += 1;
				nExtremeDBM -= 2;

				nExtremeM = nExtremeDBM;
				m_pClientManager->SetExtremeCreateDBM( dwClient, nExtremeDBM );
				m_pClientManager->SetExtremeCreateDBW( dwClient, nExtremeDBW );
				m_pClientManager->SetExtremeCreateM( dwClient, nExtremeM );
			}
			else
			{
				nExtremeM -= 1;
				nExtremeDBM -= 1;
				m_pClientManager->SetExtremeCreateM( dwClient, nExtremeM );				
				m_pClientManager->SetExtremeCreateDBM( dwClient, nExtremeDBM );
			}
			nExtremeCheckM = 0;
			m_pClientManager->SetExtremeCheckM( dwClient, nExtremeCheckM );
		}
		else if( EXTREME_OK == nExtremeCheckW )
		{
			if( nExtremeDBM < 0 )
			{
				nExtremeDBM += 1;
				nExtremeDBW -= 2;

				nExtremeW = nExtremeDBW;
				m_pClientManager->SetExtremeCreateDBM( dwClient, nExtremeDBM );
				m_pClientManager->SetExtremeCreateDBW( dwClient, nExtremeDBW );
				m_pClientManager->SetExtremeCreateW( dwClient, nExtremeW );
			}
			else
			{
				nExtremeW -= 1;
				nExtremeDBW -= 1;
				m_pClientManager->SetExtremeCreateW( dwClient, nExtremeW );				
				m_pClientManager->SetExtremeCreateDBW( dwClient, nExtremeDBW );
			}
			
			nExtremeCheckW = 0;
			m_pClientManager->SetExtremeCheckW( dwClient, nExtremeCheckW );
		}

		// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ณัฐมุดู.
		nncfd.nExtremeM = m_pClientManager->GetExtremeM( dwClient );
		nncfd.nExtremeW = m_pClientManager->GetExtremeW( dwClient );

		if (m_bTestServer) // ลืฝบฦฎ ผญน๖ถ๓ธ้
		{
            wChaRemain = m_pClientManager->GetChaTestRemain(dwClient);
            if (wChaRemain < 0 || wChaRemain > MAX_CHAR_LENGTH) 
                wChaRemain = 0;
            //m_pClientManager->SetChaTestRemain(dwClient, wChaRemain);
            nncfd.wChaRemain = wChaRemain;

			COdbcManager::GetInstance()->UserTestChaNumDecrease(dwUserNum);
		}
		else // มคฝฤ ผญน๖ ถ๓ธ้...
		{
            wChaRemain = m_pClientManager->GetChaRemain(dwClient);
            if (wChaRemain < 0 || wChaRemain > MAX_CHAR_LENGTH) 
                wChaRemain = 0;
            //m_pClientManager->SetChaRemain(dwClient, wChaRemain);
            nncfd.wChaRemain = wChaRemain;

			COdbcManager::GetInstance()->UserChaNumDecrease(dwUserNum);
		}
	}
	else
	{
		if (m_bTestServer) // ลืฝบฦฎ ผญน๖ถ๓ธ้
		{
			wChaRemain = m_pClientManager->GetChaTestRemain(dwClient);
			m_pClientManager->SetChaTestRemain(dwClient, wChaRemain+1);
		}
		else // มคฝฤ ผญน๖ ถ๓ธ้...
		{
			wChaRemain = m_pClientManager->GetChaRemain(dwClient);
			m_pClientManager->SetChaRemain(dwClient, wChaRemain+1);
		}

		if (nChaNum == DB_ERROR) // ฤณธฏลอ ปผบ(DB) ฟกทฏน฿ป...
		{    
			if (m_bTestServer) wChaRemain = m_pClientManager->GetChaTestRemain(dwClient);
			else               wChaRemain = m_pClientManager->GetChaRemain(dwClient);
			nncfd.wChaRemain = wChaRemain;
			nncfd.nResult    = EM_CHA_NEW_FB_SUB_DUP;
		}
		else if (nChaNum == DB_CHA_MAX) // ธธต้ผ๖ ภึดย ฤณธฏลอ ผภฺ รสฐ๚
		{
			if (m_bTestServer) wChaRemain = m_pClientManager->GetChaTestRemain(dwClient);
			else               wChaRemain = m_pClientManager->GetChaRemain(dwClient);
			nncfd.wChaRemain = wChaRemain;
			nncfd.nResult  = EM_CHA_NEW_FB_SUB_MAX;
		}
		else if (nChaNum == DB_CHA_DUF) // ฐฐภบ ภฬธงภป ฐกม๘ ฤณธฏลอ มธภ็
		{
			if (m_bTestServer) wChaRemain = m_pClientManager->GetChaTestRemain(dwClient);
			else               wChaRemain = m_pClientManager->GetChaRemain(dwClient);
			nncfd.wChaRemain = wChaRemain;
			nncfd.nResult  = EM_CHA_NEW_FB_SUB_DUP;
		}
		else // พหผ๖ พ๘ดย ฟกทฏ
		{
			if (m_bTestServer) wChaRemain = m_pClientManager->GetChaTestRemain(dwClient);
			else               wChaRemain = m_pClientManager->GetChaRemain(dwClient);
			nncfd.wChaRemain = wChaRemain;
			nncfd.nResult  = EM_CHA_NEW_FB_SUB_ERROR;
		}
	}

     // IP/PORT ฐก ตฟภฯวาถงธธ รณธฎ
	if ((strcmp(szUserIP, m_pClientManager->GetClientIP(dwClient)) == 0) &&
		(m_pClientManager->GetClientPort(dwClient) == uPort))
	{
	    SendClient(dwClient, &nncfd);
	    if (nChaNum > 0)
	    {
		    MsgSndChaBasicInfo(dwClient, nChaNum);
	    }
    }
}

void CAgentServer::MsgSndLoginInfoToField(DWORD dwClient)
{
	NET_LOGIN_FEEDBACK_DATA3 nlfd3;
	nlfd3.nmg.nType = NET_MSG_LOGIN_FB_SUB_OK_FIELD;
	nlfd3.nUserNum  = m_pClientManager->GetUserNum(dwClient);	
	::StringCchCopy(nlfd3.szUserid, 
		            USR_ID_LENGTH+1, 
		            m_pClientManager->GetUserID(dwClient));
	m_pClientManager->SendField(dwClient+m_nMaxClient, (LPVOID) &nlfd3);
	CConsoleMessage::GetInstance()->Write(_T("INFO:MsgSndLoginInfoToField %d, %s"),
										  nlfd3.nUserNum,
										  nlfd3.szUserid);
}

void CAgentServer::MsgFieldSvrOutFb(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID)
{
	// Preserve the feedback until the old dedicated socket epoch has drained.
	QueueOfflineFieldTransition(nmg,dwClientID,dwGaeaID);
}

void CAgentServer::MsgReBirthOutFb(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID)
{
	// Preserve the feedback until the old dedicated socket epoch has drained.
	QueueOfflineFieldTransition(nmg,dwClientID,dwGaeaID);
}

void CAgentServer::MsgReCallFb ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_RECALL_FB *pNetMsg = (GLMSG::SNETPC_REQ_RECALL_FB *) nmg;

	PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar ( dwGaeaID );
	if ( !pChar )										return;

	pChar->SetCurrentField ( pChar->m_dwCurFieldSvr, pNetMsg->sMAPID );
	if (pChar->m_dwUserID>=20050 && pChar->m_dwUserID<=20499 &&
		pNetMsg->emFB==EMREQ_RECALL_FB_OK)
		g_RanLifeRouteGrace[pChar->m_dwUserID]=
			RanLifeRouteGrace(pNetMsg->sMAPID.dwID,GetTickCount());

	SendClient ( pChar->m_dwClientID, nmg );
}

void CAgentServer::MsgTeleportFb ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_TELEPORT_FB *pNetMsg = (GLMSG::SNETPC_REQ_TELEPORT_FB *) nmg;

	PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar ( dwGaeaID );
	if ( !pChar )										return;

	pChar->SetCurrentField ( pChar->m_dwCurFieldSvr, pNetMsg->sMAPID );

	SendClient ( pChar->m_dwClientID, nmg );
}

void CAgentServer::MsgPremiumSetFb ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_INVEN_PREMIUMSET_FB *pNetMsg = (GLMSG::SNET_INVEN_PREMIUMSET_FB *) nmg;

	PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar ( dwGaeaID );
	if ( !pChar )										return;

	pChar->m_tPREMIUM = pNetMsg->tLMT;

	SendClient ( pChar->m_dwClientID, nmg );
}

void CAgentServer::MsgGmPkMode ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	int nUSERLVL = m_pClientManager->GetUserType ( dwClientID );

	if ( USER_GM1 <= UserPrivilegeRank(nUSERLVL) )
	{
		SendAllChannel ( nmg );
	}
}

void CAgentServer::MsgGmwherePcMap ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_GM_WHERE_PC_MAP *pNetMsg = (GLMSG::SNET_GM_WHERE_PC_MAP *) nmg;

	int nUSERLVL = m_pClientManager->GetUserType ( dwClientID );

	if ( USER_GM3 <= UserPrivilegeRank(nUSERLVL) )
	{
		PGLCHARAG pCHAR = GLAgentServer::GetInstance().GetCharID ( pNetMsg->dwCHARID );
		if ( pCHAR )
		{
			GLMSG::SNET_GM_WHERE_PC_MAP_FB NetMsgFB;
			NetMsgFB.dwChannel = (DWORD)pCHAR->m_nChannel;
			NetMsgFB.nidMAP = pCHAR->m_sCurMapID;
			SendClient ( dwClientID, &NetMsgFB );
		}
	}
}

void CAgentServer::MsgVietTimeReset ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
#if defined(VN_PARAM) //vietnamtest%%% && vietnamtest2
	GLMSG::SNETPC_VIETNAM_TIME_RESET* pNetMsg = (GLMSG::SNETPC_VIETNAM_TIME_RESET *) nmg;

	PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar(dwGaeaID);
	if( !pChar )	return;

	m_pClientManager->SetVTGameTime(dwClientID,0);
	m_pClientManager->SetLoginTime(dwClientID);
	
	pChar->m_sVietnamSystem.gameTime   = 0;
	pChar->m_sVietnamSystem.loginTime  = CTime::GetCurrentTime().GetTime();


	GLMSG::SNETPC_VIETNAM_TIME_REQ_FB NetMsgFB;
	NetMsgFB.gameTime  = pChar->m_sVietnamSystem.gameTime;
	NetMsgFB.loginTime = pChar->m_sVietnamSystem.loginTime;
	SendField( dwClientID, &NetMsgFB );
#endif

	return;
}

///////////////////////////////////////////////////////////////////////////////
// ฟฉธงนๆวะ PC วมทฮธ๐ผว พฦภฬล 'ฦใฦใ' ภฬบฅฦฎ
// PC นๆฟกผญ วฯท็ฟก วัป็ถ๗ภฬ วัน๘ธธ ฐกดษ
// nResult
// 1 : ภฬบฅฦฎ ภภธ๐ฐกดษ
// 2 : ภฬนฬ ภฬบฅฦฎฟก ภภธ๐ว฿ภฝ, วฯท็ฟก วัน๘ธธ ฐกดษ.
// 3 : ภภธ๐บาฐก PC นๆ IP พฦดิ
void CAgentServer::MsgLogPungPungCheckBack(int nResult, DWORD dwClient, const char* szUserIP, USHORT uPort)
{
    // IP/PORT ฐก ตฟภฯวาถงธธ รณธฎ
	if ((strcmp(szUserIP, m_pClientManager->GetClientIP(dwClient)) == 0) &&
		(m_pClientManager->GetClientPort(dwClient) == uPort))
	{
        int nPrize = 0; // ด็รทตศ ป๓วฐ.        
        // 1 น๘ ภภธ๐ฐกดษภฯถงธธ พฦภฬล ด็รทภป...
        if (nResult == 1)
        {
            // พฦภฬล ด็รทรณธฎ

            // ภภธ๐ว฿ภฝภป ทฮฑืทฮ ณฒฑไดู.
            CLogPungPungWrite* pAction = new CLogPungPungWrite(m_pClientManager->GetUserID(dwClient),
                                                               m_pClientManager->GetUserNum(dwClient),
                                                               nPrize, // ด็รทตศ ป๓วฐ
                                                               m_pClientManager->GetClientIP(dwClient));
            COdbcManager::GetInstance()->AddLogJob((CDbAction*) pAction);
        }
        else // 2, 3 น๘ภฯถงดย ฟภท๙ธฝรม๖ธฆ...
        {

        }        
    }
}

///////////////////////////////////////////////////////////////////////////////
// ถ๕ ผฑนฐฦใฦใ!! ภฬบฅฦฎ 
// nResult
// 1  1 ต๎ P-4 PC
// 2  2 ต๎ ศฟธฎฦ๙
// 3  3 ต๎ SONY ต๐ฤซ
// 4  4 ต๎ พฦภฬธฎน๖ MP วรทนภฬพ๎
// 5  5 ต๎ MAX นซบ๑ ฟตศญ ป๓วฐฑว 1 ธธฟ๘ฑว
// 6  6 ต๎ MBC Game ภฯภฯ นซทแ ป๓วฐฑว
// 7  ภฬนฬ บนฑวภป ภิทยวั ป็ฟ๋ภฺ
// 8  PC นๆ IP ฐก พฦดิ
// 9  ภฬนฬ ป็ฟ๋วั บนฑว
// 10 พหผ๖พ๘ดย ฟภท๙
void CAgentServer::MsgLogLotteryBack(int nResult, DWORD dwClient, const char* szUserIP, USHORT uPort)
{
    // IP/PORT ฐก ตฟภฯวาถงธธ รณธฎ
	if ((strcmp(szUserIP, m_pClientManager->GetClientIP(dwClient)) == 0) &&
		(m_pClientManager->GetClientPort(dwClient) == uPort))
	{
        NET_EVENT_LOTTERY_FB msg;
        msg.nResult = nResult;
        SendClient(dwClient, &msg);
    }
}

void CAgentServer::MsgApexData( MSG_LIST* pMsg )
{
	if (pMsg == NULL) return;

	DWORD dwClient = pMsg->dwClient;
	NET_APEX_DATA* msg = reinterpret_cast<NET_APEX_DATA*> (pMsg->Buffer);
	int nLength = msg->nmg.dwSize - sizeof(NET_MSG_GENERIC);
	APEX_SERVER::NoticeApexProxy_UserData( dwClient, msg->szData, nLength );
}

// Apex ภ๛ฟ๋( ศซฤแ )
void CAgentServer::MsgApexReturn( MSG_LIST* pMsg )
{
	if (pMsg == NULL) return;

	DWORD dwClient = pMsg->dwClient;
	NET_APEX_RETURN* msg = reinterpret_cast<NET_APEX_RETURN*> (pMsg->Buffer);
	APEX_SERVER::NoticeApexProxy_UserReturn( dwClient, msg->nReturn );
}


void CAgentServer::MsgTracingLogPrint( MSG_LIST* pMsg )
{
	if (pMsg == NULL) return;
#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
	NET_LOG_UPDATE_TRACINGCHAR* msg = reinterpret_cast<NET_LOG_UPDATE_TRACINGCHAR*> (pMsg->Buffer);
	int nTracing = CheckTracingUser( msg->szAccount, msg->nUserNum );
	if( nTracing == -1 ) return;
 	CDebugSet::ToTracingFile( m_vecTracingData[nTracing].strAccount.c_str(), msg->szLogMsg );
#endif
}

#include "OfflinePlayerAgentRuntime.inl"

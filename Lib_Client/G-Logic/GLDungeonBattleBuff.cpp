#include "stdafx.h"
#include "GLChar.h"
#include "GLGaeaServer.h"
#include "GLLandMan.h"
#include "GLSkill.h"
#include "GLMonsterHuntField.h"
#include "../../FeatureWork/AbyssInvasion/GLAbyssInvasionField.h"

namespace
{
    const GLDUNGEON_BUFF_CONFIG* DungeonBuffConfig(GLChar& actor, BYTE dungeon, SNATIVEID admission)
    {
        GLLandMan* land=actor.m_pLandMan;
        if (!land || !land->IsInstantMap() || land->m_bDungeonClosing ||
            actor.m_sMapID!=admission || land->GetMapID()!=admission) return NULL;
        if (dungeon==1)
        {
            const GLMonsterHuntField& event=GLMonsterHuntField::GetInstance();
            if (!event.IsEnabled() || !land->m_bMonsterHuntMap ||
                admission.wMainID!=event.m_sMap.wMainID || admission==event.m_sMap) return NULL;
            return &event.m_sDungeonBuffs;
        }
        if (dungeon==2 && land->m_bAbyssInvasionMap)
        {
            const GLAbyssInvasionField* room=GLAbyssInvasionFieldMan::GetInstance().FindRoom(admission);
            if (!room || !room->IsEnabled() || admission.wMainID!=room->m_sMap.wMainID ||
                admission==room->m_sMap) return NULL;
            const ABYSS_INVASION_ROOM_RUNTIME& state=room->GetRuntime();
            if (!state.bActive || state.emState!=ABYSS_INVASION_STATE_RUNNING ||
                state.sRoomMap!=admission) return NULL;
            return &room->m_sDungeonBuffs;
        }
        return NULL;
    }

    bool ValidDungeonBuff(const GLDUNGEON_BUFF_CONFIG::ENTRY& entry)
    {
        SNATIVEID skillID=entry.sidSkill; // Legacy IsValidNativeID is non-const.
        if (!entry.bEnabled || !skillID.IsValidNativeID() || entry.wLevel>=SKILL::MAX_LEVEL) return false;
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(entry.sidSkill);
        return skill && entry.wLevel<skill->m_sBASIC.dwMAXLEVEL;
    }
}

void GLChar::BroadcastDungeonBuffs(const char* reason)
{
    GLMSG::SNETPC_SYSTEMBUFF_BRD msg;
    msg.dwGaeaID=m_dwGaeaID;
    for (WORD i=0; i<SYSTEM_BUFF_SIZE; ++i) msg.sSYSTEM_BUFF[i].Assign(m_sSYSTEM_BUFF[i],i);
    SendMsgViewAround((NET_MSG_GENERIC*)&msg);
    m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&msg);
    CDebugSet::ToFileWithTime("_dungeonbuff.txt","Dungeon buffs char:%u map:%u,%u action:%s",
        m_dwCharID,m_sMapID.wMainID,m_sMapID.wSubID,reason);
}

void GLChar::AdmitDungeonBuffs(SNATIVEID roomMap, BYTE dungeon)
{
    // Called only after successful Agent-authorized admission/rejoin.
    if ((dungeon!=1 && dungeon!=2) || roomMap!=m_sMapID) return;
    if (m_sDungeonBuffState.sidAdmission!=roomMap || m_sDungeonBuffState.byDungeon!=dungeon)
        ClearDungeonBuffs();
    m_sDungeonBuffState.sidAdmission=roomMap;
    m_sDungeonBuffState.byDungeon=dungeon;
    // GetViewAround reapplies after the native map-join reset.
}

void GLChar::ClearDungeonBuffs(BOOL forgetAdmission)
{
    bool changed=false;
    for (WORD i=0; i<SYSTEM_BUFF_SIZE; ++i)
    {
        if (m_sDungeonBuffState.Owns(i,m_sSYSTEM_BUFF[i].sNATIVEID,m_sSYSTEM_BUFF[i].wLEVEL))
        {
            SystemBuffReset(i);
            changed=true;
        }
        else m_sDungeonBuffState.Invalidate(i);
    }
    if (forgetAdmission) m_sDungeonBuffState.Reset();
    if (changed) BroadcastDungeonBuffs("removed");
}

void GLChar::ReconcileDungeonBuffs()
{
    // A native return-to-death-location scroll bypasses the dungeon entry RPC.
    // Restore only a current Agent-admitted account/character pair, never a
    // visitor who merely happens to be standing in the same map or reused SID.
    if (!m_sDungeonBuffState.byDungeon && DungeonBuffConfig(*this,2,m_sMapID))
    {
        const GLAbyssInvasionField* room=GLAbyssInvasionFieldMan::GetInstance().FindRoom(m_sMapID);
        if (room && room->HasAdmittedMember(GetUserID(),m_dwCharID))
        {
            AdmitDungeonBuffs(m_sMapID,2);
            CDebugSet::ToFileWithTime("_dungeonbuff.txt",
                "Admission restored char:%u user:%u map:%u,%u source:current-room-roster",
                m_dwCharID,GetUserID(),m_sMapID.wMainID,m_sMapID.wSubID);
        }
    }
    if (!m_sDungeonBuffState.byDungeon) return;
    if (m_sMapID!=m_sDungeonBuffState.sidAdmission)
    {
        ClearDungeonBuffs();
        return;
    }
    const GLDUNGEON_BUFF_CONFIG* config= DungeonBuffConfig(*this,
        m_sDungeonBuffState.byDungeon,m_sDungeonBuffState.sidAdmission);
    if (!config || !config->bEnabled)
    {
        ClearDungeonBuffs(FALSE);
        return;
    }

    bool changed=false;
    for (WORD i=0; i<SYSTEM_BUFF_SIZE; ++i)
    {
        if (!m_sDungeonBuffState.Owns(i,m_sSYSTEM_BUFF[i].sNATIVEID,m_sSYSTEM_BUFF[i].wLEVEL))
        {
            m_sDungeonBuffState.Invalidate(i);
            continue;
        }
        bool wanted=false;
        for (int b=0; b<GLDUNGEON_BUFF_CONFIG::MAX_BUFFS; ++b)
        {
            const GLDUNGEON_BUFF_CONFIG::ENTRY& entry=config->sBuff[b];
            if (ValidDungeonBuff(entry) && entry.sidSkill==m_sSYSTEM_BUFF[i].sNATIVEID &&
                entry.wLevel==m_sSYSTEM_BUFF[i].wLEVEL) wanted=true;
        }
        if (!wanted) { SystemBuffReset(i); changed=true; }
    }
    // Never replace an existing system buff or claim an unowned identical one.
    // A full set simply retries after a native slot becomes available.
    if (m_sHP.wNow>0)
    {
        for (int b=0; b<GLDUNGEON_BUFF_CONFIG::MAX_BUFFS; ++b)
        {
            const GLDUNGEON_BUFF_CONFIG::ENTRY& entry=config->sBuff[b];
            if (!ValidDungeonBuff(entry)) continue;
            bool exists=false;
            WORD empty=SYSTEM_BUFF_SIZE;
            for (WORD i=0; i<SYSTEM_BUFF_SIZE; ++i)
            {
                if (m_sSYSTEM_BUFF[i].sNATIVEID==entry.sidSkill) exists=true;
                if (empty==SYSTEM_BUFF_SIZE && m_sSYSTEM_BUFF[i].sNATIVEID==SNATIVEID(false)) empty=i;
            }
            if (exists || empty==SYSTEM_BUFF_SIZE) continue;
            SystemBuffAdd(entry.sidSkill,entry.wLevel,empty);
            if (m_sSYSTEM_BUFF[empty].sNATIVEID==entry.sidSkill && m_sSYSTEM_BUFF[empty].wLEVEL==entry.wLevel)
            {
                m_sDungeonBuffState.Claim(empty,entry.sidSkill,entry.wLevel);
                changed=true;
            }
        }
    }
    // UPDATE_DATA runs immediately afterwards; never refill HP/MP/SP here.
    if (changed) BroadcastDungeonBuffs("updated");
}

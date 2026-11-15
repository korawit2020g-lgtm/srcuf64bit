#include "stdafx.h"
#include "RanLifeGMEvent.h"
#include "RanLifeGMEventPolicy.h"
#include "RanLifeHunterStateField.h"
#include "RanLifeMobSkillEffectProof.h"
#include "RanLifePartyBuffField.h"
#include "RanLifeConsumableField.h"
#include "RanLifeTownField.h"
#include "RanLifePilot.h"
#include "../../../Lib_Network/s_COdbcManager.h"
#include "../GLGaeaServer.h"
#include "../GLPVPTyrannyField.h"
#include "../GLPVPSchoolWarsField.h"
#include "../GLPVPCaptureTheFlagField.h"
#include "../GLPVPEmperiumField.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
namespace RanLife
{
namespace GMEventFieldDetail
{
    using namespace RanLifeGmEvent;
    const DWORD PROOF_TAG=0x474D4556U;
    enum Role { ROLE_ATTACK=1, ROLE_DEFEND, ROLE_DISRUPT, ROLE_HOLD };
    enum Aim { AIM_AUTO=0, AIM_ENEMY, AIM_TOWER, AIM_CRYSTAL };
    struct Target
    {
        DWORD crow,id,serial,generation; const void* pointer;D3DXVECTOR3 position;bool persistent;char lease[37];
        Target():crow(CROW_PC),id(GAEAID_NULL),serial(0),generation(0),pointer(NULL),position(0,0,0),persistent(false){lease[0]=0;}
    };
    struct Runtime
    {
        GLGaeaServer* field; const GLChar* actor;
        DWORD user,gaea,generation,map,action,kind,epoch,cast,skill,deadline,nextAction,pendingUntil;
        DWORD homeMap,homeRadius,exitTick;LONGLONG homeRevision;bool participated,exitPending;
        char lease[37]; WORD rank,count; bool owned,active,pending,entered;
        DWORD role,aim,skillTier,retreatUntil,retreatReadyAt,guild,school;
        DWORD schoolExitGate,gateExits,nextGateWarning;
        bool anchorSet,retreating,rallySet,deathRecorded,skillRebirth;
        D3DXVECTOR3 center,origin,angle,anchor,rally;
        Target primary,targets[EMTARGET_NET];
        Runtime():field(NULL),actor(NULL),user(0),gaea(GAEAID_NULL),generation(0),map(0),action(0),kind(0),
            epoch(1),cast(0),skill(0),deadline(0),nextAction(0),pendingUntil(0),homeMap(0),homeRadius(0),exitTick(0),
            homeRevision(0),participated(false),exitPending(false),rank(0),count(0),
            owned(false),active(false),pending(false),entered(false),role(ROLE_ATTACK),aim(AIM_AUTO),skillTier(0),
            retreatUntil(0),retreatReadyAt(0),guild(CLUB_NULL),school(0),schoolExitGate(UINT_MAX),
            gateExits(0),nextGateWarning(0),anchorSet(false),retreating(false),rallySet(false),deathRecorded(false),skillRebirth(false),
            center(0,0,0),origin(0,0,0),angle(0,0,0),anchor(0,0,0),rally(0,0,0){lease[0]=0;}
    };
    Runtime states[450];
    bool Due(DWORD now,DWORD due){return DWORD(now-due)<0x80000000U;}
    Event Resolve(GLGaeaServer& field,DWORD map)
    {
        SNATIVEID id;id.dwID=map;GLLandMan* land=field.GetByMapID(id);
        if(!land || !land->GetNavi() || land->IsInstantMap())return EVENT_NONE;
        if(land->m_bPVPTyrannyMap && GLPVPTyrannyField::GetInstance().m_sMap.dwID==map)return TYRANNY;
        if(land->m_bPVPSchoolWarsMap && GLPVPSchoolWarsField::GetInstance().m_sMap.dwID==map)return SCHOOL_WARS;
        if(land->m_bPVPCaptureTheFlagMap && GLPVPCaptureTheFlagField::GetInstance().m_sMap.dwID==map)return CAPTURE_FLAG;
        if(land->m_bPVPEmperiumMap && GLPVPEmperiumField::GetInstance().m_sMap.dwID==map)return EMPERIUM;
        return EVENT_NONE;
    }
    bool Battle(Event event)
    {
        switch(event){case TYRANNY:return GLPVPTyrannyField::GetInstance().IsBattle();
        case SCHOOL_WARS:return GLPVPSchoolWarsField::GetInstance().IsBattle();
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagField::GetInstance().IsBattle();
        case EMPERIUM:return GLPVPEmperiumField::GetInstance().IsBattle();default:return false;}
    }
    bool Reward(Event event)
    {
        switch(event){case TYRANNY:return GLPVPTyrannyField::GetInstance().IsReward();
        case SCHOOL_WARS:return GLPVPSchoolWarsField::GetInstance().IsReward();
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagField::GetInstance().IsReward();
        case EMPERIUM:return GLPVPEmperiumField::GetInstance().IsReward();default:return false;}
    }
    bool Ended(Event event)
    {
        switch(event){case TYRANNY:return GLPVPTyrannyField::GetInstance().IsEnded();
        case SCHOOL_WARS:return GLPVPSchoolWarsField::GetInstance().IsEnded();
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagField::GetInstance().IsEnded();
        case EMPERIUM:return GLPVPEmperiumField::GetInstance().IsEnded();default:return false;}
    }
    DWORD OutMap(Event event)
    {
        switch(event){case TYRANNY:return GLPVPTyrannyField::GetInstance().m_sOutMap.dwID;
        case SCHOOL_WARS:return GLPVPSchoolWarsField::GetInstance().m_sOutMap.dwID;
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagField::GetInstance().m_sOutMap.dwID;
        case EMPERIUM:return GLPVPEmperiumField::GetInstance().m_sOutMap.dwID;default:return 0xffffffffU;}
    }
    bool Registration(Event event)
    {
        switch(event){case TYRANNY:return GLPVPTyrannyField::GetInstance().IsRegister();
        case SCHOOL_WARS:return GLPVPSchoolWarsField::GetInstance().IsRegister();
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagField::GetInstance().IsRegister();
        case EMPERIUM:return GLPVPEmperiumField::GetInstance().IsRegister();default:return false;}
    }
    bool Participant(Event event,DWORD id)
    {
        switch(event){case TYRANNY:return GLPVPTyrannyField::GetInstance().PlayerDataGet(id)!=NULL;
        case SCHOOL_WARS:return GLPVPSchoolWarsField::GetInstance().PlayerDataGet(id)!=NULL;
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagField::GetInstance().PlayerDataGet(id)!=NULL;
        case EMPERIUM:return GLPVPEmperiumField::GetInstance().PlayerDataGet(id)!=NULL;default:return false;}
    }
    bool Identity(GLGaeaServer& field,const GLChar& actor)
    {
        const DWORD user=actor.GetRanLifeUserNum();
        return user>=20050U && user<=20499U && actor.IsServerAI() && actor.IsRanLifePersistent() &&
            actor.m_dwCharID==user && const_cast<GLChar&>(actor).GetUserID()==user && Lease(actor.GetRanLifeLeaseToken()) &&
            actor.GetRanLifeFieldServer()==&field && field.GetCharID(user)==&actor &&
            field.GetChar(actor.m_dwGaeaID)==&actor && HasHunterFieldStateBinding(actor) &&
            actor.m_pLandMan && field.GetByMapID(actor.m_sMapID)==actor.m_pLandMan;
    }
    Runtime* State(const GLChar& actor)
    {
        const DWORD user=actor.GetRanLifeUserNum();
        if(user<20050 || user>20499)return NULL;
        Runtime& state=states[user-20050];
        if(!state.owned || state.actor!=&actor || state.gaea!=actor.m_dwGaeaID ||
            state.generation!=HunterFieldStateGeneration(actor) || !Lease(actor.GetRanLifeLeaseToken()) ||
            strcmp(state.lease,actor.GetRanLifeLeaseToken()))return NULL;
        return &state;
    }
    bool GuildMember(GLGaeaServer& field,const GLChar& actor,DWORD guild,DWORD school)
    {
        GLCLUB* club=field.GetClubMan().GetClub(guild);
        return club && actor.m_dwGuild==guild && actor.m_wSchool==school &&
            club->IsMember(actor.m_dwCharID);
    }
    bool Active(GLGaeaServer& field,GLChar& actor,const Runtime& state)
    {
        const Event event=Resolve(field,state.map);
        return state.active && state.field==&field && Identity(field,actor) &&
            !field.IsReserveServerStop() && !field.m_bEmptyMsg && field.GetServerChannel()==0 &&
            actor.m_sMapID.dwID==state.map && Participant(event,actor.m_dwCharID) &&
            (state.guild==CLUB_NULL || GuildMember(field,actor,state.guild,state.school)) &&
            Battle(event) && actor.CanRunRanLifeTactical()!=FALSE && actor.IsValidBody() && actor.GetNowHP()>0;
    }
    float GroundDistanceSq(const D3DXVECTOR3& a,const D3DXVECTOR3& b)
    {
        const float x=a.x-b.x,z=a.z-b.z;
        return x*x+z*z;
    }
    float AnchorRange(const Runtime& state)
    {
        if(state.role==ROLE_DEFEND)return 380.0f;
        if(state.role==ROLE_HOLD)return 145.0f;
        return 0.0f;
    }
    bool InAnchorRange(const Runtime& state,const D3DXVECTOR3& position)
    {
        const float range=AnchorRange(state);
        return !range || (state.anchorSet && GroundDistanceSq(position,state.anchor)<=range*range);
    }
    bool AllowsPlayers(const Runtime& state)
    {
        return state.action==RanLifeGm::ACTION_EVENT_PVP ||
            (state.action==RanLifeGm::ACTION_EVENT_PLAN && (state.aim==AIM_AUTO || state.aim==AIM_ENEMY));
    }
    bool AllowsObjectives(const Runtime& state)
    {
        return state.action==RanLifeGm::ACTION_EVENT_OBJECTIVE ||
            (state.action==RanLifeGm::ACTION_EVENT_PLAN && state.aim!=AIM_ENEMY);
    }
    bool NativeEnemy(Event event,const GLChar& actor,const GLChar& target)
    {
        if(event==CAPTURE_FLAG)
        {
            GLPVPCaptureTheFlagField& flag=GLPVPCaptureTheFlagField::GetInstance();
            const CAPTURE_THE_FLAG_PLAYER_DATA* left=flag.PlayerDataGet(actor.m_dwCharID);
            const CAPTURE_THE_FLAG_PLAYER_DATA* right=flag.PlayerDataGet(target.m_dwCharID);
            return left && right && left->wInfoTeam<CAPTURE_THE_FLAG_TEAM_SIZE &&
                right->wInfoTeam<CAPTURE_THE_FLAG_TEAM_SIZE &&
                left->wInfoTeam==actor.m_wCaptureTheFlagTeam && right->wInfoTeam==target.m_wCaptureTheFlagTeam &&
                left->wInfoTeam!=right->wInfoTeam;
        }
        if(event==SCHOOL_WARS)
            return actor.m_wSchool<3 && target.m_wSchool<3 && actor.m_wSchool!=target.m_wSchool;
        if(event==TYRANNY || event==EMPERIUM)
            return actor.m_dwGuild!=CLUB_NULL && actor.m_dwGuild!=target.m_dwGuild;
        return false;
    }
    bool Candidate(GLGaeaServer& field,GLChar& actor,const Runtime& state,GLACTOR& target)
    {
        if(!Active(field,actor,state) || &target==&actor || !target.IsValidBody() || target.GetNowHP()==0 ||
            state.retreating || !InAnchorRange(state,actor.GetPosition()) ||
            !InAnchorRange(state,target.GetPosition()))return false;
        const Event event=Resolve(field,state.map);
        if(target.GetCrow()==CROW_PC)
        {
            if(!AllowsPlayers(state))return false;
            GLChar& pc=static_cast<GLChar&>(target);
            if(pc.IsRanLifePersistent() && (!HasHunterFieldStateBinding(pc) || !Lease(pc.GetRanLifeLeaseToken())))return false;
            return field.GetChar(pc.m_dwGaeaID)==&pc && field.GetCharID(pc.m_dwCharID)==&pc &&
                pc.m_pLandMan==actor.m_pLandMan && !pc.IsSTATE(EM_ACT_DIE) && !pc.IsSTATE(EM_REQ_LOGOUT) &&
                pc.IsSTATE(EM_GETVA_AFTER) && Participant(event,pc.m_dwCharID) &&
                (state.action!=RanLifeGm::ACTION_EVENT_PLAN || NativeEnemy(event,actor,pc)) &&
                actor.IsReActionable(&pc,true);
        }
        if(target.GetCrow()!=CROW_MOB || !AllowsObjectives(state))return false;
        GLCrow& mob=static_cast<GLCrow&>(target);
        if(!mob.m_dwRanLifeSerial || mob.m_pLandMan!=actor.m_pLandMan ||
            actor.m_pLandMan->GetCrow(mob.m_dwGlobID)!=&mob || !mob.m_pCrowData ||
            mob.IsIgnoreDamage() || !actor.IsReActionable(&mob,true))return false;
        const DWORD kind=state.action==RanLifeGm::ACTION_EVENT_PLAN ?
            (state.aim==AIM_AUTO ? 0 : state.aim-1) : state.kind;
        if(event==TYRANNY && (kind==0 || kind==1))
            return mob.m_pCrowData->m_emNPCType==EMNPC_TYPE_EVENT_TOWER && mob.m_wTyrannyOwner!=actor.m_wSchool;
        if(event==EMPERIUM && (kind==0 || kind==2))
            return mob.m_pCrowData->m_emNPCType==EMNPC_TYPE_EMPERIUM && actor.m_dwGuild!=CLUB_NULL &&
                field.GetClubMan().GetClub(actor.m_dwGuild)!=NULL && mob.m_dwEmperiumGuiID!=actor.m_dwGuild;
        return false;
    }
    bool CaptureTarget(GLGaeaServer& field,GLChar& actor,const Runtime& state,GLACTOR& target,Target& proof)
    {
        if(!Candidate(field,actor,state,target))return false;
        proof.crow=target.GetCrow();proof.id=target.GetCtrlID();proof.pointer=&target;proof.position=target.GetPosition();
        proof.serial=proof.crow==CROW_MOB?static_cast<GLCrow&>(target).m_dwRanLifeSerial:static_cast<GLChar&>(target).m_dwCharID;
        if(proof.crow==CROW_PC)
        {
            GLChar& pc=static_cast<GLChar&>(target);proof.persistent=pc.IsRanLifePersistent()!=FALSE;
            if(proof.persistent)
            {
                proof.generation=HunterFieldStateGeneration(pc);
                if(!proof.generation || !Lease(pc.GetRanLifeLeaseToken()))return false;
                memcpy(proof.lease,pc.GetRanLifeLeaseToken(),37);
            }
        }
        return proof.serial!=0;
    }
    GLACTOR* CurrentTarget(GLGaeaServer& field,GLChar& actor,const Runtime& state,const Target& proof)
    {
        GLACTOR* target=NULL;
        if(proof.crow==CROW_PC)target=field.GetChar(proof.id);
        else if(proof.crow==CROW_MOB && actor.m_pLandMan)target=actor.m_pLandMan->GetCrow(proof.id);
        if(!target || (proof.pointer && proof.pointer!=target) || !Candidate(field,actor,state,*target))return NULL;
        const DWORD serial=proof.crow==CROW_MOB?static_cast<GLCrow*>(target)->m_dwRanLifeSerial:static_cast<GLChar*>(target)->m_dwCharID;
        if(!serial || serial!=proof.serial)return NULL;
        if(proof.crow==CROW_PC)
        {
            GLChar& pc=*static_cast<GLChar*>(target);
            if((pc.IsRanLifePersistent()!=FALSE)!=proof.persistent)return NULL;
            if(proof.persistent && (!proof.generation || proof.generation!=HunterFieldStateGeneration(pc) ||
                !Lease(pc.GetRanLifeLeaseToken()) || strcmp(proof.lease,pc.GetRanLifeLeaseToken())))return NULL;
        }
        return target;
    }
    DxLandGate* EntryGate(GLLandMan& land,GLChar& actor,Event event)
    {
        DWORD gate=UINT_MAX;
        if(event==CAPTURE_FLAG)
        {
            CAPTURE_THE_FLAG_PLAYER_DATA* player=GLPVPCaptureTheFlagField::GetInstance().PlayerDataGet(actor.m_dwCharID);
            if(!player || player->wInfoTeam>=CAPTURE_THE_FLAG_TEAM_SIZE ||
                actor.m_wCaptureTheFlagTeam!=player->wInfoTeam)return NULL;
            gate=GLPVPCaptureTheFlagField::GetInstance().m_wTeamGate[player->wInfoTeam];
        }
        else
        {
            if(actor.m_wSchool>=3)return NULL;
            if(event==TYRANNY)gate=GLPVPTyrannyField::GetInstance().m_wSchoolGate[actor.m_wSchool];
            else if(event==SCHOOL_WARS)gate=GLPVPSchoolWarsField::GetInstance().m_wSchoolGate[actor.m_wSchool];
            else if(event==EMPERIUM)gate=GLPVPEmperiumField::GetInstance().m_wSchoolGate[actor.m_wSchool];
        }
        return gate!=UINT_MAX ? land.GetLandGateMan().FindLandGate(gate) : NULL;
    }
    D3DXVECTOR3 TeamAnchor(GLChar& actor,Event event)
    {
        DxLandGate* gate=actor.m_pLandMan ? EntryGate(*actor.m_pLandMan,actor,event) : NULL;
        return gate && gate->GetStartPNum() ? gate->GetGenPos(DxLandGate::GEN_FIRST) : actor.GetPosition();
    }
    bool InSafeArea(GLLandMan& land,const D3DXVECTOR3& position)
    {
        const SLEVEL_ETC_FUNC* etc=land.GetLevelEtcFunc();
        if(!etc || !etc->m_bUseFunction[EMETCFUNC_LANDEFFECT])return false;
        for(size_t i=0;i<etc->m_vecLandEffect.size();++i)
        {
            const SLANDEFFECT& effect=etc->m_vecLandEffect[i];
            if(effect.emLandEffectType==EMLANDEFFECT_SAFE_ZONE &&
                position.x>effect.vMinPos.x && position.x<effect.vMaxPos.x &&
                position.z>effect.vMinPos.y && position.z<effect.vMaxPos.y)return true;
        }
        return false;
    }

    unsigned ExitSlots(GLLandMan& land,DxLandGate& source,DWORD map,DWORD* slots)
    {
        if(!(source.GetFlags()&DxLandGate::GATE_OUT))return 0;
        unsigned count=0;
        for(DWORD i=0;i<DxLandGate::MAX_GATE_OUT;++i)
        {
            if(source.GetToMapID(i).dwID!=map || source.GetToGateID(i)==source.GetGateID())continue;
            DxLandGate* arrival=land.GetLandGateMan().FindLandGate(source.GetToGateID(i));
            if(!arrival || !arrival->GetStartPNum() || !arrival->GetStartPos())continue;

            // EntryLand rotates across all native start positions for this gate.
            bool valid=true;
            for(DWORD p=0;p<arrival->GetStartPNum();++p)
            {
                const D3DXVECTOR3& pos=arrival->GetStartPos()[p];
                if(!Point(pos.x,pos.y,pos.z).IsValid() || InSafeArea(land,pos))
                {valid=false;break;}
            }
            if(valid)slots[count++]=i;
        }
        return count;
    }

    bool LeaveSafeSpawn(GLGaeaServer& field,GLChar& actor,Runtime& state,Event event,DWORD now)
    {
        const DWORD first=SchoolExitGate(event,state.map,actor.m_wSchool,0);
        if(first==UINT_MAX)return false;
        const DWORD second=SchoolExitGate(event,state.map,actor.m_wSchool,1);
        GLLandMan& land=*actor.m_pLandMan;
        const bool safe=InSafeArea(land,actor.GetPosition());
        if(!safe && state.schoolExitGate==UINT_MAX)return false;
        if(actor.VALID_HOLD_ITEM() || actor.m_sTrade.Valid() || actor.m_sCONFTING.IsCONFRONTING())return true;

        DxLandGateMan& gates=land.GetLandGateMan();
        DxLandGate* detected=gates.DetectGate(actor.GetPosition());
        if(detected && (detected->GetGateID()==first ||
            (second!=UINT_MAX && detected->GetGateID()==second)))
        {
            DWORD slots[DxLandGate::MAX_GATE_OUT];
            const unsigned count=ExitSlots(land,*detected,state.map,slots);
            if(count)
            {
                // Spread the team over native destinations, including on respawn.
                const DWORD party=actor.GetPartyID();
                const DWORD seed=party!=PARTY_NULL ? party :
                    (state.user-RanLifeGm::EVENT_AI_FIRST)/(second==UINT_MAX?1:2)+state.gateExits;
                const DWORD slot=slots[seed%count];
                const DWORD destination=detected->GetToGateID(slot);
                actor.StopRanLifeCombat();
                if(field.EntryLand(actor.m_dwGaeaID,detected->GetGateID(),slot,FALSE))
                {
                    ++state.gateExits;
                    state.schoolExitGate=UINT_MAX;
                    state.primary=Target();
                    state.anchorSet=false;
                    state.rallySet=false;
                    state.retreating=false;
                    CConsoleMessage::GetInstance()->Write(
                        "RanLife event gate: user=%u map=%u school=%u gate=%u to=%u result=ok",
                        state.user,state.map,actor.m_wSchool,detected->GetGateID(),destination);
                    return true;
                }
            }
        }
        // Finish walking to a chosen portal even if its trigger starts beyond
        // the safe-zone boundary. A different combat path cannot adopt it.
        if(state.schoolExitGate!=UINT_MAX && actor.m_actorMove.PathIsActive())return true;
        state.schoolExitGate=UINT_MAX;
        if(!safe)return false;

        actor.StopRanLifeCombat();
        const DWORD party=actor.GetPartyID();
        const DWORD gateSeed=party!=PARTY_NULL ? party : state.user+state.gateExits;
        const bool preferSecond=second!=UINT_MAX && (gateSeed&1);
        const DWORD ordered[2]={preferSecond?second:first,preferSecond?first:second};
        for(unsigned i=0;i<2;++i)
        {
            if(ordered[i]==UINT_MAX)continue;
            DxLandGate* source=gates.FindLandGate(ordered[i]);
            if(!source || source==detected || !source->GetStartPos())continue;
            DWORD slots[DxLandGate::MAX_GATE_OUT];
            if(!ExitSlots(land,*source,state.map,slots))continue;

            const DWORD points=source->GetStartPNum();
            for(DWORD p=0;p<points;++p)
            {
                const DWORD index=(state.user+state.gateExits*7U+p)%points;
                const D3DXVECTOR3& pos=source->GetStartPos()[index];
                if(!Point(pos.x,pos.y,pos.z).IsValid() || gates.DetectGate(pos)!=source)continue;
                if(actor.BeginRanLifeTacticalMove(pos,TRUE))
                {
                    state.schoolExitGate=source->GetGateID();
                    return true;
                }
            }
        }
        state.nextAction=now+1500;
        if(!state.nextGateWarning || Due(now,state.nextGateWarning))
        {
            state.nextGateWarning=now+15000;
            CConsoleMessage::GetInstance()->Write(
                "RanLife event gate: user=%u map=%u school=%u result=no-reachable-exit",
                state.user,state.map,actor.m_wSchool);
        }
        return true;
    }

    bool EnterNative(GLGaeaServer& field,GLChar& actor,Runtime& state,Event event)
    {
        if(!state.active || !Battle(event) || !Participant(event,actor.m_dwCharID) || actor.IsSTATE(EM_ACT_DIE))return false;
        SNATIVEID map;map.dwID=state.map;GLLandMan* land=field.GetByMapID(map);if(!land)return false;
        DxLandGate* nativeGate=EntryGate(*land,actor,event);if(!nativeGate)return false;
        const D3DXVECTOR3 position=nativeGate->GetGenPos(DxLandGate::GEN_RENDUM);
        // These existing native methods enforce map admission, canonical recall,
        // view rebuild and Agent map acknowledgement. No raw actor teleport.
        if(event==TYRANNY)return field.TyrannyMoveMap(actor.m_dwCharID,map,position)!=FALSE;
        if(event==SCHOOL_WARS)return field.SchoolWarsMoveMap(actor.m_dwCharID,map,position)!=FALSE;
        if(event==CAPTURE_FLAG)return field.CaptureTheFlagMoveMap(actor.m_dwCharID,map,position)!=FALSE;
        if(event==EMPERIUM)return field.EmperiumMoveMap(actor.m_dwCharID,map,position)!=FALSE;
        return false;
    }
    void Revive(GLChar& actor,Event event)
    {
        // Real native controller performs gate selection and all revive checks.
        switch(event)
        {
        case TYRANNY:{GLMSG::SNETPC_TYRANNY_C2F_REVIVE_REQ msg;msg.dwCharID=actor.m_dwCharID;GLPVPTyrannyField::GetInstance().MsgProcess(&msg.nmg,actor.m_dwClientID,actor.m_dwGaeaID);break;}
        case SCHOOL_WARS:{GLMSG::SNETPC_SCHOOLWARS_C2F_REVIVE_REQ msg;msg.dwCharID=actor.m_dwCharID;GLPVPSchoolWarsField::GetInstance().MsgProcess(&msg.nmg,actor.m_dwClientID,actor.m_dwGaeaID);break;}
        case CAPTURE_FLAG:{GLMSG::SNETPC_CAPTURE_THE_FLAG_C2F_REVIVE_REQ msg;msg.dwCharID=actor.m_dwCharID;GLPVPCaptureTheFlagField::GetInstance().MsgProcess(&msg.nmg,actor.m_dwClientID,actor.m_dwGaeaID);break;}
        case EMPERIUM:{GLMSG::SNETPC_EMPERIUM_C2F_REVIVE_REQ msg;msg.dwCharID=actor.m_dwCharID;GLPVPEmperiumField::GetInstance().MsgProcess(&msg.nmg,actor.m_dwClientID,actor.m_dwGaeaID);break;}
        default:break;
        }
    }
    void SetOrder(GLChar& actor,Runtime& state,DWORD option)
    {
        actor.StopRanLifeCombat();
        state.action=RanLifeGm::ACTION_EVENT_PLAN;
        state.role=RanLifeGm::EventRole(option);
        state.aim=RanLifeGm::EventTarget(option);
        if(state.guild==CLUB_NULL)state.skillTier=RanLifeGm::EventSkillTier(option);
        else if(RanLifeGm::EventSkillTier(option))
            state.skillTier=(std::min)(RanLifeGm::EventSkillTier(option),DWORD(RanLifeGm::EVENT_GUILD_SKILL));
        state.primary=Target();
        state.anchorSet=false;
        state.retreating=false;
        state.retreatReadyAt=0;
        state.nextAction=GetTickCount();
    }
    float TargetScore(GLChar& actor,const Runtime& state,GLACTOR& target)
    {
        const D3DXVECTOR3 delta=target.GetPosition()-actor.GetPosition();
        const float distance=D3DXVec3LengthSq(&delta);
        if(state.action!=RanLifeGm::ACTION_EVENT_PLAN)return distance;
        if(state.role==ROLE_DISRUPT && target.GetCrow()==CROW_PC)
        {
            const DWORD maxHP=target.GetMaxHP();
            const float health=maxHP ? float(target.GetNowHP())/float(maxHP) : 1.0f;
            return distance*(0.30f+health);
        }
        if(state.role==ROLE_ATTACK && target.GetCrow()==CROW_MOB)return distance*0.65f;
        return distance;
    }
    bool Retreat(GLChar& actor,Runtime& state,Event event,DWORD now)
    {
        if(state.role!=ROLE_DISRUPT)return false;
        if(state.retreating && Due(now,state.retreatUntil))
        {
            state.retreating=false;
            if(actor.m_actorMove.PathIsActive())actor.StopRanLifeMove();
        }
        const DWORD maxHP=actor.GetMaxHP();
        if(!state.retreating && maxHP && actor.GetNowHP()<=maxHP*0.30f &&
            (!state.retreatReadyAt || Due(now,state.retreatReadyAt)))
        {
            actor.StopRanLifeCombat();
            state.primary=Target();
            state.retreating=true;
            state.retreatUntil=now+2500;
            state.retreatReadyAt=now+11000;
        }
        if(!state.retreating)return false;
        const D3DXVECTOR3 anchor=state.rallySet ? state.rally : TeamAnchor(actor,event);
        if(!actor.m_actorMove.PathIsActive() && GroundDistanceSq(anchor,actor.GetPosition())>55.0f*55.0f)
            actor.BeginRanLifeTacticalMove(anchor,TRUE);
        return true;
    }
    bool Report(char* out,size_t size,const char* text)
    {if(out && size){_snprintf(out,size-1,"%s",text);out[size-1]=0;}return false;}
}
bool GMEventOwnsActor(const GLChar& actor){return GMEventFieldDetail::State(actor)!=NULL;}
bool GMEventOffensiveSkillAllowed(const GLChar& actor,DWORD tier)
{
    const GMEventFieldDetail::Runtime* state=GMEventFieldDetail::State(actor);
    return state && (!state->skillTier || tier<=state->skillTier);
}
bool GMEventUsesGuildProfile(const GLChar& actor)
{
    const GMEventFieldDetail::Runtime* state=GMEventFieldDetail::State(actor);
    return state && state->guild!=CLUB_NULL;
}
bool GMEventAllowsSupport(const GLChar& original)
{
    using namespace GMEventFieldDetail;GLChar& actor=const_cast<GLChar&>(original);Runtime* state=State(actor);
    return state && state->field && Active(*state->field,actor,*state);
}
bool GMEventFieldDesiredMatches(GLGaeaServer& field,const GLChar& actor,DWORD map,DWORD radius,LONGLONG revision)
{
    using namespace GMEventFieldDetail;Runtime* state=State(actor);
    const HuntDeployment* deployed=field.GetRanLifeDeployment(actor.GetRanLifeUserNum());
    return state && state->field==&field && Identity(field,actor) && deployed && deployed->active &&
        state->homeMap==map && state->homeRadius==radius && state->homeRevision==revision && revision>0 &&
        deployed->map==map && deployed->radius==radius;
}
bool GMEventFieldReadyProof(GLGaeaServer& field,GLChar& actor,DWORD generation)
{
    using namespace GMEventFieldDetail;Runtime* state=State(actor);
    if(!generation || !state || state->field!=&field || state->generation!=generation ||
        HunterFieldStateGeneration(actor)!=generation || !Identity(field,actor) ||
        field.GetServerChannel()!=0 || field.IsReserveServerStop() || actor.IsSTATE(EM_REQ_LOGOUT) ||
        actor.m_sMapID.dwID!=state->map)return false;
    const HuntDeployment* deployed=field.GetRanLifeDeployment(actor.GetRanLifeUserNum());
    if(!deployed || !deployed->active || deployed->map!=state->homeMap || deployed->radius!=state->homeRadius)return false;
    const Event event=Resolve(field,state->map);
    if((Battle(event) || Reward(event)) && Participant(event,actor.m_dwCharID))
    {state->participated=true;return true;}
    // Native end clears membership before its exit queue drains. This is only
    // the already-proven old actor on its exact event map, never a new lease.
    if(Ended(event) && state->entered && state->participated)
    {
        const DWORD now=GetTickCount();if(!state->exitPending){state->exitPending=true;state->exitTick=now;}
        return DWORD(now-state->exitTick)<330000U;
    }
    return false;
}
bool GMEventNativeMapMoveAllowed(GLGaeaServer& field,GLChar& actor,DWORD eventMap,DWORD targetMap)
{
    using namespace GMEventFieldDetail;
    if(!actor.IsRanLifePersistent() || actor.GetRanLifeUserNum()<20050 || actor.GetRanLifeUserNum()>20499)return true;
    Runtime* state=State(actor);
    if(!state || state->field!=&field || state->map!=eventMap || !Identity(field,actor))return false;
    const Event event=Resolve(field,eventMap);
    if(targetMap==eventMap)return state->active && Battle(event) && Participant(event,actor.m_dwCharID);
    return (Reward(event) || Ended(event)) && targetMap==OutMap(event) && actor.m_sMapID.dwID==eventMap &&
        GMEventFieldReadyProof(field,actor,state->generation);
}
bool GMEventGuildMeetsMapRequirement(GLGaeaServer& field,GLChar& actor,
    DWORD targetMap,const SLEVEL_REQUIRE& requirement)
{
    using namespace GMEventFieldDetail;
    const Runtime* state=State(actor);
    if(!state || state->guild==CLUB_NULL || !state->active || state->map!=targetMap ||
        requirement.m_signLevel!=EMSIGN_SAMEHIGHER || field.GetServerChannel()!=0 ||
        !GuildMember(field,actor,state->guild,state->school) ||
        !GMEventNativeMapMoveAllowed(field,actor,state->map,targetMap))return false;
    const Event event=Resolve(field,targetMap);
    WORD eventMinimum=0;
    if(event==TYRANNY)eventMinimum=GLPVPTyrannyField::GetInstance().m_wLevelReq;
    else if(event==EMPERIUM)eventMinimum=GLPVPEmperiumField::GetInstance().m_wLevelReq;
    if(!eventMinimum || eventMinimum>=requirement.m_wLevel)return false;

    // The scheduled controller already accepted this exact guild AI. Use its
    // configured minimum while retaining the map's other admission checks.
    SLEVEL_REQUIRE adjusted=requirement;
    adjusted.m_wLevel=eventMinimum;
    return adjusted.ISCOMPLETE(&actor)==EMREQUIRE_COMPLETE;
}
bool GMEventTargetCandidate(GLGaeaServer& field,GLChar& actor,GLACTOR& target)
{
    GMEventFieldDetail::Runtime* state=GMEventFieldDetail::State(actor);
    return state && GMEventFieldDetail::Candidate(field,actor,*state,target);
}
void GMEventCancelSkill(GLChar& actor)
{
    GMEventFieldDetail::Runtime* state=GMEventFieldDetail::State(actor);if(!state)return;
    ++state->epoch;if(!state->epoch)++state->epoch;state->count=0;state->pending=false;
}
BOOL GMEventFieldCommand(GLGaeaServer& field,DWORD action,DWORD map,DWORD count,DWORD kind,
    char* report,size_t reportSize,DWORD firstIdentity,const DWORD* generations)
{
    using namespace GMEventFieldDetail;
    if(!RanLifeGm::IsEvent(action) || !RanLifeGm::Valid(action,map,count,kind) || field.GetServerChannel()!=0)
        return Report(report,reportSize,"event field invalid arguments or channel");
    const Event event=Resolve(field,map);
    if(event==EVENT_NONE)return Report(report,reportSize,"event field blocked: map/native flags/navmesh not local");
    const DWORD leader=RanLifeGm::EventGuildLeader(kind);
    DWORD guild=CLUB_NULL,school=0;
    if(leader && (action==RanLifeGm::ACTION_EVENT_PLAN || action==RanLifeGm::ACTION_EVENT_ORDER))
    {
        GLChar* master=field.GetCharID(leader);
        GLCLUB* club=master ? field.GetClubMan().GetClub(master->m_dwGuild) : NULL;
        if(!master || !Identity(field,*master) || !club || !club->IsMaster(leader) || !club->IsMember(leader))
            return Report(report,reportSize,"event guild blocked: AI guild master's Field membership is unavailable");
        guild=master->m_dwGuild;
        school=master->m_wSchool;
    }
    if(action==RanLifeGm::ACTION_EVENT_ORDER)
    {
        if(!Registration(event) && !Battle(event))
            return Report(report,reportSize,"event order blocked: no native registration or battle");
        if(!ProfileTarget(event,RanLifeGm::EventTarget(kind)))
            return Report(report,reportSize,"event order blocked: target is not supported by this event");
        DWORD changed=0;
        for(DWORD i=0;i<450;++i)
        {
            GLChar* actor=field.GetCharID(i+20050);
            Runtime& state=states[i];
            if(!actor || State(*actor)!=&state || state.field!=&field || state.map!=map || !state.active ||
                !Identity(field,*actor) || !RanLifeGm::MatchesEventProfile(kind,actor->GetLevel(),actor->m_wSchool) ||
                (leader && (state.guild!=guild || !GuildMember(field,*actor,guild,school))))
                continue;
            SetOrder(*actor,state,kind);++changed;
        }
        if(!changed)return Report(report,reportSize,"event order blocked: no active event AI matching school");
        if(report && reportSize){_snprintf(report,reportSize-1,"event order map=%u updated=%u role=%u target=%u skill-tier=%u",map,changed,
            RanLifeGm::EventRole(kind),RanLifeGm::EventTarget(kind),RanLifeGm::EventSkillTier(kind));report[reportSize-1]=0;}
        return TRUE;
    }
    if(!Start(action))
    {
        DWORD owned=0,active=0,inside=0,dead=0,waiting=0,casts=0,safe=0,gateExits=0;
        DWORD roles[ROLE_HOLD+1]={0};
        for(DWORD i=0;i<450;++i)
        {
            Runtime& state=states[i];GLChar* actor=field.GetCharID(i+20050);
            if(!actor || State(*actor)!=&state || state.field!=&field || state.map!=map)continue;
            ++owned;
            if(state.active)
            {
                ++active;
                if(state.role>=ROLE_ATTACK && state.role<=ROLE_HOLD)++roles[state.role];
            }
            if(actor->m_sMapID.dwID==map)
            {
                ++inside;
                if(actor->IsSafeZone())++safe;
            }
            else ++waiting;
            if(actor->IsSTATE(EM_ACT_DIE))++dead;
            casts+=state.cast;
            gateExits+=state.gateExits;
            if(action==RanLifeGm::ACTION_EVENT_STOP){state.active=false;actor->StopRanLifeCombat();}
        }
        if(report && reportSize){_snprintf(report,reportSize-1,
            "event map=%u owned=%u active=%u inside=%u waiting=%u dead=%u safe=%u gate-outs=%u casts=%u battle=%u attack=%u defend=%u disrupt=%u hold=%u%s",
            map,owned,active,inside,waiting,dead,safe,gateExits,casts,Battle(event)?1:0,roles[ROLE_ATTACK],roles[ROLE_DEFEND],
            roles[ROLE_DISRUPT],roles[ROLE_HOLD],action==RanLifeGm::ACTION_EVENT_STOP?" stopped":"");report[reportSize-1]=0;}
        return TRUE;
    }
    const bool profile=action==RanLifeGm::ACTION_EVENT_PLAN;
    DWORD selected[450];DWORD selectedCount=0;
    if(profile)
    {
        if(!generations || !ProfileTarget(event,RanLifeGm::EventTarget(kind)))
            return Report(report,reportSize,"event blocked: missing cohort proof or unsupported target");
        for(DWORD i=0;i<450;++i)if(generations[i])selected[selectedCount++]=i+20050;
    }
    else if(Cohort(firstIdentity,count))
        for(DWORD i=0;i<count;++i)selected[selectedCount++]=firstIdentity+i;
    if(selectedCount!=count || (!Registration(event) && !Battle(event)))
        return Report(report,reportSize,"event blocked: invalid cohort or registration state changed");
    // REGISTER may become BATTLE between Agent registration and this ordered
    // Field command. Existing real participant records permit that transition;
    // a fresh SchoolWars/CTF late join is still rejected by Agent.
    if(Battle(event) && (event==SCHOOL_WARS || event==CAPTURE_FLAG))
        for(DWORD i=0;i<count;++i)if(!Participant(event,selected[i]))
            return Report(report,reportSize,"event blocked: late join lacks native participant registration");
    if(action==RanLifeGm::ACTION_EVENT_OBJECTIVE && !Objective(event,kind))
        return Report(report,reportSize,"objective blocked: tower requires Tyranny; crystal requires Emperium");
    SRANLIFE_DBDESIRED snapshots[450];COdbcManager* db=COdbcManager::GetInstance();
    for(DWORD i=0;i<count;++i)
    {
        const DWORD user=selected[i];
        GLChar* actor=field.GetCharID(user);
        if(!actor || !Identity(field,*actor) || actor->m_sPMarket.IsOpen() || actor->m_sTrade.Valid() ||
            actor->IsSTATE(EM_REQ_LOGOUT) || !actor->IsSTATE(EM_GETVA_AFTER) ||
            (leader && !GuildMember(field,*actor,guild,school)) ||
            (profile && (HunterFieldStateGeneration(*actor)!=generations[user-20050] ||
                !RanLifeGm::MatchesEventProfile(kind,actor->GetLevel(),actor->m_wSchool))))
            return Report(report,reportSize,"event cohort changed: no actors armed; retry current ready cohort");
        const HuntDeployment* deployed=field.GetRanLifeDeployment(user);
        if(!db || db->GetRanLifeDesiredState(user,snapshots[i])!=DB_OK || !snapshots[i].bActive ||
            snapshots[i].dwMode!=1 || snapshots[i].dwUserNum!=user || snapshots[i].dwCharNum!=user ||
            snapshots[i].dwFieldServerID!=field.GetFieldSvrID() || snapshots[i].dwChannel!=DWORD(field.GetServerChannel()) ||
            snapshots[i].llRevision<=0 || !deployed || !deployed->active || deployed->map!=snapshots[i].dwMapID ||
            deployed->radius!=snapshots[i].dwRadius || deployed->radius<50 || deployed->radius>300)
            return Report(report,reportSize,"event blocked: durable hunt assignment changed or unavailable");
    }
    for(DWORD i=0;i<count;++i)
    {
        const DWORD user=selected[i];
        GLChar& actor=*field.GetCharID(user);
        field.ForgetRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
        Runtime& state=states[user-20050];const DWORD epoch=state.epoch+1;
        state=Runtime();state.field=&field;state.actor=&actor;state.user=actor.m_dwCharID;state.gaea=actor.m_dwGaeaID;
        state.generation=HunterFieldStateGeneration(actor);state.map=map;state.action=action;state.kind=kind;
        state.epoch=epoch?epoch:1;state.owned=state.active=true;state.entered=actor.m_sMapID.dwID==map;
        state.homeMap=snapshots[i].dwMapID;state.homeRadius=snapshots[i].dwRadius;state.homeRevision=snapshots[i].llRevision;
        state.participated=state.entered && Participant(event,actor.m_dwCharID) && (Battle(event) || Reward(event));
        memcpy(state.lease,actor.GetRanLifeLeaseToken(),37);
        state.guild=guild;
        state.school=school;
        if(profile)
        {
            state.role=RanLifeGm::EventRole(kind);
            state.aim=RanLifeGm::EventTarget(kind);
            state.skillTier=RanLifeGm::EventSkillTier(kind);
        }
    }
    if(report && reportSize){_snprintf(report,reportSize-1,"event armed=%u first=%u map=%u mode=%s role=%u target=%u skill-tier=%u; waiting native team/spawn",
        count,selected[0],map,profile?"PLAN":(action==RanLifeGm::ACTION_EVENT_PVP?"PVP":"OBJECTIVE"),
        profile?RanLifeGm::EventRole(kind):ROLE_ATTACK,profile?RanLifeGm::EventTarget(kind):kind,
        profile?RanLifeGm::EventSkillTier(kind):0);report[reportSize-1]=0;}
    return TRUE;
}
void GMEventRecordDeath(GLGaeaServer& field,GLChar& victim,const STARGETID& assault)
{
    using namespace GMEventFieldDetail;
    Runtime* state=State(victim);
    if(!state || state->field!=&field || state->deathRecorded ||
        victim.IsSTATE(EM_ACT_DIE) || victim.GetNowHP()!=0 || !Identity(field,victim) ||
        victim.m_sMapID.dwID!=state->map)return;
    const Event event=Resolve(field,state->map);
    if(!Battle(event) || !Participant(event,victim.m_dwCharID))return;

    GLChar* killer=NULL;
    if(assault.emCrow==CROW_PC)killer=field.GetChar(assault.dwID);
    else if(assault.emCrow==CROW_SUMMON)
    {
        PGLSUMMONFIELD summon=field.GetSummon(assault.dwID);
        if(summon)killer=summon->m_pOwner;
    }
    if(!killer || killer==&victim || killer->m_pLandMan!=victim.m_pLandMan ||
        field.GetCharID(killer->m_dwCharID)!=killer || !Participant(event,killer->m_dwCharID))return;
    if(killer->IsServerAI())
    {
        const Runtime* source=State(*killer);
        if(!source || source->field!=&field || source->map!=state->map ||
            !Identity(field,*killer))return;
    }
    state->deathRecorded=true;
    switch(event)
    {
    case TYRANNY:
        GLPVPTyrannyField::GetInstance().ScoreKill(victim.m_dwCharID,killer->m_dwCharID);
        GLPVPTyrannyField::GetInstance().AddCWRanking(killer->m_dwCharID,victim.m_dwCharID);
        break;
    case EMPERIUM:
        GLPVPEmperiumField::GetInstance().ScoreKill(victim.m_dwCharID,killer->m_dwCharID);
        GLPVPEmperiumField::GetInstance().AddCWRanking(killer->m_dwCharID,victim.m_dwCharID);
        break;
    case SCHOOL_WARS:
        GLPVPSchoolWarsField::GetInstance().ScoreKill(victim.m_dwCharID,killer->m_dwCharID);
        break;
    case CAPTURE_FLAG:
        GLPVPCaptureTheFlagField::GetInstance().ScoreKill(victim.m_dwCharID,killer->m_dwCharID);
        break;
    default:return;
    }
    // Use the same score, streak, guild, MMR and history methods as a native PC death.
    killer->DoActivityMapKill(victim.m_sMapID);
    killer->ReceivePKCombo(1);
    killer->PKIncreaseScore(victim.m_dwCharID);
    if(killer->m_dwGuild)killer->UpdateGuildPKScore(killer->m_dwGuild);
    victim.PKIncreaseDeath(killer->m_dwCharID);
    if(victim.m_dwGuild)victim.UpdateGuildPKDeath(victim.m_dwGuild);
    killer->UpdatePKRankingsScore(killer->m_dwCharID);
    victim.UpdatePKRankingsDeath(victim.m_dwCharID);
    killer->MMRIncreaseScore(killer->m_dwCharID,false);
    victim.MMRDecreaseScore(victim.m_dwCharID);
    field.PkRankAdd(victim.m_dwCharID,killer->m_dwCharID,false);
    CConsoleMessage::GetInstance()->Write("RanLife event score: killer=%u victim=%u map=%u result=native-kill",
        killer->m_dwCharID,victim.m_dwCharID,state->map);
}

void GMEventSetSkillRebirth(GLChar& actor,bool enabled)
{
    GMEventFieldDetail::Runtime* state=GMEventFieldDetail::State(actor);
    if(!state)return;
    state->skillRebirth=enabled;
    if(!enabled && actor.GetNowHP()>0 && !actor.IsSTATE(EM_ACT_DIE))state->deathRecorded=false;
}

bool GMEventFrameActor(GLGaeaServer& field,GLChar& actor,DWORD now)
{
    using namespace GMEventFieldDetail;
    Runtime* state=State(actor);if(!state || state->field!=&field)return false;
    if(!Identity(field,actor))return true;
    GMEventFieldReadyProof(field,actor,state->generation); // Preserve exact readiness while native end drains.
    const Event event=Resolve(field,state->map);
    if(actor.m_sMapID.dwID!=state->map)
    {
        if(state->entered || !state->active || (!Registration(event) && !Battle(event)))
        {actor.StopRanLifeCombat();state->owned=false;return false;}
        if(Due(now,state->nextAction))
        {state->nextAction=now+3000;EnterNative(field,actor,*state,event);}
        return true; // REGISTER waits for native scheduler; BATTLE retries its registered native gate.
    }
    state->entered=true;
    if((!Battle(event) && !Reward(event)) || !Participant(event,actor.m_dwCharID) ||
        (!state->active && !actor.IsSTATE(EM_ACT_DIE)))
    {if(actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL) || actor.m_actorMove.PathIsActive())actor.StopRanLifeCombat();return true;}
    if(!Due(now,state->nextAction))return true;
    state->nextAction=now+250;
    if(actor.IsSTATE(EM_ACT_DIE))
    {
        actor.StopRanLifeCombat();
        state->schoolExitGate=UINT_MAX;
        state->anchorSet=false;
        state->rallySet=false;
        state->retreating=false;
        Revive(actor,event);
        if(actor.GetNowHP()>0 && !actor.IsSTATE(EM_ACT_DIE))state->deathRecorded=false;
        state->nextAction=now+3000;
        return true;
    }
    if(!state->active || !Battle(event))
    {if(actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL) || actor.m_actorMove.PathIsActive())actor.StopRanLifeCombat();return true;}
    if(!Active(field,actor,*state))return true;
    state->deathRecorded=false;
    if(LeaveSafeSpawn(field,actor,*state,event,now))return true;
    if(!state->rallySet && SchoolExitGate(event,state->map,actor.m_wSchool,0)!=UINT_MAX)
    {
        state->rally=actor.GetPosition();
        state->rallySet=true;
    }
    const float anchorRange=AnchorRange(*state);
    if(anchorRange && !state->anchorSet)
    {
        state->anchor=actor.GetPosition();
        if(state->role==ROLE_DEFEND)
            state->anchor=state->rallySet ? state->rally : TeamAnchor(actor,event);
        state->anchorSet=true;
    }
    if(Retreat(actor,*state,event,now))return true;
    if(anchorRange && !InAnchorRange(*state,actor.GetPosition()))
    {
        if(!actor.m_actorMove.PathIsActive())
        {
            if(actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL))actor.StopRanLifeCombat();
            state->primary=Target();
            actor.BeginRanLifeTacticalMove(state->anchor,TRUE);
        }
        return true;
    }
    if(state->pending && !Due(now,state->pendingUntil))return true;
    if(actor.IsACTION(GLAT_SKILL))return true;
    if(actor.IsACTION(GLAT_IDLE) && !actor.m_actorMove.PathIsActive() && TryHunterF5BuffItem(actor,now))return true;
    if(((anchorRange && !(actor.m_emClass & GLCC_SHAMAN)) ? TryHunterPartyBuff(field,actor,now) :
        TryHunterPartySupport(field,actor,now)) || actor.TryRanLifeSelfBuff(now))return true;
    GLACTOR* target=CurrentTarget(field,actor,*state,state->primary);
    if(state->role==ROLE_ATTACK && actor.GetPartyID()!=PARTY_NULL)
    {
        GLPARTY_FIELD* party=field.GetParty(actor.GetPartyID());
        GLChar* leader=party && party->ISMEMBER(actor.m_dwGaeaID) &&
            party->ISMEMBER(party->GETMASTER()) ? field.GetChar(party->GETMASTER()) : NULL;
        Runtime* leaderState=leader && leader!=&actor ? State(*leader) : NULL;
        if(leaderState && leaderState->field==&field && leaderState->active &&
            leaderState->map==state->map && leaderState->guild==state->guild)
        {
            GLACTOR* shared=CurrentTarget(field,actor,*state,leaderState->primary);
            if(shared && shared!=target)
            {
                if(actor.m_actorMove.PathIsActive() || actor.IsACTION(GLAT_ATTACK))actor.StopRanLifeCombat();
                if(CaptureTarget(field,actor,*state,*shared,state->primary))target=shared;
            }
        }
    }
    if(!target)
    {
        if(state->primary.id!=GAEAID_NULL || actor.IsACTION(GLAT_ATTACK))actor.StopRanLifeCombat();
        state->primary=Target();
        if(actor.m_actorMove.PathIsActive())return true;
        float best=3.4e38f;
        if(AllowsPlayers(*state))
        {
            GLCHARNODE* node=actor.m_pLandMan->m_GlobPCList.m_pHead;
            for(DWORD scanned=0;node && scanned<field.GetMaxClient();node=node->pNext,++scanned)
            {
                GLChar* candidate=node->Data;if(!candidate || !Candidate(field,actor,*state,*candidate))continue;
                const float score=TargetScore(actor,*state,*candidate);
                if(score<best){best=score;target=candidate;}
            }
        }
        if(AllowsObjectives(*state) && Objective(event,0))
        {
            for(DWORD scanned=0;scanned<MAXCROW;++scanned)
            {
                GLCrow* candidate=actor.m_pLandMan->GetCrow(scanned);if(!candidate || !Candidate(field,actor,*state,*candidate))continue;
                const float score=TargetScore(actor,*state,*candidate);
                if(score<best){best=score;target=candidate;}
            }
        }
        if(!target || !CaptureTarget(field,actor,*state,*target,state->primary))
        {
            if(anchorRange && GroundDistanceSq(state->anchor,actor.GetPosition())>65.0f*65.0f)
                actor.BeginRanLifeTacticalMove(state->anchor,TRUE);
            if(state->action==RanLifeGm::ACTION_EVENT_PLAN)state->nextAction=now+750;
            return true;
        }
    }
    if(actor.IsACTION(GLAT_ATTACK))return true;
    bool canCast=false;
    const float range=GMEventApproachRange(actor,*target,canCast);
    const bool blocked=actor.m_pLandMan->IsLayerSimpleCollision(actor.GetPosition(),target->GetPosition())!=FALSE;
    const D3DXVECTOR3 offset=actor.GetPosition()-target->GetPosition();
    const float distance=D3DXVec3Length(&offset);
    if(canCast && !blocked)
    {
        if(actor.m_actorMove.PathIsActive())actor.StopRanLifeMove();
        if(actor.BeginRanLifeEventAttack(target->GetCrow(),target->GetCtrlID()))return true;
    }
    if(!blocked && distance<=range)
    {
        if(actor.m_actorMove.PathIsActive())actor.StopRanLifeMove();
        return true;
    }
    if(actor.m_actorMove.PathIsActive() || range<=0.0f)return true;
    D3DXVECTOR3 destination=target->GetPosition();
    D3DXVECTOR3 fallback=destination;
    D3DXVECTOR3 direction=actor.GetPosition()-destination;direction.y=0;
    const float length=D3DXVec3Length(&direction);
    if(length>0.01f)
    {
        // A blocked sight line follows navigation until a legal cast opens.
        // With clear sight, stop inside the selected skill's native range.
        const float height=offset.y;
        const float horizontal=range*range-height*height;
        const float stop=blocked || horizontal<=0.0f ? 0.0f : sqrtf(horizontal);
        // Vary each party member's final approach while retaining the same target.
        const float angle=(float(int(state->user%9U)-4))*0.08f;
        const float sine=sinf(angle),cosine=cosf(angle);
        const float dx=direction.x/length,dz=direction.z/length;
        destination.x+=(dx*cosine-dz*sine)*stop;
        destination.z+=(dx*sine+dz*cosine)*stop;
        fallback.x+=dx*stop;
        fallback.z+=dz*stop;
    }
    if(InAnchorRange(*state,destination) && actor.BeginRanLifeTacticalMove(destination,TRUE))return true;
    if(InAnchorRange(*state,fallback))actor.BeginRanLifeTacticalMove(fallback,TRUE);
    return true;
}
bool GMEventArmSkill(GLChar& actor,DWORD skill,WORD rank,WORD count,const void* rawTargets,const D3DXVECTOR3& center)
{
    using namespace GMEventFieldDetail;
    Runtime* state=State(actor);if(!state || !state->field || !rawTargets || !count || count>EMTARGET_NET ||
        !Active(*state->field,actor,*state))return false;
    const STARID* targets=static_cast<const STARID*>(rawTargets);
    Target captured[EMTARGET_NET];
    for(WORD i=0;i<count;++i)
    {
        STARGETID id(targets[i].GETCROW(),targets[i].GETID());
        GLACTOR* target=state->field->GetTarget(actor.m_pLandMan,id);
        if(!target || !CaptureTarget(*state->field,actor,*state,*target,captured[i]))return false;
        for(WORD j=0;j<i;++j)if(captured[j].crow==captured[i].crow && captured[j].id==captured[i].id)return false;
    }
    for(WORD i=0;i<count;++i)state->targets[i]=captured[i];
    state->center=center;state->origin=actor.GetPosition();
    if(count){STARGETID primary(targets[0].GETCROW(),targets[0].GETID());GLACTOR* target=state->field->GetTarget(actor.m_pLandMan,primary);
        if(target)state->origin=target->GetPosition();}
    state->angle=state->origin-actor.GetPosition();
    state->skill=skill;state->rank=rank;state->count=count;state->deadline=GetTickCount()+30000;
    ++state->cast;if(!state->cast)++state->cast;return true;
}
bool GMEventAllowsHit(GLGaeaServer& field,const GLChar& original,DWORD mobID)
{
    using namespace GMEventFieldDetail;
    GLChar& actor=const_cast<GLChar&>(original);Runtime* state=State(actor);
    if(!state || !Active(field,actor,*state))return false;
    if(mobID!=GAEAID_NULL)return state->primary.crow==CROW_MOB && state->primary.id==mobID && CurrentTarget(field,actor,*state,state->primary);
    if(actor.IsACTION(GLAT_SKILL))
    {
        if(Due(GetTickCount(),state->deadline))return false;
        for(WORD i=0;i<state->count;++i)if(CurrentTarget(field,actor,*state,state->targets[i]))return true;
        return false;
    }
    const STARGETID& target=actor.GetTargetID();
    return state->primary.crow==DWORD(target.emCrow) && state->primary.id==target.dwID && CurrentTarget(field,actor,*state,state->primary);
}
bool GMEventSkillOrigin(GLChar& actor,DWORD skill,WORD rank,D3DXVECTOR3& origin,D3DXVECTOR3& angle)
{
    using namespace GMEventFieldDetail;Runtime* state=State(actor);
    if(!state || !state->field || state->skill!=skill || state->rank!=rank || !state->count ||
        Due(GetTickCount(),state->deadline) || !Active(*state->field,actor,*state))return false;
    origin=state->origin;angle=state->angle;return true;
}
bool GMEventSkillTarget(GLGaeaServer& field,GLChar& actor,DWORD skill,WORD rank,GLACTOR& target,WORD index)
{
    using namespace GMEventFieldDetail;Runtime* state=State(actor);
    return state && state->skill==skill && state->rank==rank && index<state->count &&
        !Due(GetTickCount(),state->deadline) && CurrentTarget(field,actor,*state,state->targets[index])==&target;
}

bool GMEventConfirmSkill(GLChar& actor,DWORD skill,WORD rank,WORD count,const void* raw)
{
    using namespace GMEventFieldDetail;Runtime* state=State(actor);
    if(!state || !state->field || !raw || !count || count>state->count || state->skill!=skill || state->rank!=rank ||
        !Active(*state->field,actor,*state))return false;
    const STARID* targets=static_cast<const STARID*>(raw);Target accepted[EMTARGET_NET];
    for(WORD i=0;i<count;++i)
    {
        bool found=false;
        for(WORD j=0;j<state->count;++j)if(state->targets[j].crow==DWORD(targets[i].GETCROW()) && state->targets[j].id==targets[i].GETID())
        {accepted[i]=state->targets[j];found=true;break;}
        if(!found)return false;
        for(WORD j=0;j<i;++j)if(accepted[i].crow==accepted[j].crow && accepted[i].id==accepted[j].id)return false;
    }
    for(WORD i=0;i<count;++i)state->targets[i]=accepted[i];state->count=count;
    state->origin=accepted[0].position;state->angle=state->origin-actor.GetPosition();return true;
}
bool GMEventNativeRebirth(GLGaeaServer& field,GLChar& actor,DWORD map,DWORD gate)
{
    using namespace GMEventFieldDetail;Runtime* state=State(actor);
    if(!state || state->field!=&field || !Identity(field,actor) || state->map!=map || actor.m_sMapID.dwID!=map ||
        !actor.IsSTATE(EM_ACT_DIE) || field.IsReserveServerStop())return false;
    const Event event=Resolve(field,map);if((!Battle(event) && !Reward(event)) || !Participant(event,actor.m_dwCharID))return false;
    // Only the native DoRevive2Skill stack sets this short-lived permit.
    if(gate==UINT_MAX && state->skillRebirth)return true;
    if(event==CAPTURE_FLAG)
    {
        const WORD team=actor.m_wCaptureTheFlagTeam;
        return team<CAPTURE_THE_FLAG_TEAM_SIZE && gate==GLPVPCaptureTheFlagField::GetInstance().m_wTeamGate[team];
    }
    if(actor.m_wSchool>=3)return false;
    if(event==TYRANNY)return gate==GLPVPTyrannyField::GetInstance().m_wSchoolGate[actor.m_wSchool];
    if(event==SCHOOL_WARS)return gate==GLPVPSchoolWarsField::GetInstance().m_wSchoolGate[actor.m_wSchool];
    if(event==EMPERIUM)return gate==GLPVPEmperiumField::GetInstance().m_wSchoolGate[actor.m_wSchool];
    return false;
}
namespace GMEventFieldDetail
{
    bool EnemyEffect(GLGaeaServer& field,const STARGETID& source,const STARGETID& target,DWORD skill)
    {
        GLChar* actor=source.emCrow==CROW_PC?field.GetChar(source.dwID):NULL;
        if(!actor || !State(*actor) || (target.emCrow!=CROW_PC && target.emCrow!=CROW_MOB))return false;
        SNATIVEID id;id.dwID=skill;
        if(id==NATIVEID_NULL())return target.emCrow!=CROW_PC || target.dwID!=source.dwID;
        const GLSKILL* data=GLSkillMan::GetInstance().GetData(id);
        return data && data->m_sBASIC.emIMPACT_SIDE==SIDE_ENEMY;
    }
    void Copy(float* out,const D3DXVECTOR3& in){out[0]=in.x;out[1]=in.y;out[2]=in.z;}
    bool CaptureEffect(GLGaeaServer& field,GLLandMan& land,const STARGETID& source,
        const STARGETID& target,DWORD skill,WORD rank,float delay,MobSkillEffectProof& proof)
    {
        if(!EnemyEffect(field,source,target,skill))return false;
        proof=MobSkillEffectProof();proof.required=true;proof.huntEpoch=PROOF_TAG;
        GLChar* actor=field.GetChar(source.dwID);Runtime* state=actor?State(*actor):NULL;
        if(!state || !Active(field,*actor,*state) || actor->m_pLandMan!=&land ||
            delay!=delay || delay<0 || delay>30.0f)return true;
        Target captured;WORD index=0;bool found=false;
        SNATIVEID native;native.dwID=skill;
        if(native==NATIVEID_NULL())
        {captured=state->primary;found=captured.crow==DWORD(target.emCrow) && captured.id==target.dwID;}
        else
        {
            if(state->skill!=skill || state->rank!=rank || Due(GetTickCount(),state->deadline))return true;
            for(WORD i=0;i<state->count;++i)if(state->targets[i].crow==DWORD(target.emCrow) && state->targets[i].id==target.dwID)
            {captured=state->targets[i];index=i;found=true;break;}
        }
        if(!found || !CurrentTarget(field,*actor,*state,captured))return true;
        proof.valid=true;proof.source=actor;proof.user=actor->m_dwCharID;proof.gaea=actor->m_dwGaeaID;
        proof.generation=state->generation;proof.map=state->map;proof.cancelEpoch=state->epoch;
        proof.cast=state->cast;proof.radius=target.emCrow;proof.target=target.dwID;proof.serial=captured.serial;
        proof.skill=skill;proof.rank=rank;proof.index=index;proof.deadline=GetTickCount()+DWORD(delay*1000.0f)+10000;
        memcpy(proof.lease,state->lease,37);Copy(proof.origin,state->origin);Copy(proof.angle,state->angle);Copy(proof.center,state->center);
        if(delay>0)
        {
            const DWORD due=GetTickCount()+DWORD(ceil(double(delay)*1000.0))+250;
            if(!state->pending || Due(GetTickCount(),state->pendingUntil) || DWORD(due-state->pendingUntil)<0x80000000U)state->pendingUntil=due;
            state->pending=true;
        }
        return true;
    }
    bool VerifyEffect(GLGaeaServer& field,GLLandMan& land,const STARGETID& source,
        const STARGETID& target,DWORD skill,WORD rank,const MobSkillEffectProof& proof,bool& handled)
    {
        handled=proof.huntEpoch==PROOF_TAG || EnemyEffect(field,source,target,skill);
        if(!handled)return true;
        if(!proof.required || !proof.valid || proof.huntEpoch!=PROOF_TAG || source.emCrow!=CROW_PC ||
            source.dwID!=proof.gaea || target.dwID!=proof.target || DWORD(target.emCrow)!=proof.radius ||
            skill!=proof.skill || rank!=proof.rank || proof.index>=EMTARGET_NET || Due(GetTickCount(),proof.deadline))return false;
        GLChar* actor=field.GetChar(source.dwID);Runtime* state=actor?State(*actor):NULL;
        if(!state || actor!=proof.source || actor->m_dwCharID!=proof.user || actor->m_pLandMan!=&land ||
            !Active(field,*actor,*state) || state->generation!=proof.generation || state->map!=proof.map ||
            state->epoch!=proof.cancelEpoch || strcmp(state->lease,proof.lease))return false;
        Target captured;captured.crow=target.emCrow;captured.id=target.dwID;captured.serial=proof.serial;
        SNATIVEID native;native.dwID=skill;
        if(target.emCrow==CROW_PC)
        {
            // Exact target-AI lease/generation lives in this cast-local server
            // Target array. A newer cast may not adopt an older PC effect.
            if(native==NATIVEID_NULL())captured=state->primary;
            else
            {
                if(state->cast!=proof.cast || proof.index>=state->count)return false;
                captured=state->targets[proof.index];
            }
            if(captured.crow!=CROW_PC || captured.id!=target.dwID || captured.serial!=proof.serial)return false;
        }
        GLACTOR* victim=CurrentTarget(field,*actor,*state,captured);if(!victim)return false;
        if(native==NATIVEID_NULL())return true;
        const GLSKILL* data=GLSkillMan::GetInstance().GetData(native);const SCHARSKILL* learned=actor->GETLEARNED_SKILL(native);
        if(!data || !learned || learned->wLevel!=rank || rank>=SKILL::MAX_LEVEL || rank>=data->m_sBASIC.dwMAXLEVEL ||
            data->m_sBASIC.emIMPACT_SIDE!=SIDE_ENEMY)return false;
        const D3DXVECTOR3 origin(proof.origin[0],proof.origin[1],proof.origin[2]);
        const D3DXVECTOR3 angle(proof.angle[0],proof.angle[1],proof.angle[2]);
        const D3DXVECTOR3 center(proof.center[0],proof.center[1],proof.center[2]);
        return actor->IsRanLifeMobSkillTargetInRange(data,rank,victim,proof.index,origin,angle,center);
    }
}
bool GMEventCaptureEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACT& effect)
{
    GLChar* actor=effect.sID.emCrow==CROW_PC?field.GetChar(effect.sID.dwID):NULL;
    GMEventFieldDetail::Runtime* state=actor?GMEventFieldDetail::State(*actor):NULL;
    return GMEventFieldDetail::CaptureEffect(field,land,effect.sID,effect.sID_TAR,effect.sDamageSkill.dwID,
        state?state->rank:0,effect.fDELAY,effect.ranLifeMobProof);
}
bool GMEventCaptureEffectEx(GLGaeaServer& field,GLLandMan& land,SSKILLACTEX& effect)
{return GMEventFieldDetail::CaptureEffect(field,land,effect.sID,effect.sID_TAR,effect.idSKILL.dwID,effect.wSKILL_LVL,effect.fDELAY,effect.ranLifeMobProof);}
bool GMEventVerifyEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACT& effect,bool& handled)
{return GMEventFieldDetail::VerifyEffect(field,land,effect.sID,effect.sID_TAR,effect.sDamageSkill.dwID,effect.ranLifeMobProof.rank,effect.ranLifeMobProof,handled);}
bool GMEventVerifyEffectEx(GLGaeaServer& field,GLLandMan& land,const SSKILLACTEX& effect,bool& handled)
{return GMEventFieldDetail::VerifyEffect(field,land,effect.sID,effect.sID_TAR,effect.idSKILL.dwID,effect.wSKILL_LVL,effect.ranLifeMobProof,handled);}
}

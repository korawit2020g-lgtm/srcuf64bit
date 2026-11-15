from pathlib import Path
root=Path(r'F:\srcuf64bit')
def change(relative, operations):
    path=root/relative; data=path.read_bytes()
    newline='\r\n' if b'\r\n' in data else '\n'
    for before,after,count in operations:
        a=before.replace('\n',newline).encode('ascii'); b=after.replace('\n',newline).encode('ascii')
        assert data.count(a)==count,(relative,before[:100],data.count(a))
        data=data.replace(a,b)
    path.write_bytes(data)

finish='''namespace RanLifeGmControl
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

'''
advanced='''        if (validControl)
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
                if (!RanLife::GMEventAgentPreflight(*this,m_RanLifeVirtualSessions,pAdmin,request->dwAction,
                    map.dwID,request->dwCount,request->dwRadius,report,sizeof(report),&firstIdentity))
                { SendRanLifeGmText(*this,dwClient,report); return NET_OK; }
                if (report[0]) SendRanLifeGmText(*this,dwClient,report);
            }
        }

'''
arm='''        if (request->dwAction==RanLifeGm::ACTION_GUILD_CREATE)
        {
            char report[RanLifeGm::DETAIL_BYTES]={0};
            PGLCHARAG leader=GLAgentServer::GetInstance().GetCharID(request->dwTemplateCharID);
            if (!RanLifeGMGuild::Arm(*this,m_RanLifeVirtualSessions,leader,fieldRequest.dwOperationID,
                dwGaeaID,report,sizeof(report)))
            { SendRanLifeGmText(*this,dwClient,report); return NET_OK; }
        }

'''
change('Lib_Network/s_CAgentServerMsg.cpp',[
 ('#include "s_CRanLifeVirtualMsg.h"','#include "s_CRanLifeVirtualMsg.h"\n#include "../Lib_Client/G-Logic/RanLife/RanLifeGMControlMessages.h"\n#include "../Lib_Client/G-Logic/RanLife/RanLifeGMEvent.h"\n#include "../Lib_Client/G-Logic/RanLife/RanLifeGMGuildControl.h"',1),
 ('bool RanLife::HunterFieldStateAway(UInt32 user,UInt32 generation)',finish+'bool RanLife::HunterFieldStateAway(UInt32 user,UInt32 generation)',1),
 ('\tif (!pMsg->bLocalOrigin && OfflinePlayerBlocks(pMsg->dwClient)) return NET_OK;',
  '\tif (!pMsg->bLocalOrigin && OfflinePlayerBlocks(pMsg->dwClient)) return NET_OK;\n\tif (nmg->nType==NET_MSG_GCTRL_CLUB_NEW_DB2AGT &&\n\t\t(!pMsg->bLocalOrigin || nmg->dwSize!=sizeof(GLMSG::SNET_CLUB_NEW_DB2AGT))) return NET_ERROR;',1),
 ('\t\tif ((!validCreate && !validCreateAuto && !validStart && !validSimple && !validList && !validScoped) ||',
  '\t\tconst bool validControl=RanLifeGm::Valid(request->dwAction,request->dwTemplateCharID,request->dwCount,request->dwRadius);\n\t\tif ((!validCreate && !validCreateAuto && !validStart && !validSimple && !validList && !validScoped && !validControl) ||',1),
 ('\t\tGLMSG::SNET_GM_RANLIFE_A2F fieldRequest;',advanced+'\t\tGLMSG::SNET_GM_RANLIFE_A2F fieldRequest;',1),
 ('\t\tSRANLIFE_GM_PENDING state;\n\t\tstate.dwOperationID = fieldRequest.dwOperationID;',arm+'\t\tSRANLIFE_GM_PENDING state;\n\t\tstate.dwOperationID = fieldRequest.dwOperationID;',1),
 ('const int commandSend=validScoped ? SendFieldSvr((int)targetField,&fieldRequest,pAdmin->m_nChannel) :',
  'const int commandSend=(validScoped || validControl) ? SendFieldSvr((int)targetField,&fieldRequest,pAdmin->m_nChannel) :',1),
 ('\t\tif (pMsg->bLocalOrigin ||\n\t\t\tnmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_F2A) || !fieldSource)',
  '\t\tconst bool detailReply=nmg->dwSize==sizeof(RanLifeGm::Reply);\n\t\tconst bool guildReply=nmg->dwSize==sizeof(RanLifeGMGuild::GuildValidated);\n\t\tif (pMsg->bLocalOrigin ||\n\t\t\t(nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_F2A) && !detailReply && !guildReply) || !fieldSource)',1),
 ('\t\tRANLIFE_GM_PENDING_MAP::iterator found =\n\t\t\tg_RanLifeGmPending.find(feedback->dwAdminGaeaID);',
  '\t\tif ((detailReply && (!RanLifeGm::IsControl(feedback->dwAction) ||\n\t\t\t!memchr(((RanLifeGm::Reply*)nmg)->detail,0,RanLifeGm::DETAIL_BYTES))) ||\n\t\t\t(guildReply && feedback->dwAction!=RanLifeGm::ACTION_GUILD_CREATE)) return;\n\t\tRANLIFE_GM_PENDING_MAP::iterator found =\n\t\t\tg_RanLifeGmPending.find(feedback->dwAdminGaeaID);',1),
 ('\t\tg_RanLifeGmPending.erase(found);\n\t\tif (scopedStart)',
  '\t\tif (guildReply)\n\t\t{\n\t\t\tRanLifeGMGuild::ReceiveValidated(*this,m_RanLifeVirtualSessions,*(RanLifeGMGuild::GuildValidated*)nmg);\n\t\t\treturn;\n\t\t}\n\t\tg_RanLifeGmPending.erase(found);\n\t\tif (scopedStart)',1),
 ('\t\t\tSendRanLifeGmText(*this, state.dwClientID, text);\n\t\t\tif (scopedStart || scopedStop)',
  '\t\t\tif (detailReply && ((RanLifeGm::Reply*)nmg)->detail[0])\n\t\t\t\tSendRanLifeGmText(*this,state.dwClientID,((RanLifeGm::Reply*)nmg)->detail);\n\t\t\telse SendRanLifeGmText(*this, state.dwClientID, text);\n\t\t\tif (scopedStart || scopedStop)',1),
])

field='''        if (request->dwAction==RanLifeGm::ACTION_GUILD_CREATE)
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
                request->dwCount,request->dwRadius,reply.detail,sizeof(reply.detail),request->dwFirstIdentity);
            field.QueryRanLifeIntegratedStatus(reply.base.dwRegistry,reply.base.dwLoaded,reply.base.dwRegistered,reply.base.dwRunning);
            return SendAgent(m_dwAgentSlot,&reply);
        }
'''
change('Lib_Network/s_CFieldServerMsg.cpp',[
 ('#include "s_CFieldServer.h"','#include "s_CFieldServer.h"\n#include "../Lib_Client/G-Logic/RanLife/RanLifeGMControlMessages.h"\n#include "../Lib_Client/G-Logic/RanLife/RanLifeGMEvent.h"\n#include "../Lib_Client/G-Logic/RanLife/RanLifeGMGuildControl.h"',1),
 ('\t\tGLGaeaServer& field = GLGaeaServer::GetInstance();\n\t\tBOOL ok = FALSE;',
  '\t\tGLGaeaServer& field = GLGaeaServer::GetInstance();\n'+field+'\t\tBOOL ok = FALSE;',1)
])
print('Integrated authenticated Agent/Field GM controls; original request layouts retained')

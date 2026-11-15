from pathlib import Path
import shutil
root=Path(r'F:\srcuf64bit')
backup=root/'change-reviews/GMConsole-Control-20261101-01/RootBackup'
path=root/'Lib_Client/G-Logic/GLGaeaServerMsg.cpp'
dest=backup/path.relative_to(root)
assert not dest.exists();dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,dest)
def edit(file,operations):
    p=root/file;b=p.read_bytes();nl='\r\n' if b'\r\n' in b else '\n'
    for before,after in operations:
        a=before.replace('\n',nl).encode('ascii');c=after.replace('\n',nl).encode('ascii')
        assert b.count(a)==1,(file,before[:100],b.count(a));b=b.replace(a,c)
    p.write_bytes(b)
edit('Lib_Network/s_CAgentServerMsg.cpp',[
 ('\t\tif (i->second.dwAction!=GLMSG::RANLIFE_GM_STATUS &&\n\t\t\t(i->second.dwAction==RanLifeGm::ACTION_GUILD_CREATE || DWORD(now-i->second.dwStartedTick)<30000)) return;',
  '\t\tif (i->second.dwAction!=GLMSG::RANLIFE_GM_STATUS &&\n\t\t\ti->second.dwAction!=RanLifeGm::ACTION_GUILD_CREATE &&\n\t\t\tDWORD(now-i->second.dwStartedTick)<30000) return;'),
 ('RanLife::GMEventAgentOwns(m_RanLifeVirtualSessions,user)',
  '(RanLife::GMEventAgentDesiredMatches(m_RanLifeVirtualSessions,user,desired.dwMapID,desired.dwRadius,desired.llRevision) &&\n                RanLife::GMEventAgentMapMatches(m_RanLifeVirtualSessions,user,actor->m_sCurMapID.dwID))'),
 ('!RanLife::HunterFieldStateMapAllowed(update->dwMapID,update->dwDesiredMapID,update->dwFlags,actor->m_wSchool))return;',
  '!(RanLife::HunterFieldStateMapAllowed(update->dwMapID,update->dwDesiredMapID,update->dwFlags,actor->m_wSchool) ||\n              (!update->dwFlags && RanLife::GMEventAgentMapMatches(m_RanLifeVirtualSessions,update->dwUserNum,update->dwMapID))))return;'),
 ('RanLife::AdmissionRevision(desired.llRevision)!=revision)return;',
  'RanLife::AdmissionRevision(desired.llRevision)!=revision ||\n            (!update->dwFlags && update->dwMapID!=update->dwDesiredMapID &&\n             !RanLife::GMEventAgentDesiredMatches(m_RanLifeVirtualSessions,update->dwUserNum,\n                 desired.dwMapID,desired.dwRadius,desired.llRevision)))return;')])
edit('Lib_Network/s_CFieldServerMsg.cpp',[
 ('\t\t\tdesired.dwMapID!=actor->m_sMapID.dwID) return 0;',
  '\t\t\t(desired.dwMapID!=actor->m_sMapID.dwID &&\n             !(desired.dwMode==RanLife::MODE_HUNT &&\n               RanLife::GMEventFieldReadyProof(field,*actor,request->dwGeneration) &&\n               RanLife::GMEventFieldDesiredMatches(field,*actor,desired.dwMapID,desired.dwRadius,desired.llRevision)))) return 0;')])
operations=[('#include "./GLGaeaServer.h"','#include "./GLGaeaServer.h"\n#include "RanLife/RanLifeGMEvent.h"')]
for event,method in [('Tyranny','TyrannyMoveMap'),('SchoolWars','SchoolWarsMoveMap'),
                     ('CaptureTheFlag','CaptureTheFlagMoveMap'),('Emperium','EmperiumMoveMap')]:
    call='\t\t\t'+method+'( pNetMsg->dwCharID, pNetMsg->nidMAP, pNetMsg->vPos, pNetMsg->bCurMapCheck );'
    guard='''            PGLCHAR eventActor=GetCharID(pNetMsg->dwCharID);
            if (eventActor && !RanLife::GMEventNativeMapMoveAllowed(*this,*eventActor,
                GLPVP'''+event+'''Field::GetInstance().m_sMap.dwID,pNetMsg->nidMAP.dwID)) break;
'''
    operations.append((call,guard+call))
edit('Lib_Client/G-Logic/GLGaeaServerMsg.cpp',operations)
print('Event ready/state/desired bridges and native move-out fences integrated; Guild probes remain live')

from pathlib import Path
root=Path(r'F:\srcuf64bit')
path=root/'Lib_Client/dxincommand.cpp'
data=path.read_bytes()
needle=b'#include "G-Logic/GLBotSystem/OfflinePlayerMessages.h"'
assert data.count(needle)==1
data=data.replace(needle,needle+b'\r\n#include "G-Logic/RanLife/RanLifeGMControlPolicy.h"')
marker=b'\t\telse if ( strCOMMAND=="/ranlife_create" ||'
assert data.count(marker)==1
code='''        else if (strCOMMAND=="/ranlife_party" || strCOMMAND=="/ranlife_guild" ||
            strCOMMAND=="/ranlife_pvp" || strCOMMAND=="/ranlife_objective" ||
            strCOMMAND=="/ranlife_event_stop" || strCOMMAND=="/ranlife_control_status")
        {
            if (UserPrivilegeRank(dwUSERLVL) < USER_MASTER)
            { CInnerInterface::GetInstance().PrintConsoleText("%s",GMConsoleText::Master); return true; }
            GLMSG::SNET_GM_RANLIFE_C2A request;
            DWORD main=0, sub=0;
            bool valid=false;
            if (strCOMMAND=="/ranlife_guild")
            {
                request.dwAction=RanLifeGm::ACTION_GUILD_CREATE;
                valid=strArray.GetSize()==2 &&
                    ParseRanLifeNumber(strArray.GetAt(1),20050,20499,request.dwTemplateCharID);
            }
            else if (strCOMMAND=="/ranlife_party")
            {
                request.dwAction=RanLifeGm::ACTION_PARTY;
                valid=strArray.GetSize()==5 &&
                    ParseRanLifeNumber(strArray.GetAt(1),2,450,request.dwCount) &&
                    ParseRanLifeNumber(strArray.GetAt(2),2,8,request.dwRadius) &&
                    ParseRanLifeNumber(strArray.GetAt(3),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(4),0,65534,sub);
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
            }
            else if (strCOMMAND=="/ranlife_pvp" || strCOMMAND=="/ranlife_objective")
            {
                const bool objective=strCOMMAND=="/ranlife_objective";
                request.dwAction=objective ? RanLifeGm::ACTION_EVENT_OBJECTIVE : RanLifeGm::ACTION_EVENT_PVP;
                valid=strArray.GetSize()==(objective ? 5 : 4) &&
                    ParseRanLifeNumber(strArray.GetAt(1),1,450,request.dwCount) &&
                    ParseRanLifeNumber(strArray.GetAt(2),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(3),0,65534,sub) &&
                    (!objective || ParseRanLifeNumber(strArray.GetAt(4),0,2,request.dwRadius));
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
            }
            else
            {
                request.dwAction=strCOMMAND=="/ranlife_event_stop" ?
                    RanLifeGm::ACTION_EVENT_STOP : RanLifeGm::ACTION_EVENT_STATUS;
                valid=strArray.GetSize()==3 &&
                    ParseRanLifeNumber(strArray.GetAt(1),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(2),0,65534,sub);
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
            }
            if (!valid || !RanLifeGm::Valid(request.dwAction,request.dwTemplateCharID,request.dwCount,request.dwRadius))
            { CInnerInterface::GetInstance().PrintConsoleText("%s",GMConsoleText::ControlUsage); return true; }
            NETSEND(&request);
            CInnerInterface::GetInstance().PrintConsoleText("%s",GMConsoleText::RequestSent);
            return true;
        }
'''.replace('\n','\r\n').encode('ascii')
data=data.replace(marker,code+marker)
path.write_bytes(data)
print('Advanced GM command parser prepared: 6 commands, existing wire request unchanged')

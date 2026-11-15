from pathlib import Path
import difflib,hashlib,json,shutil
root=Path(r'F:\srcuf64bit')
review=root/'change-reviews/DungeonNames-20261102-01'
assert review.is_dir() and not (review/'SourceChanges.json').exists()
changes=[]
def update(relative,operations):
    path=root/relative;before=path.read_bytes();after=before
    nl=b'\r\n' if b'\r\n' in before else b'\n'
    for a,b in operations:
        a=a.encode('ascii').replace(b'\n',nl);b=b.encode('ascii').replace(b'\n',nl)
        assert after.count(a)==1,(relative,a,after.count(a))
        after=after.replace(a,b)
    backup=review/'SourceBackup'/relative
    assert not backup.exists();backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,backup)
    path.write_bytes(after)
    diff=''.join(difflib.unified_diff(before.decode('latin1').splitlines(True),after.decode('latin1').splitlines(True),fromfile='before/'+relative,tofile='after/'+relative))
    p=review/'SourceDiffs'/(relative+'.diff');p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(diff.encode('latin1'))
    changes.append(dict(path=relative,beforeSHA256=hashlib.sha256(before).hexdigest().upper(),afterSHA256=hashlib.sha256(after).hexdigest().upper()))

update('Lib_ClientUI/Interface/InstanceDungeonTimer.cpp',[
 ('#include "UITextControl.h"','#include "UITextControl.h"\n#include "GameTextControl.h"'),
 ('CInstanceDungeonTimer::CInstanceDungeonTimer()', '''namespace
{
    const char* DungeonTimerText(const char* key,const char* fallback)
    {
        const char* text=ID2GAMEINTEXT(key);
        return (text && text[0])?text:fallback;
    }
}

CInstanceDungeonTimer::CInstanceDungeonTimer()'''),
 ('m_pTitle->AddText( "Abyss Invasion", NS_UITEXTCOLOR::ORANGE );','m_pTitle->AddText( DungeonTimerText("ABYSS_INVASION_TITLE","Abyss Invasion"), NS_UITEXTCOLOR::ORANGE );'),
 ('strWave.Format( "Wave %u/%u", wWave, wWaveCount );','strWave.Format( DungeonTimerText("INSTANCE_DUNGEON_WAVE_FORMAT","Wave %u/%u"), wWave, wWaveCount );'),
 ('m_pTitle->AddText( "Monster Hunt", NS_UITEXTCOLOR::ORANGE );','m_pTitle->AddText( DungeonTimerText("MONSTER_HUNT_TITLE","Monster Hunt"), NS_UITEXTCOLOR::ORANGE );'),
 ('m_pWave->AddText( "PvE Instance", NS_UITEXTCOLOR::WHITE );','m_pWave->AddText( DungeonTimerText("MONSTER_HUNT_INSTANCE_MODE","PvE Instance"), NS_UITEXTCOLOR::WHITE );'),
 ('strTime.Format( "Time remaining %02u:%02u", dwRemain / 60, dwRemain % 60 );','strTime.Format( DungeonTimerText("INSTANCE_DUNGEON_TIME_FORMAT","Time remaining %02u:%02u"), dwRemain / 60, dwRemain % 60 );')])

update('FeatureWork/AbyssInvasion/GLAbyssInvasionClient.cpp',[
 ('#include "UITextControl.h"','#include "UITextControl.h"\n#include "GameTextControl.h"'),
 ('GLAbyssInvasionClient::GLAbyssInvasionClient()', '''namespace
{
    const char* AbyssClientText(const char* key,const char* fallback)
    {
        const char* text=ID2GAMEINTEXT(key);
        return (text && text[0])?text:fallback;
    }
}

GLAbyssInvasionClient::GLAbyssInvasionClient()'''),
 ('const char* text="Abyss reset failed.";','const char* text=AbyssClientText("ABYSS_INVASION_RESET_DB_ERROR","Abyss reset failed.");'),
 ('if(result==1) text="Abyss daily entry reset completed.";','if(result==1) text=AbyssClientText("ABYSS_INVASION_RESET_SUCCESS","Abyss daily entry reset completed.");'),
 ('else if(result==2) text="Abyss reset card was already used today.";','else if(result==2) text=AbyssClientText("ABYSS_INVASION_RESET_ALREADY","Abyss reset card was already used today.");'),
 ('else if(result==3) text="Invalid Abyss reset card.";','else if(result==3) text=AbyssClientText("ABYSS_INVASION_RESET_INVALID_ITEM","Invalid Abyss reset card.");')])

update('Lib_ClientUI/Interface/CompetitionWindow.cpp',[
 ('\tm_nPage = nPage;\n\n\tswitch( nPage )','''\tm_nPage = nPage;

    const char* windowTitle=ID2GAMEWORD("COMPETITION_WINDOW",0);
    const char* dungeonTitle=NULL;
    if(nPage==COMPETITION_WINDOW_TYPE_MONSTER_HUNT)
        dungeonTitle=ID2GAMEINTEXT("MONSTER_HUNT_TITLE");
    else if(nPage==COMPETITION_WINDOW_TYPE_ABYSS_INVASION)
        dungeonTitle=ID2GAMEINTEXT("ABYSS_INVASION_TITLE");
    if(dungeonTitle && dungeonTitle[0])windowTitle=dungeonTitle;
    if(windowTitle && windowTitle[0])SetTitleName(windowTitle);

\tswitch( nPage )''')])
(review/'SourceChanges.json').write_text(json.dumps(changes,indent=2),encoding='utf-8')
print('Updated three client translation call paths; no gameplay/protocol/server changes')

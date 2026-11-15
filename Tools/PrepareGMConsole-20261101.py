from pathlib import Path
import hashlib, json, shutil, difflib

root = Path(r'F:\srcuf64bit')
review = root / 'change-reviews/GMConsole-20261101-01'
backup = review / 'Backup'
review.mkdir(parents=True, exist_ok=True)
records = []

def edit(relative, replacements):
    path = root / relative
    old = path.read_bytes()
    target = backup / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists():
        raise RuntimeError('Backup already exists: ' + str(target))
    shutil.copy2(path, target)
    data = old
    for before, after, count in replacements:
        before = before.replace('\n', '\r\n').encode('ascii')
        after = after.replace('\n', '\r\n').encode('ascii')
        if data.count(before) != count:
            raise RuntimeError('Unexpected match count in ' + relative)
        data = data.replace(before, after)
    path.write_bytes(data)
    diff = ''.join(difflib.unified_diff(old.decode('latin1').splitlines(True),
                     data.decode('latin1').splitlines(True), fromfile=relative+' (before)', tofile=relative))
    (review / (path.name + '.diff')).write_text(diff, encoding='utf-8')
    records.append(dict(path=relative, before=hashlib.sha256(old).hexdigest(), after=hashlib.sha256(data).hexdigest()))

edit('Lib_ClientUI/Interface/InnerInterfaceGuid.h', [
    ('\tINSTANCE_DUNGEON_TIMER,\n\tMODAL_WINDOW,', '\tINSTANCE_DUNGEON_TIMER,\n\tGM_CONSOLE_WINDOW,\n\tMODAL_WINDOW,', 1)])
edit('Lib_ClientUI/Interface/InnerInterfaceSimple.cpp', [
    ('#include "./InnerInterface.h"', '#include "./InnerInterface.h"\n#include "GMConsoleWindow.h"', 1),
    ('BOOL CInnerInterface::PrintConsoleText ( const char* szFormat, ... )', 'BOOL CInnerInterface::PrintConsoleText ( const char* szFormat, ... )', 1),
    ('\t\tGetChat()->AddStringToChatEx ( szBuffer, CHAT_SYSTEM, NULL );', '\t\tGetChat()->AddStringToChatEx ( szBuffer, CHAT_SYSTEM, NULL );\n\t\tGMConsole::AppendConsole(szBuffer);', 2),
    ('\tif ( RANPARAM::bFeatureDungeon && (RANPARAM::bFeatureMonsterHunt || RANPARAM::bFeatureAbyssInvasion) )',
     '\t{\n\t\tCGMConsoleWindow* console = new CGMConsoleWindow;\n\t\tconsole->Create(GM_CONSOLE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE);\n\t\tconsole->CreateBaseWindowBlack("COMPETITION_WINDOW", "GM Console");\n\t\tconsole->CreateSubControl();\n\t\tconsole->ResetAlignFlag();\n\t\tconsole->SetAlignFlag(UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y);\n\t\tRegisterControl(console);\n\t\tHideGroup(GM_CONSOLE_WINDOW);\n\t}\n\n\tif ( RANPARAM::bFeatureDungeon && (RANPARAM::bFeatureMonsterHunt || RANPARAM::bFeatureAbyssInvasion) )', 1)])
edit('Lib_ClientUI/Interface/InnerInterfaceModalMsg.cpp', [
    ('#include "dxincommand.h"', '#include "dxincommand.h"\n#include "GMConsoleWindow.h"', 1),
    ('\t\t\tDisplayChatMessage ( pNc->emType, pNc->szName, pNc->szChatMsg, pNc->sItemLink );\n\t\t}break;\n\n\tcase NET_MSG_CHAT_PRIVATE_FAIL:',
     '\t\t\tDisplayChatMessage ( pNc->emType, pNc->szName, pNc->szChatMsg, pNc->sItemLink );\n\t\t\tGMConsole::AppendChat(pNc->szName, pNc->szChatMsg);\n\t\t}break;\n\n\tcase NET_MSG_CHAT_PRIVATE_FAIL:', 1)])
edit('Lib_Client/dxincommand.cpp', [
    ('#include "../Lib_ClientUI/Interface/InnerInterface.h"', '#include "../Lib_ClientUI/Interface/InnerInterface.h"\n#include "../Lib_ClientUI/Interface/GMConsoleWindow.h"', 1),
    ('\t\tCString strCOMMAND = strArray.GetAt(0);', '\t\tCString strCOMMAND = strArray.GetAt(0);\n\t\tif (strCOMMAND == "/gmconsole" || strCOMMAND == "/gmc")\n\t\t{\n\t\t\tif (strArray.GetSize() == 1) GMConsole::Toggle();\n\t\t\treturn true;\n\t\t}', 1)])
edit('Lib_ClientUI/Lib_ClientUI.vcxproj', [
    ('</Project>', '  <ItemGroup Label="GMConsole-20261101">\n    <ClCompile Include="Interface\\GMConsoleWindow.cpp">\n      <MultiProcessorCompilation>false</MultiProcessorCompilation>\n      <ExceptionHandling>Sync</ExceptionHandling>\n    </ClCompile>\n    <ClInclude Include="Interface\\GMConsoleWindow.h" />\n    <ClInclude Include="Interface\\GMConsolePolicy.h" />\n  </ItemGroup>\n</Project>', 1)])
edit('Lib_ClientUI/Lib_ClientUI.vcproj', [
    ('\t</Files>', '\t\t<Filter Name="GMConsole">\n\t\t\t<File RelativePath=".\\Interface\\GMConsoleWindow.cpp"></File>\n\t\t\t<File RelativePath=".\\Interface\\GMConsoleWindow.h"></File>\n\t\t\t<File RelativePath=".\\Interface\\GMConsolePolicy.h"></File>\n\t\t</Filter>\n\t</Files>', 1)])
(review/'Changes.json').write_text(json.dumps(records, indent=2), encoding='utf-8')
print('Prepared GM Console: '+str(len(records))+' existing files, original bytes preserved in '+str(backup))

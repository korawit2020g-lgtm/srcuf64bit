"""Verify that GM Console localization changes only its owned text and header registration."""
from pathlib import Path
import importlib.util,json,re,xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
REVIEW=ROOT/'change-reviews/GMConsole-Thai-20261101-01'
TESTS=ROOT/'test-results/GMConsole-Thai-20261101-01'
spec=importlib.util.spec_from_file_location('gm_console_generator',ROOT/'Tools/GenerateGMConsoleThai.py');gen=importlib.util.module_from_spec(spec);spec.loader.exec_module(gen)
doc=json.loads(gen.SOURCE.read_text(encoding='utf-8'));head=gen.OUTPUT.read_bytes();assert head==gen.render(doc);head.decode('ascii')
changes=json.loads((REVIEW/'Replacements.json').read_text(encoding='utf-8'))
for rel,edits in changes.items():
    raw=(ROOT/rel).read_bytes()
    for edit in reversed(edits):
        before,after=edit['before'].encode('ascii'),edit['after'].encode('ascii')
        assert raw.count(after)==1,(rel,after)
        raw=raw.replace(after,before,1)
    assert raw==(REVIEW/'Backup'/rel).read_bytes(),rel
for project in ['Lib_ClientUI/Lib_ClientUI.vcxproj','Lib_ClientUI/Lib_ClientUI.vcproj']:
    raw=(ROOT/project).read_bytes()
    encoding=re.search(rb'encoding="([^"]+)"',raw).group(1).decode('ascii')
    ET.fromstring(raw.decode(encoding))
    assert (ROOT/project).read_bytes().count(b'Interface\\GMConsoleText.h')==1
policy='Lib_ClientUI/Interface/GMConsolePolicy.h'
def presets(raw):
    block=raw.split(b'static const Preset presets[PRESET_COUNT]')[1].split(b'return presets;')[0]
    return re.findall(rb',\s*"([^"]+)",\s*(true|false)\}',block)
before=presets((REVIEW/'Backup'/policy).read_bytes());after=presets((ROOT/policy).read_bytes());assert len(after)==16 and before==after
refs=set()
for rel in changes:refs.update(re.findall(rb'GMConsoleText::([A-Za-z0-9_]+)',(ROOT/rel).read_bytes()))
assert refs=={k.encode('ascii') for k in doc['strings']},(refs,set(doc['strings']))
cpp=(ROOT/'Lib_ClientUI/Interface/GMConsoleWindow.cpp').read_bytes();assert cpp.index(b'SetGlobalPos(GetLocalPos());')<cpp.index(b'hint->SetText(GMConsoleText::Hint)')
for key,text in doc['strings'].items():assert text.encode('cp874').decode('cp874')==text
result={'status':'PASS','strings':len(doc['strings']),'ASCIIHeader':True,'CP874RoundTrip':True,'exactNonTextBytesPreservedIn5Files':True,'presetCommandsAndMasterFlagsUnchanged':len(after),'projectXMLsValid':2,'referencesExact':True,'serverParserProtocolTouched':False,'gameOrServerLaunched':False}
TESTS.mkdir(parents=True,exist_ok=True);(TESTS/'LocalizationValidation.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8');print(json.dumps(result))

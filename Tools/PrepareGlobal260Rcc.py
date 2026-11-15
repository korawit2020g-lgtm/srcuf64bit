"""Stage Global260 draft content in native RCCs. No game-tree writes or SQL."""
import copy
import json
from pathlib import Path
import re
import shutil
import sys
import zipfile
from PrepareGlobal260Progression import outer,sha,write_new

ROOT=Path(__file__).resolve().parents[1]
PREVIOUS=ROOT/'Global260-NoSQL-Files-20261111-03'
OUT=ROOT/'Global260-RCC-NoSQL-20261111-04'
GAME=Path('D:/Global Ran/Global Ran 195/Data/Glogic')
DRAFT=PREVIOUS/'02-ContentDraft/Shared/Data/Glogic'

def blob_json(value): return json.dumps(value,ensure_ascii=False,indent=2).encode('utf-8')
def key(name): return name.replace('\\','/').lower()

def rebuild(source,destination,replacements,additions):
    with zipfile.ZipFile(source) as archive:
        entries=archive.infolist();lookup={key(i.filename):i for i in entries}
        if len(lookup)!=len(entries): raise ValueError('Case-insensitive duplicate members')
        if not set(replacements)<=set(lookup): raise ValueError('Missing replacement member')
        if set(additions)&set(lookup): raise ValueError('Preserve existing draft member')
        destination.parent.mkdir(parents=True,exist_ok=True)
        with zipfile.ZipFile(destination,'x') as target:
            target.comment=archive.comment
            for info in entries:
                raw=outer(replacements[key(info.filename)],True) if key(info.filename) in replacements else archive.read(info)
                target.writestr(copy.copy(info),raw)
            for name,data in additions.items():
                info=zipfile.ZipInfo(name,(2026,11,11,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
                target.writestr(info,outer(data,True))
        with zipfile.ZipFile(destination) as target:
            if target.testzip() is not None: raise ValueError('CRC failure')
            if target.namelist()!=archive.namelist()+list(additions): raise ValueError('Membership changed')
            for info in entries:
                expected=outer(replacements[key(info.filename)],True) if key(info.filename) in replacements else archive.read(info)
                if target.read(info.filename)!=expected: raise ValueError('Existing data changed: '+info.filename)
            for name,data in dict(replacements,**additions).items():
                actual=lookup[name].filename if name in lookup else name
                if outer(target.read(actual))!=data: raise ValueError('Incorrect native outer encoding')
        return {'source':str(source),'sourceSHA256':sha(source.read_bytes()),
                'originalMembers':len(entries),'originalMembersPreserved':len(entries)-len(replacements),
                'replacedMembers':list(replacements),'addedMembers':list(additions),
                'outputSHA256':sha(destination.read_bytes())}

def prepare():
    if OUT.exists() or OUT.with_suffix('.zip').exists(): raise ValueError('Use a new output package')
    manifest=json.loads((PREVIOUS/'MANIFEST.json').read_text(encoding='utf-8-sig'))
    for row in manifest['files']:
        if sha((PREVIOUS/row['path']).read_bytes())!=row['sha256']: raise ValueError('Previous delivery changed')
    sources=[PREVIOUS/'01-Base260-Test/Client/Data/Glogic/glogic.rcc',GAME/'Quest/Quest.rcc',GAME/'NpcTalk/NpcTalk.rcc']
    protected={str(p):sha(p.read_bytes()) for p in sources}
    plan=json.loads((PREVIOUS/'02-ContentDraft/QuestPlan.json').read_text(encoding='utf-8'))
    expected_ids={q['id'] for q in plan['quests']}
    with zipfile.ZipFile(sources[1]) as z:
        active=outer(z.read('quest.lst'))
        active_ids={int(x) for x in re.findall(rb'(?im)^\s*QUEST\s+(\d+)',active)}
        if not active_ids or active_ids&expected_ids: raise ValueError('Active quest ID collision')
    qst={p.name:p.read_bytes() for p in sorted((DRAFT/'Quest').glob('global260-*.qst'))}
    if len(qst)!=7: raise ValueError('Expected seven quest prototypes')
    qst['global260-preview.lst']=(DRAFT/'Quest/global260-preview.lst').read_bytes()
    specifications=[
        ('glogic.rcc',sources[0],{key(n):(DRAFT/n).read_bytes() for n in ('item.isf','ItemStrTable.txt')},
         {'global260-recipes.ims':(DRAFT/'global260-recipes.ims').read_bytes()}),
        ('Quest/Quest.rcc',sources[1],{},qst),
        ('NpcTalk/NpcTalk.rcc',sources[2],{}, {'global260-preview.ntk':(DRAFT/'global260-preview.ntk').read_bytes()}),
    ]
    reports={}
    for relative,source,replacements,additions in specifications:
        target=OUT/'Client/Data/Glogic'/relative
        reports[relative]=rebuild(source,target,replacements,additions)
        write_new(OUT/'Server/Data/Glogic'/relative,target.read_bytes())
    loose={n:(DRAFT/n).read_bytes() for n in ('item.isf','ItemStrTable.txt','global260-recipes.ims')}
    loose.update({'Quest/'+name:data for name,data in qst.items()})
    loose['NpcTalk/global260-preview.ntk']=(DRAFT/'global260-preview.ntk').read_bytes()
    for name in ('exptable_max.bin','exptable_max_2nd.bin'):
        loose[name]=(PREVIOUS/'01-Base260-Test/Client/Data/Glogic'/name).read_bytes()
    for side in ('Client','Server'):
        for relative,data in loose.items(): write_new(OUT/side/'Data/Glogic'/relative,data)
    # Confirm non-activation and the existing level260 data, directly in the packed bytes.
    with zipfile.ZipFile(sources[0]) as before,zipfile.ZipFile(OUT/'Client/Data/Glogic/glogic.rcc') as after:
        for name in ('ItemMix.ims','ItemMix.ini','crow.mnsf','default.charclass','skill.ssf','exptable_max.bin','exptable_max_2nd.bin'):
            if before.read(name)!=after.read(name): raise ValueError('Unrequested change: '+name)
        for name in ('exptable_max.bin','exptable_max_2nd.bin'):
            if outer(after.read(name))!=loose[name]: raise ValueError('Loose/RCC EXP mismatch')
    for relative in ('Quest/Quest.rcc','NpcTalk/NpcTalk.rcc'):
        with zipfile.ZipFile(OUT/'Client/Data/Glogic'/relative) as z:
            if relative.startswith('Quest') and outer(z.read('quest.lst'))!=active: raise ValueError('Quest registration changed')
    if any(sha(Path(p).read_bytes())!=h for p,h in protected.items()): raise ValueError('Input RCC changed')
    report={'status':'RCC_PREPARED_NOT_DEPLOYED','sqlFilesEdited':False,'databaseConnected':False,
            'existingActiveQuestListPreserved':True,'existingActiveRecipesPreserved':True,'npcBindingsPreserved':True,
            'newQuestRewardsEnabled':False,'newRecipesEnabled':False,'originalInputs':protected,'archives':reports}
    write_new(OUT/'QA/RccBuildReport.json',blob_json(report))
    write_new(OUT/'Docs/QuestPlan.json',(PREVIOUS/'02-ContentDraft/QuestPlan.json').read_bytes())
    write_new(OUT/'Docs/gear-map.csv',(DRAFT/'gear-map.csv').read_bytes())
    write_new(OUT/'Authoring/PrepareGlobal260Rcc.py',Path(__file__).read_bytes())
    print(json.dumps({'output':str(OUT),'archivesPerSide':3,'newQuestsRegistered':False,'SQL':False}))

def finalize():
    for arch in ('x86','x64'):
        log=(OUT/'QA'/arch/'NativeRcc.log').read_text(encoding='utf-8-sig')
        if log.count('PASS_RCC_CONTENT')!=2: raise ValueError('Missing both Client/Server native checks: '+arch)
    write_new(OUT/'README-TH.txt','''Global260 — รวม ContentDraft เข้า RCC แล้ว (ไม่ใช้ SQL)
สถานะ: ไฟล์เตรียมทดสอบ ยังไม่ติดตั้งและไม่เปิดเซิร์ฟเวอร์จริง

ไฟล์หลักต่อหนึ่งฝั่ง
Client/Data/Glogic/glogic.rcc             -> <Client>/Data/Glogic/glogic.rcc
Client/Data/Glogic/Quest/Quest.rcc         -> <Client>/Data/Glogic/Quest/Quest.rcc
Client/Data/Glogic/NpcTalk/NpcTalk.rcc     -> <Client>/Data/Glogic/NpcTalk/NpcTalk.rcc
ฝั่ง Server ใช้โครงสร้างเดียวกันจาก Server/Data/Glogic
มีไฟล์แยกประกอบให้ใช้ข้อมูลตรงกันหากเซิร์ฟเวอร์โหลดแบบ loose files
กรณี Client/Server ใช้ Data ร่วมกัน ให้วางข้อมูลเพียงหนึ่งชุด เพราะทั้งสองฝั่งตรงกันทุกไบต์

ก่อนวางให้สำรองไฟล์เดิมที่ชื่อเดียวกัน ใช้กับสำเนาเกมทดสอบก่อน
คัดลอกเนื้อหา Client/Data หรือ Server/Data ไปตามโครงสร้าง Data เดิม
หากใช้ไฟล์ฐาน01-Base260-Test จากแพ็กก่อนหน้า ให้วางชุด RCC นี้เป็นขั้นสุดท้าย
ไม่วาง glogic.rcc จากแพ็กก่อนหน้าทับชุดนี้อีก เพราะจะกลับไปไม่มีไอเท็มใหม่
ชุดนี้ไม่รวม EXE ใช้กับฐาน260ที่เตรียมไว้ก่อนหน้าและ runtime เดิมที่ตรงชุด
ไม่ได้แก้ default.charclass สกิล สูตรผสมที่เปิดอยู่ หรือ crow/NPC ที่เปิดอยู่

ภายใน RCC
- GLogic.rcc: แทน item.isf และ ItemStrTable.txt ด้วยฉบับ18663รายการ
  มีวัตถุดิบ5ชนิด อุปกรณ์ใหม่362ชิ้น และชื่อ/คำอธิบายใหม่724รายการ
  เพิ่ม global260-recipes.ims แยกไว้ ไม่แทน ItemMix.ims ที่ใช้งานจริง
  คง EXP261แถวจากฐาน260 คงสมาชิกเดิมอื่นทุกไฟล์
- Quest.rcc: เพิ่มเควสต์ต้นแบบ7ไฟล์และ global260-preview.lst
  เก็บ quest.lst เดิมทุกไบต์ จึงยังไม่เปิดรับเควสต์ใหม่หรือแจกของ
- NpcTalk.rcc: เพิ่ม global260-preview.ntk แบบอ่านข้อมูล8หน้า
  ยังไม่ผูกกับ NPC ในแผนที่
- CSV และ JSON อยู่ Docs สำหรับตรวจทาน ไม่ต้องนำเข้า RCC

การตรวจ
NativeRccContentProbe ใช้ตัวอ่าน RCC ของเกมจริงทั้งx86/x64
อ่านทั้ง Client/Server โดยไม่มีการเปิดเกม เซิร์ฟเวอร์ หรือเชื่อมฐานข้อมูล
ตรวจไอเท็ม18663 สูตรต้นแบบ362 เควสต์ต้นแบบ7 NPC8หน้า และEXP261แถว
QA/RccBuildReport.json แสดงข้อมูลเดิมที่คงไว้และSHA256ของต้นฉบับ
MANIFEST.json บันทึก SHA256 ของไฟล์ทั้งหมดในชุด ยกเว้น manifest เอง

ขอบเขต
มีข้อมูลใน RCC แล้ว แต่ระบบรับเควสต์ รางวัลดัน รายวัน/สัปดาห์ระดับบัญชี
และจุติใหม่ยังไม่ได้เปิดใช้งาน ไม่แก้ SQL และไม่คัดลอกเข้าตัวเกมจริง
'''.encode('utf-8-sig'))
    files=[{'path':p.relative_to(OUT).as_posix(),'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())}
           for p in sorted(OUT.rglob('*')) if p.is_file()]
    if any(Path(f['path']).suffix.lower()=='.sql' for f in files): raise ValueError('SQL excluded')
    write_new(OUT/'MANIFEST.json',blob_json({'status':'NATIVE_RCC_VALIDATED_NOT_DEPLOYED','sqlIncluded':False,'files':files}))
    archive_path=OUT.with_suffix('.zip')
    with zipfile.ZipFile(archive_path,'x',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for p in sorted(OUT.rglob('*')):
            if p.is_file(): z.write(p,OUT.name+'/'+p.relative_to(OUT).as_posix())
    with zipfile.ZipFile(archive_path) as z:
        expected={OUT.name+'/'+p.relative_to(OUT).as_posix():p for p in OUT.rglob('*') if p.is_file()}
        if set(expected)!=set(z.namelist()): raise ValueError('ZIP membership')
        for name,p in expected.items():
            if sha(z.read(name))!=sha(p.read_bytes()): raise ValueError('ZIP payload differs')
    write_new(archive_path.with_suffix('.zip.sha256'),(sha(archive_path.read_bytes())+'  '+archive_path.name+'\n').encode('ascii'))
    print(json.dumps({'zip':str(archive_path),'bytes':archive_path.stat().st_size,'files':len(files)+1,'SQL':False}))

if __name__=='__main__': {'prepare':prepare,'finalize':finalize}[sys.argv[1]]()

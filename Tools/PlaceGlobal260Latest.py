"""Place explicitly authorized Global260 data in the user's main game folder.

Backs up every existing destination first. Never changes EXEs, SQL or services.
"""
import json
import os
from pathlib import Path
import shutil
import stat
import struct
import subprocess
import sys
from datetime import datetime,timedelta,timezone
import zipfile
from PrepareGlobal260Progression import Cipher,byte_table,outer,sha,write_new
from PrepareGlobal260Content import item_records

ROOT=Path(__file__).resolve().parents[1]
PACKAGE=ROOT/'Global260-RCC-NoSQL-20261111-04'
SOURCE=PACKAGE/'Client/Data/Glogic'
GAME=Path('D:/Global Ran/Global Ran 195').resolve(strict=True)
DATA=GAME/'Data/Glogic'
LATEST=GAME/'Global260-Latest'

def js(value): return json.dumps(value,ensure_ascii=False,indent=2).encode('utf-8')
def inverse(table): return bytes(table.index(i) for i in range(256))
def stage(path,data):
    if path.exists():
        if path.read_bytes()!=data: raise ValueError('Preserve differing staged file: '+str(path))
    else: write_new(path,data)

def decoded(relative,native,cipher):
    suffix=Path(relative).suffix.lower()
    if relative in ('ItemStrTable.txt','exptable_max.bin','exptable_max_2nd.bin'):
        plain=cipher.text(native)
        if cipher.encode(native,plain)!=native: raise ValueError('Text re-encoding differs')
        return plain,{'codec':'RIJNDAEL_NATIVE_TEXT','nativeVersion':struct.unpack_from('<I',native)[0],
                      'textEncoding':'Windows-874' if suffix=='.txt' else 'ASCII'}
    if relative=='item.isf':
        plain,table,_=item_records(native)
        if plain[:132]+plain[132:].translate(inverse(table))!=native: raise ValueError('Item roundtrip')
        return plain,{'codec':'ARRAY_ITEM_VER301','payloadOffset':132,'binary':True}
    if suffix=='.ims':
        table=byte_table('ARRAY_ITEMMIX_VER301');plain=native[:132]+native[132:].translate(table)
        if plain[:132]+plain[132:].translate(inverse(table))!=native: raise ValueError('Mix roundtrip')
        if struct.unpack_from('<I',plain,132)[0]!=362: raise ValueError('Mix raw count')
        return plain,{'codec':'ARRAY_ITEMMIX_VER301','payloadOffset':132,'binary':True}
    if suffix=='.qst':
        head=byte_table('ARRAY_OLD');body=byte_table('ARRAY_QUEST_VER301')
        plain=native[:132]+native[132:136].translate(head)+native[136:].translate(body)
        if struct.unpack_from('<I',plain,132)[0]!=0x302: raise ValueError('Quest raw version')
        if plain[:132]+plain[132:136].translate(inverse(head))+plain[136:].translate(inverse(body))!=native: raise ValueError('Quest roundtrip')
        return plain,{'fileHeaderBytes':132,'headerCodec':'ARRAY_OLD','versionOffset':132,'versionBytes':4,'codec':'ARRAY_QUEST_VER301','payloadOffset':136,'binary':True}
    if suffix=='.ntk':
        table=byte_table('ARRAY_NPCTALK_VAR1');plain=native[:134]+native[134:].translate(table)
        if struct.unpack_from('<H',plain,132)[0]!=0x203: raise ValueError('NPC raw version')
        if plain[:134]+plain[134:].translate(inverse(table))!=native: raise ValueError('NPC roundtrip')
        return plain,{'codec':'ARRAY_NPCTALK_VAR1','payloadOffset':134,'binary':True}
    if suffix=='.lst': return native,{'codec':'NONE','textEncoding':'Windows-874'}
    raise ValueError('Unknown loose file: '+relative)

def main():
    resume=len(sys.argv)==3 and sys.argv[1]=='--resume-backup'
    if LATEST.exists() and not resume: raise ValueError('Preserve current latest folder; a new revision is required')
    stamp=datetime.now(timezone(timedelta(hours=7))).strftime('%Y%m%d-%H%M%S')
    backup=Path(sys.argv[2]).resolve(strict=True) if resume else GAME/'_Backup'/('Global260-Before-Latest-'+stamp)
    if resume: stamp=backup.name.split('Global260-Before-Latest-',1)[1]
    if backup.exists() and not resume: raise ValueError('Backup exists')
    if resume and (LATEST/'InstalledFiles.json').exists(): raise ValueError('Already installed; do not reapply')
    if GAME not in DATA.resolve().parents or GAME not in backup.resolve().parents: raise ValueError('Invalid destination')
    manifest=json.loads((PACKAGE/'MANIFEST.json').read_text(encoding='utf-8'))
    for entry in manifest['files']:
        if sha((PACKAGE/entry['path']).read_bytes())!=entry['sha256']: raise ValueError('Package changed')
    planned={p.relative_to(SOURCE).as_posix():p for p in SOURCE.rglob('*') if p.is_file()}
    if len(planned)!=17 or any(Path(n).suffix.lower()=='.sql' for n in planned): raise ValueError('Unexpected file plan')
    # Refuse to replace unrelated edits to the current archives.
    allowed={'exptable_max.bin','exptable_max_2nd.bin','item.isf','itemstrtable.txt'}
    for relative in ('glogic.rcc','Quest/Quest.rcc','NpcTalk/NpcTalk.rcc'):
        with zipfile.ZipFile(DATA/relative) as current,zipfile.ZipFile(SOURCE/relative) as new:
            new_names={n.lower():n for n in new.namelist()}
            for name in current.namelist():
                if name.lower() not in new_names: raise ValueError('Current member would be removed: '+name)
                if current.read(name)!=new.read(new_names[name.lower()]) and not (relative=='glogic.rcc' and name.lower() in allowed):
                    raise ValueError('Preserve unrelated archive edit: '+name)
    old,_,old_records=item_records((DATA/'item.isf').read_bytes())
    new,_,new_records=item_records((SOURCE/'item.isf').read_bytes())
    for identity,(start,end,_) in old_records.items():
        if identity not in new_records: raise ValueError('Current item would be removed')
        ns,ne,_=new_records[identity]
        if old[start:end]!=new[ns:ne]: raise ValueError('Current item edit would be replaced')
    cipher=Cipher(Path('D:/srcuf/_Build/GlobalRan195Data/GlobalRanCrypto.dll'))
    if not cipher.text((SOURCE/'ItemStrTable.txt').read_bytes()).startswith(cipher.text((DATA/'ItemStrTable.txt').read_bytes()).rstrip(b'\r\n')):
        raise ValueError('Current item label edit would be replaced')
    for name in ('exptable_max.bin','exptable_max_2nd.bin'):
        a=cipher.text((DATA/name).read_bytes()).splitlines();b=cipher.text((SOURCE/name).read_bytes()).splitlines()
        if b[:len(a)]!=a: raise ValueError('Current EXP edit would be replaced')
    untouched={str(p):sha(p.read_bytes()) for p in [GAME/'MiniA.exe',GAME/'ServerAgent.exe',GAME/'ServerField.exe',GAME/'ServerLogin.exe',GAME/'ServerSession.exe',DATA/'ItemMix.ims',DATA/'crow.mnsf',DATA/'Quest/quest.lst']}
    before={}
    # Complete the recoverable backup before touching any live data path.
    for relative in planned:
        path=DATA/relative
        if path.exists():
            before[relative]={'existed':True,'sha256':sha(path.read_bytes()),'mode':path.stat().st_mode}
            destination=backup/'Data/Glogic'/relative;destination.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(path,destination)
            if sha(destination.read_bytes())!=before[relative]['sha256']: raise ValueError('Backup verification failed')
        else: before[relative]={'existed':False}
    stage(backup/'Before.json',js(before))
    codecs={}
    for relative,path in planned.items():
        data=path.read_bytes()
        if path.suffix.lower()=='.rcc': stage(LATEST/'Encrypted-RCC/Data/Glogic'/relative,data)
        else:
            stage(LATEST/'Loose-GameFormat/Data/Glogic'/relative,data)
            raw,codec=decoded(relative,data,cipher)
            stage(LATEST/'Raw-Unencrypted/Data/Glogic'/relative,raw)
            codecs[relative]=dict(codec,nativeSHA256=sha(data),rawSHA256=sha(raw))
    for name in ('QuestPlan.json','gear-map.csv'):
        stage(LATEST/'Docs'/name,(PACKAGE/'Docs'/name).read_bytes())
    stage(LATEST/'Raw-Unencrypted/CODECS.json',js(codecs))
    stage(LATEST/'Authoring/PlaceGlobal260Latest.py',Path(__file__).read_bytes())
    stage(LATEST/'README-TH.txt',('''Global260 — จุดเก็บงานล่าสุดสำหรับแก้ไขต่อ
โฟลเดอร์หลัก: D:/Global Ran/Global Ran 195

ตำแหน่งที่วางแล้ว
- Data/Glogic: ไฟล์แยกในรูปแบบที่เกม/Editor ใช้ พร้อม RCC ที่ตรงกัน
- Global260-Latest/Encrypted-RCC/Data/Glogic: สำเนา RCC ล่าสุดทั้งสามไฟล์
- Global260-Latest/Loose-GameFormat/Data/Glogic: ไฟล์แยกก่อนนำเข้า RCC
- Global260-Latest/Raw-Unencrypted/Data/Glogic: สำเนาถอดรหัสชั้น native แล้ว
- Global260-Latest/Docs: แผนเควสต์และตารางไอเท็มสำหรับทำงานต่อ

การแก้ไขต่อ
เปิด Editor เดิมกับไฟล์ใน Data/Glogic หรือ Loose-GameFormat ได้ตามรูปแบบเดิม
ไฟล์แยกในรูปแบบเกมยังมีการเข้ารหัสภายในของแต่ละชนิด แม้ไม่ได้ห่อ RCC
Raw-Unencrypted ถอดรหัสภายในจริงแล้ว ข้อความ ItemStrTable เป็น Windows-874
ตาราง EXP เป็นข้อความตัวเลข ส่วน .isf/.ims/.qst/.ntk ยังเป็นโครงสร้างไบนารี
ไฟล์ไบนารีถอดรหัสเก็บหัวเวอร์ชันเดิมเพื่ออ้างอิง ไม่ใช่ไฟล์พร้อมโหลดใน Editor/เกม
ใช้ CODECS.json ระบุการเข้ารหัสคืนเมื่อแก้ไฟล์ดิบ ห้ามคัดลอก Raw-Unencrypted ทับ Data โดยตรง
หลังแก้ต้องสร้างไฟล์รูปแบบเกมและ RCC ใหม่ให้ตรงกัน แล้วอัปเดตจุดเก็บงานล่าสุดนี้ด้วย

สถานะ
ไฟล์ถูกวางแล้ว แต่ไม่ได้เปิดเกมหรือเซิร์ฟเวอร์ ไม่แก้ EXE ไม่แตะ SQL
ยังไม่เปิดรับเควสต์/สูตรใหม่ ไม่ผูก NPC ใหม่ และยังไม่เชื่อมรางวัลระดับบัญชี
วางเฉพาะ Data ของโฟลเดอร์หลัก ไม่เปลี่ยน Data ใน Client-x86 หรือ Server-x64 ที่แยกอยู่
แพ็กฐาน: Global260-RCC-NoSQL-20261111-04
สำรองก่อนวาง: '''+str(backup)+'\n').encode('utf-8-sig'))
    # Atomic per-file replacement. Originals remain recoverable in the backup.
    installed=[]
    for relative,path in planned.items():
        target=DATA/relative;target.parent.mkdir(parents=True,exist_ok=True)
        expected=sha(path.read_bytes())
        if target.exists() and sha(target.read_bytes())!=before[relative]['sha256']: raise ValueError('Destination changed during staging')
        temporary=target.with_name(target.name+'.global260-new')
        if temporary.exists(): raise ValueError('Preserve existing temporary file')
        with temporary.open('xb') as f: f.write(path.read_bytes())
        if target.exists() and not target.stat().st_mode & stat.S_IWRITE: target.chmod(target.stat().st_mode|stat.S_IWRITE)
        os.replace(temporary,target)
        if sha(target.read_bytes())!=expected: raise ValueError('Installed data mismatch')
        installed.append({'path':str(target),'relative':relative,'sha256':expected})
    write_new(LATEST/'InstalledFiles.json',js(installed))
    for arch in ('x86','x64'):
        tool=PACKAGE/'QA'/arch/'NativeRccContentProbe.exe'
        result=subprocess.run([str(tool),str(DATA)],cwd=tool.parent,capture_output=True,timeout=60)
        write_new(LATEST/'QA'/('NativeRcc-'+arch+'.log'),result.stdout+result.stderr)
        if result.returncode or b'PASS_RCC_CONTENT' not in result.stdout: raise ValueError('Installed native RCC validation failed: '+arch)
    if any(sha(Path(p).read_bytes())!=digest for p,digest in untouched.items()): raise ValueError('Unrelated protected file changed')
    status={'status':'DATA_PLACED_NATIVE_VALIDATED','placedAtBangkok':stamp,'gameRoot':str(GAME),
            'latestFolder':str(LATEST),'backup':str(backup),'installedFiles':installed,
            'rawCodecRoundtrips':len(codecs),'nativeRccChecks':['x86','x64'],
            'sqlUsed':False,'exeFilesChanged':False,'serverStarted':False,
            'protectedUntouched':untouched,'sourcePackage':str(PACKAGE)}
    write_new(LATEST/'LATEST.json',js(status))
    print(json.dumps({'installedFiles':len(installed),'rawUnencryptedFiles':len(codecs),
                      'latest':str(LATEST),'backup':str(backup),'nativeChecks':['x86','x64'],'sqlUsed':False},indent=2))

if __name__=='__main__': main()

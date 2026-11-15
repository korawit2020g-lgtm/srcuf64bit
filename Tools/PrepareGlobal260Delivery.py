"""Assemble the authorized Global260 offline delivery; never deploy or access SQL."""
import hashlib
import json
from pathlib import Path
import shutil
import zipfile

ROOT=Path(__file__).resolve().parents[1]
BASE=ROOT/'Global260-Progression-20261111-01'
CONTENT=ROOT/'Global260-Content-NoSQL-20261111-02'
OUT=ROOT/'Global260-NoSQL-Files-20261111-03'
ARCHIVE=OUT.with_suffix('.zip')

def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''): h.update(chunk)
    return h.hexdigest().upper()

def write(relative,text):
    target=OUT/relative
    target.parent.mkdir(parents=True,exist_ok=True)
    with target.open('x',encoding='utf-8-sig',newline='') as f: f.write(text)

def main():
    if OUT.exists() or ARCHIVE.exists(): raise RuntimeError('Refusing to overwrite delivery')
    status=json.loads((CONTENT/'QA/FinalStatus.json').read_text(encoding='utf-8'))
    for row in status['files']:
        if sha(CONTENT/row['path'])!=row['sha256']: raise RuntimeError('Content input changed: '+row['path'])
    source_changes=json.loads((BASE/'QA/SourceChanges.json').read_text(encoding='utf-8'))
    for row in source_changes:
        if sha(ROOT/row['path'])!=row['afterSHA256']: raise RuntimeError('Source input changed: '+row['path'])
    binaries=json.loads((BASE/'QA/ImplementationStatus.json').read_text(encoding='utf-8'))['binaries']
    for name,row in binaries.items():
        if sha(BASE/name)!=row['sha256']: raise RuntimeError('Base binary changed: '+name)
    OUT.mkdir()
    origins=[]
    def copy(source,relative,stage):
        if source.suffix.lower()=='.sql': raise RuntimeError('SQL excluded')
        digest=sha(source);target=OUT/relative
        target.parent.mkdir(parents=True,exist_ok=True)
        if target.exists(): raise RuntimeError('Duplicate destination: '+str(relative))
        shutil.copy2(source,target)
        if sha(target)!=digest or sha(source)!=digest: raise RuntimeError('Copy verification failed')
        origins.append({'path':str(Path(relative).as_posix()),'source':str(source),'sha256':digest,'stage':stage})
    for source in sorted((BASE/'Ready').rglob('*')):
        if source.is_file(): copy(source,Path('01-Base260-Test')/source.relative_to(BASE/'Ready'),'BASE_TEST_ONLY')
    draft=CONTENT/'ContentDraft'
    for source in sorted(draft.rglob('*')):
        if source.is_file() and source.name not in ('new-gear.isf','NO_SQL_OFFLINE_AUTHORING.flag'):
            copy(source,Path('02-ContentDraft')/source.relative_to(draft),'INACTIVE_CONTENT_DRAFT')
    for source in sorted((BASE/'ContentDraft/Server').rglob('*')):
        if source.is_file(): copy(source,Path('03-DungeonDraft/Server')/source.relative_to(BASE/'ContentDraft/Server'),'INACTIVE_DUNGEON_DRAFT')
    for row in source_changes:
        copy(ROOT/row['path'],Path('04-SourceReference/GameSource')/row['path'],'SOURCE_REFERENCE')
    for name in ('BuildAuthor.ps1','ContentText.h','NativeContentAuthor.cpp','PrepareContent.py'):
        copy(CONTENT/'Authoring'/name,Path('04-SourceReference/ContentAuthoring')/name,'SOURCE_REFERENCE')
    copy(Path(__file__),Path('04-SourceReference/Tools')/Path(__file__).name,'SOURCE_REFERENCE')
    copy(CONTENT/'README-TH.txt','Docs/Content-Status.txt','DOCUMENTATION')
    for name in ('ImplementationStatus.json','SourceChanges.json','Data260.json','Compatibility260.json','ContentDraft.json','Native-x86.log','Native-x64.log'):
        copy(BASE/'QA'/name,Path('QA/PreviousStage')/name,'VERIFICATION_EVIDENCE')
    for name in ('FinalStatus.json','ContentReport.json','ProtectedInputs.json','TestResult.json','Tests.log','TestContent.py'):
        copy(CONTENT/'QA'/name,Path('QA/ContentStage')/name,'VERIFICATION_EVIDENCE')
    for arch in ('x86','x64'):
        for name in ('Verify.log','NativeContentAuthor-Compile.log'):
            copy(CONTENT/'QA'/arch/name,Path('QA/ContentStage')/arch/name,'VERIFICATION_EVIDENCE')
        for name in ('NativeContentAuthor.exe','D3DX9_43.dll'):
            copy(CONTENT/'QA'/arch/name,Path('Tools/NativeVerifier')/arch/name,'OFFLINE_VERIFIER')

    write('README-TH.txt','''Global260 — ไฟล์ที่เตรียมไว้สำหรับขั้นถัดไป (ไม่ใช้ SQL)
สถานะ: ชุดตรวจออฟไลน์/เซิร์ฟทดสอบ ยังไม่ได้ติดตั้งหรือเปิดระบบใหม่ในเกมจริง

01-Base260-Test
  Client: MiniA.exe x86 + ตาราง EXP261แถวทั้งสองชุด + glogic.rcc ที่ตรงกัน
  Server: ServerAgent/Field/Login/Session.exe x64 + ข้อมูล EXP/RCC ที่ตรงกัน
  เป็นไฟล์แก้ฐาน260จากรอบก่อน ต้องใช้กับข้อมูลเกมและ runtime เดิมที่ตรงชุด
  EXEใหม่และตาราง EXPใหม่ต้องใช้ด้วยกัน; รอบนี้เพียงรวบรวม ไม่ได้ rebuild

02-ContentDraft
  Shared/Data/Glogic/item.isf และ ItemStrTable.txt: รวมไอเท็ม18663รายการ
  มีวัตถุดิบ5ชนิดและอุปกรณ์ใหม่362ชิ้น สูตรผสมแยก362สูตร
  Quest/*.qst เจ็ดไฟล์และ global260-preview.lst เป็นเควสต์ต้นแบบไม่มีรางวัล
  global260-preview.ntk เป็นบทสนทนาอ่านรายละเอียด8หน้า ยังไม่ผูก NPC
  gear-map.csv แสดงการจับคู่ฐาน195ไปอุปกรณ์สองขั้น
  QuestPlan.json บันทึกแนวคิดรางวัลและส่วนที่ยังต้องทำ
  ข้อมูล Shared เป็นข้อมูลร่วม Client/Server เก็บหนึ่งสำเนา
  ยังไม่รวมไอเท็มใหม่เข้ากับ RCC และยังไม่เปิดสูตร/เควสต์ในรายการจริง

03-DungeonDraft
  Server/Data/glogicserver/mh1.ini และ AbyssInvasion.ini
  ฉบับร่าง25นาที เวฟ5ช่วง คงบัฟจากแพ็กก่อนหน้า ยังไม่เปิดรางวัลใหม่

04-SourceReference
  สำเนาซอร์สที่แก้และเครื่องมือสร้างข้อมูล สำหรับทำงานต่อใน F:/srcuf64bit
  ไม่ใช่ซอร์สทั้ง solution และสคริปต์ authoring ยังอ้างพาธ workspace เดิม

Tools/NativeVerifier และ QA
  เครื่องมือตรวจอ่านข้อมูลออฟไลน์ x86/x64 พร้อม DLL และผลตรวจเดิม
  ไม่มีตัวติดตั้ง ตัวเปิดเซิร์ฟเวอร์ หรือคำสั่งเชื่อมฐานข้อมูลในชุดนี้

ตรวจไฟล์หลังแตก ZIP
  เปิด PowerShell ในโฟลเดอร์นี้แล้วรัน:
    .\\Verify-Package.ps1
  ถ้าต้องการตรวจด้วยตัวอ่าน native ทั้งสองสถาปัตยกรรมด้วย:
    .\\Verify-Package.ps1 -Native
  เครื่องมือต้องมี Visual C++/MFC runtime เดิมตามที่ใช้บิลด์เกม

ขอบเขตที่ยังไม่เปิด
  รายวัน/รายสัปดาห์ระดับบัญชี รางวัลดัน และจุติใหม่ยังไม่เชื่อมบันทึกถาวร
  ระบบจุติเดิม260กลับ200ใช้50แต้มยังคงเดิม
  คอนเทนต์ร่างยังไม่ใช่แพตช์ติดตั้งพร้อมเล่น; ดู Docs/Content-Status.txt
  ชุดข้อมูลต้นแบบแยกจากฐาน260เพื่อให้ตรวจและทำงานต่อได้โดยไม่ทับกัน

MANIFEST.json ระบุขนาดและ SHA256 ทุกไฟล์ในชุด (ยกเว้นตัว manifest เอง)
ไม่มีไฟล์ SQL ไม่มีการเชื่อม DB และไม่มีการคัดลอกไปทับตัวเกมจริง
''')
    write('Verify-Package.ps1',r'''param([switch]$Native)
$ErrorActionPreference='Stop'
$base=$PSScriptRoot
$manifest=Get-Content -LiteralPath (Join-Path $base 'MANIFEST.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$resolvedRoot=[IO.Path]::GetFullPath($base).TrimEnd('\')+'\'
$expected=@{}
foreach($file in $manifest.files){
    $path=[IO.Path]::GetFullPath((Join-Path $base $file.path))
    if(-not $path.StartsWith($resolvedRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid manifest path'}
    if(-not (Test-Path -LiteralPath $path -PathType Leaf)){throw ('Missing: '+$file.path)}
    if((Get-Item -LiteralPath $path).Length -ne $file.bytes){throw ('Size mismatch: '+$file.path)}
    if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $file.sha256){throw ('SHA256 mismatch: '+$file.path)}
    $expected[$path]=$true
}
foreach($file in Get-ChildItem -LiteralPath $base -File -Recurse){
    if($file.FullName -eq (Join-Path $base 'MANIFEST.json')){continue}
    if(-not $expected.ContainsKey($file.FullName)){throw ('Unexpected file: '+$file.FullName)}
    if($file.Extension -eq '.sql'){throw 'SQL file is outside this package scope'}
}
Write-Output ('PASS_PACKAGE_SHA256 files='+$manifest.files.Count)
if($Native){
    $data=Join-Path $base '02-ContentDraft\Shared\Data\Glogic'
    foreach($arch in @('x86','x64')){
        $tool=Join-Path $base ('Tools\NativeVerifier\'+$arch)
        Push-Location $tool
        try{
            & (Join-Path $tool 'NativeContentAuthor.exe') verify (Join-Path $data 'item.isf') $data unused
            if($LASTEXITCODE -ne 0){throw ('Native verification failed: '+$arch)}
        }finally{Pop-Location}
    }
}
''')
    write('ORIGINS.json',json.dumps(origins,ensure_ascii=False,indent=2))
    files=[]
    for path in sorted(OUT.rglob('*')):
        if path.is_file(): files.append({'path':path.relative_to(OUT).as_posix(),'bytes':path.stat().st_size,'sha256':sha(path)})
    manifest={'status':'PREPARED_NOT_DEPLOYED','sqlIncluded':False,'databaseUsed':False,
              'activeContentIntegrated':False,'files':files}
    write('MANIFEST.json',json.dumps(manifest,ensure_ascii=False,indent=2))
    with zipfile.ZipFile(ARCHIVE,'x',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
        for path in sorted(OUT.rglob('*')):
            if path.is_file(): archive.write(path,OUT.name+'/'+path.relative_to(OUT).as_posix())
    with zipfile.ZipFile(ARCHIVE) as archive:
        expected={OUT.name+'/'+p.relative_to(OUT).as_posix():p for p in OUT.rglob('*') if p.is_file()}
        if set(archive.namelist())!=set(expected): raise RuntimeError('ZIP file set differs')
        for name,path in expected.items():
            if hashlib.sha256(archive.read(name)).hexdigest().upper()!=sha(path): raise RuntimeError('ZIP data mismatch: '+name)
    digest=sha(ARCHIVE)
    with ARCHIVE.with_suffix('.zip.sha256').open('x',encoding='ascii') as f: f.write(digest+'  '+ARCHIVE.name+'\n')
    print(json.dumps({'folder':str(OUT),'zip':str(ARCHIVE),'zipBytes':ARCHIVE.stat().st_size,
                      'files':len(files)+1,'sha256':digest,'sqlUsed':False},indent=2))

if __name__=='__main__': main()

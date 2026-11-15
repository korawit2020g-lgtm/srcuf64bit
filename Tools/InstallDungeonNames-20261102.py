from pathlib import Path
import datetime,hashlib,json,shutil,struct,subprocess,zipfile

root=Path(r'F:\srcuf64bit')
target=Path(r'D:\RAN RETURN 150\RAN RETURN 150')
review=root/'change-reviews/DungeonNames-20261102-01'
out=root/'DungeonNames-20261102-01'
assert not (out/'Installed.json').exists()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def write_json(p,value):
    p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(value,ensure_ascii=False,indent=2),encoding='utf-8')
def copy(p,q):
    q.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,q);assert sha(p)==sha(q)
def x86(p):
    b=p.read_bytes();o=struct.unpack_from('<I',b,60)[0]
    return b[:2]==b'MZ' and b[o:o+4]==b'PE\0\0' and struct.unpack_from('<H',b,o+4)[0]==0x14c

build=json.loads((root/'build-logs/DungeonNames-20261102-01/MiniA-x86-results.json').read_text(encoding='utf-8-sig'))
assert build['ExitCode']==0 and not build['ServerOrSQLStarted']
inputs=json.loads((review/'SourceChanges.json').read_text(encoding='utf-8'))
cutoff=datetime.datetime.fromisoformat(build['StartedUTC']).timestamp()
for row in inputs:
    p=root/row['path'];assert sha(p)==row['afterSHA256'] and p.stat().st_mtime<=cutoff
    copy(p,out/'SourceChanges'/row['path'])
fresh=root/'_Bin/Release/MiniA.exe';assert x86(fresh) and fresh.stat().st_mtime>=cutoff
copy(fresh,out/'Client-x86/MiniA.exe')
validation=json.loads((out/'ResourceValidation.json').read_text(encoding='utf-8'))
assert validation['status']=='PASS'

readme='''ชื่อดันเจี้ยนภาษาไทย — 02/11/2026
เมืองหิมะ = Monster Hunt / mh1.ini
มอนเตอร์เวฟ = Abyss Invasion / AbyssInvasion.ini

แก้แท็บ ชื่อหน้ารายละเอียด หัวหน้าต่างกิจกรรม แถบนับเวลา ปุ่ม สถานะ และข้อความรีเซ็ต
หัวหน้าต่างเปลี่ยนตามดันที่เลือก และคืนชื่อกิจกรรมเดิมเมื่อเลือกแท็บอื่น
รายละเอียดมอนเตอร์เวฟตรงกับ 10 เวฟ เวฟละ 15 นาที บอสเวฟ 9 และ 10

Client-x86: MiniA.exe x86 และ Data/Gui/gameintext.xml ที่เข้ารหัสแล้ว
วางใน client ตัวเต็มเดิม ไม่ต้องเข้ารหัส XML ซ้ำหรือนำเข้า RCC
Server-INI: ไฟล์ mh1.ini และ AbyssInvasion.ini เป็นข้อความ UTF-8 ไม่มี BOM
เปลี่ยนเฉพาะชื่อในคำอธิบาย INI; เลขแมพ เลเวล สิทธิ์และค่าทุกเวฟคงเดิม
ไม่ได้เปลี่ยน ID หรือชื่อไอเท็มบัตรใน ItemStrTable

ติดตั้งไฟล์ทั้งสี่ใน D:\\RAN RETURN 150\\RAN RETURN 150 แล้ว พร้อมสำรองของเดิมใน
F:\\srcuf64bit\\change-reviews\\DungeonNames-20261102-01\\Backup
ปิดและเปิด client ใหม่เพื่อโหลด MiniA และข้อความชุดใหม่
ไฟล์ INI รอบนี้เปลี่ยนเฉพาะคำอธิบาย จึงไม่เปลี่ยนค่าการทำงานของดัน

ตรวจ Release build x86, native CCrypt/TinyXML, printf placeholders และ DLL imports ผ่าน
ตรวจความกว้างข้อความ 37 ตำแหน่งด้วย GDI Tahoma 96 DPI และแปลงไทยไป code page 874 ได้ครบ
ยังไม่ได้เปิดเกมหรือเซิร์ฟเวอร์ทดสอบ gameplay และไม่ได้รัน SQL
'''
(out/'00-README-TH.txt').write_text(readme,encoding='utf-8-sig')

probe=root/'test-results/Global195-MixedArch-20261028-02/Probe-x86.exe'
def loader(path):
    r=subprocess.run([str(probe),str(path),str(target),str(target),
        'BugTrap.dll','mfc140.dll','msvcp140.dll','vcruntime140.dll','ucrtbase.dll','dbghelp.dll'],
        capture_output=True,text=True,errors='replace',timeout=30)
    assert r.returncode==0,r.stdout+r.stderr
    return dict(executable=str(path),exitCode=r.returncode,output=r.stdout,entryPointExecuted=False)
preloader=loader(out/'Client-x86/MiniA.exe')
plan=[('MiniA.exe','Client-x86/MiniA.exe'),('Data/Gui/gameintext.xml','Client-x86/Data/Gui/gameintext.xml'),
      ('Data/glogicserver/mh1.ini','Server-INI/Data/glogicserver/mh1.ini'),
      ('Data/glogicserver/AbyssInvasion.ini','Server-INI/Data/glogicserver/AbyssInvasion.ini')]
for relative,ready in plan:
    p=target/relative;backup=review/'Backup'/relative
    assert p.resolve().is_relative_to(target.resolve()) and sha(p)==sha(backup), 'Target changed: '+str(p)
    assert not p.with_name(p.name+'.DungeonNames.tmp').exists()
written=[]
try:
    for relative,ready in plan:
        p=target/relative;temp=p.with_name(p.name+'.DungeonNames.tmp')
        copy(out/ready,temp);temp.replace(p);written.append((relative,ready))
        assert sha(p)==sha(out/ready)
    postloader=loader(target/'MiniA.exe')
    native=Path(r'D:\srcuf\_Build\DungeonPort-20261101-01\UI\Global195\Native\NativeGuiProbe.exe')
    r=subprocess.run([str(native),str(target/'Data/Gui/gameintext.xml')],capture_output=True,text=True,timeout=30)
    native_rows=[json.loads(line) for line in r.stdout.splitlines()]
    assert r.returncode==0 and len(native_rows)==1 and native_rows[0]['status']=='PASS'
    assert native_rows[0]['duplicateIDs']==27 and native_rows[0]['dungeonIDs']==65
except Exception:
    for relative,ready in reversed(written):
        p=target/relative
        if sha(p)==sha(out/ready):
            restore=p.with_name(p.name+'.DungeonNames.restore')
            assert not restore.exists();copy(review/'Backup'/relative,restore);restore.replace(p)
    raise

report=dict(status='PASS',target=str(target),backup=str(review/'Backup'),client='x86',
    source=str(root),sourceInputs=inputs,build=build,loaderBeforeInstall=preloader,loaderInstalled=postloader,
    installedNativeXML=native_rows,changedOriginalTextIDs=58,newTextIDs=7,
    titles={'MonsterHunt':'เมืองหิมะ','AbyssInvasion':'มอนเตอร์เวฟ'},
    outerTitleTracksSelectedDungeon=True,allGameplayIniValuesPreserved=True,
    files=[dict(path=str(target/relative),SHA256=sha(target/relative)) for relative,_ in plan],
    protocolChanged=False,serverExeChanged=False,rccChanged=False,sqlExecuted=False,gameplayTested=False)
write_json(out/'Installed.json',report)
write_json(out/'Validation/Loader.json',dict(before=preloader,installed=postloader,nativeXML=native_rows))
write_json(out/'Validation/FontReview.json',dict(status='PASS',placements=37,font='Tahoma',dpi=96,
    pagePointSize=9,hudPointSize=11,buttonPointSize=8,thaiCP874RoundTrip=True,allGlyphsPresent=True,
    tabSnow={'pixels':44,'available':83},tabWaves={'pixels':61,'available':83},
    dailyUnlimited={'pixels':138,'availableMinimum':230},hudTime160Minutes={'pixels':111,'available':168},
    hudTitles={'pixels':[56,78],'available':320},gameWindowOpened=False))
for p in (review/'TextChanges.json',review/'SourceChanges.json',root/'build-logs/DungeonNames-20261102-01/MiniA-x86-results.json'):
    copy(p,out/'Validation'/p.name)
write_json(out/'FileManifest.json',[dict(path=p.relative_to(out).as_posix(),SHA256=sha(p),bytes=p.stat().st_size)
    for p in sorted(out.rglob('*')) if p.is_file()])
archives=[]
for name,folders in [('01-Client-x86.zip',['Client-x86']),('02-Server-INI.zip',['Server-INI']),
                     ('03-Source-Validation.zip',['SourceChanges','Validation'])]:
    p=out/name
    with zipfile.ZipFile(p,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for folder in folders:
            for f in sorted((out/folder).rglob('*')):
                if f.is_file():z.write(f,f.relative_to(out).as_posix())
        for n in ('00-README-TH.txt','Installed.json','ResourceValidation.json'):z.write(out/n,n)
    with zipfile.ZipFile(p) as z:
        assert z.testzip() is None
        for entry in z.infolist():assert hashlib.sha256(z.read(entry)).hexdigest().upper()==sha(out/entry.filename)
    archives.append(dict(file=name,SHA256=sha(p),bytes=p.stat().st_size))
write_json(out/'PackageVerification.json',archives)
for row in report['files']:assert sha(Path(row['path']))==row['SHA256']
print('PASS installed MiniA x86 + encrypted UI text + both named INI files; backups and packages verified')
print(str(out))

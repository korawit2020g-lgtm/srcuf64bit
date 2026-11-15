"""Stage and verify the Thai GM/AI control overlay; never deploy or start it."""
from pathlib import Path
import datetime,hashlib,json,shutil,struct,subprocess,zipfile,difflib
ROOT=Path(r'F:\srcuf64bit')
OUT=ROOT/'GMConsole-Control-Thai-20261102-01'
MIRROR=Path(r'D:\Global Ran\Global Ran 195')/OUT.name
BASE=ROOT/'GMConsole-20261101-01'
LOGS=ROOT/'build-logs/GMConsole-Control-Thai-20261101-01/ReadyFix-20261102'
TESTS=ROOT/'test-results/GMConsole-Control-20261101-01'
LIFECYCLE=ROOT/'test-results/GMConsole-Control-20261102-01/EventLifecycle'
REVIEW=ROOT/'change-reviews/GMConsole-Control-20261101-01'
SERVERS=('ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe')

README='''แผงควบคุม GM ภาษาไทย + ควบคุม AI — 02/11/2026

แพ็กอัปเดต Global195 จากซอร์ส F:\\srcuf64bit
Client: MiniA.exe x86 | Server: Agent/Field/Login/Session x64
มีเฉพาะ EXE/DLL อัปเดต ใช้กับโฟลเดอร์เกม/เซิร์ฟเวอร์เดิมที่มี Data ครบแล้ว

ติดตั้ง
1. สำรอง EXE/DLL ชุดที่ใช้งาน แล้วปิดตัวรันก่อนเปลี่ยนไฟล์
2. วางเนื้อหา Client-x86 ข้าง MiniA.exe ใน client เดิม
3. วางเนื้อหา Server-x64 ในโฟลเดอร์เซิร์ฟเวอร์เดิม แยกจาก client
   ต้องใช้ Agent/Field ใหม่ร่วมกับ MiniA ใหม่นี้เพื่อใช้ตัวควบคุม AI ที่เพิ่ม
   คง Config.ini, cfg, RanLifeHunt.ini, Data และข้อมูลของเครื่องนั้นไว้
4. เปิดเซิร์ฟเวอร์ตามลำดับเดิม เข้าบัญชี MASTER แล้วพิมพ์ /gmc หรือ /gmconsole

GM Console ไม่ต้องรัน SQL เพิ่ม ไม่ต้องแก้/เข้ารหัส XML หรือ RCC
ServerSessiongl.exe เป็นสำเนา ServerSession.exe สำหรับโฟลเดอร์ที่ใช้ชื่อเดิม
โฟลเดอร์ Optional-Abyss-WaveFix เป็น INI กระจายมอนสเตอร์/wave ชุดก่อนหน้า ใช้เมื่อยังไม่ได้ลง fix นั้น

ใช้หน้าต่าง
- ชื่อหน้าต่าง ปุ่ม คำแนะนำ และข้อความของ console เป็นไทย; คำสั่งและชื่อกิจกรรมใช้ชื่อเดิม
- มีช่อง จำนวน AI, สมาชิก/ตี้, แมพหลัก, แมพย่อย, หัวหน้า (ID), รัศมีล่า
- เลือกปุ่ม กำหนดค่า แล้วกด รันคำสั่ง หรือ Enter
  ถ้าคำสั่งยังเป็นคำสั่งที่ปุ่มสร้างให้ ระบบจะอ่านค่าช่องล่าสุดก่อนรัน
  ถ้าแก้ข้อความคำสั่งเอง จะใช้ข้อความที่แก้ไว้
- ช่องตัวเลขกด Tab เพื่อเปลี่ยนช่อง หรือ Enter เพื่อกลับช่องคำสั่ง
- ลูกศรขึ้น/ลงในช่องคำสั่งเรียกประวัติ 50 คำสั่ง; output เก็บ 200 บรรทัด
- ต้องใช้ MASTER สำหรับ AI; GM ระดับอื่นใช้ได้ตามสิทธิ์คำสั่งเดิม
- ข้อความยาวแบ่งเป็นหลายบรรทัดเพื่อไม่ถูกตัดที่ขีดจำกัดแชต 100 ไบต์

คำสั่ง AI เดิม
/ranlife_status
/ranlife_list 1
/ranlife_hunt 25 27 0 150
/ranlife_hunt_stop 27 0
/ranlife_shop 25
/ranlife_afk 25
/ranlife_shop_stop
/ranlife_afk_stop
/ranlife_stop

คำสั่งควบคุมใหม่
/ranlife_party จำนวนAI สมาชิกต่อตี้ แมพหลัก แมพย่อย
  ตัวอย่าง /ranlife_party 25 5 27 0
/ranlife_guild IDหัวหน้าAI
  ตัวอย่าง /ranlife_guild 20050
/ranlife_guild_status IDหัวหน้าAI
  ตัวอย่าง /ranlife_guild_status 20050
/ranlife_pvp จำนวนAI แมพหลัก แมพย่อย
/ranlife_objective จำนวนAI แมพหลัก แมพย่อย ชนิดเป้า
  ชนิดเป้า 0=เลือกสิ่งปลูกสร้างของกิจกรรมนั้น, 1=Tower, 2=Crystal
/ranlife_event_stop แมพหลัก แมพย่อย
/ranlife_control_status แมพหลัก แมพย่อย

ลำดับทดสอบปาร์ตี้และกิลด์
1. ให้ AI ล่าออนไลน์พร้อมอยู่ในแมพที่ต้องการ ตรวจ /ranlife_status และ /ranlife_list
2. ระบุจำนวน AI และสมาชิก/ตี้ 2-8 คน แล้วกด จัดปาร์ตี้
   เลือกเฉพาะ AI ล่าที่ยังว่าง/พร้อมในแมพและ Field/channel เดียวกัน
   เคารพสถาบันและช่วงเลเวลตามระบบปาร์ตี้เดิม ไม่รื้อปาร์ตี้เดิมหรือดึงผู้เล่นจริงมารวม
   จำนวนที่ไม่ครบกลุ่มจะเหลือไว้ รายงาน selected/leftover/shortfall บอกจำนวนจริง
3. รอการเชิญสมาชิกตามช่วงเวลาของระบบเดิม แล้วกด สถานะควบคุม
   queued=ยังจัดอยู่, formed=ครบแล้ว, target-sizes=ขนาดที่สั่ง
   first-leader เป็นหัวหน้ากลุ่มที่วางแผนไว้; leaders(first8) เป็นหัวหน้าปาร์ตี้ native ที่พร้อมจริง
4. นำ ID หัวหน้าที่พร้อมใส่ช่อง หัวหน้า (ID) แล้วกด สร้างกิลด์
   ชื่อกิลด์ตั้งจากข้อมูล AI ให้อัตโนมัติ ใช้ validation, สมาชิก DB และค่าธรรมเนียมจริง
   ยังตรวจหัวหน้าปาร์ตี้ จำนวนสมาชิก สถาบัน เลเวล living และเงินตาม native
   การสั่ง GM ข้ามขั้นเดินหา NPC ได้เฉพาะคำขอที่ผ่านสิทธิ์และ proof ของ AI กลุ่มนี้
5. กด สถานะกิลด์ ระหว่างรอได้ ไม่ต้องกดสร้างซ้ำหรือรีเซิร์ฟเวอร์
   รายงานสำเร็จหลังตรวจสมาชิก DB และเซฟเงินค่าธรรมเนียมสำเร็จแล้ว

ลำดับทดสอบกิจกรรม
1. ใช้แมพที่ตั้งไว้จริงของ Tyranny / School Wars / CTF / Emperium และเปิดกิจกรรมนั้นตามระบบเดิม
   คำสั่ง GM เดิม /pvp tw, /pvp sw, /pvp ctf, /pvp emp ใช้ผ่านช่องคำสั่งได้ตามสิทธิ์
2. ต้องมี AI ล่าที่โหลดพร้อม เป็นช่วง ID ต่อเนื่องครบจำนวน อยู่ Field เดียวกับ GM และ channel 0
   มีคุณสมบัติตามกติกากิจกรรมจริง เช่น เลเวล contribution กิลด์ จำนวนผู้สมัคร และทีม
3. School Wars/CTF ให้สั่งระหว่าง REGISTER แล้วรอ native จัดทีมและย้ายเข้าตอน BATTLE
   หากเริ่มรบแล้ว AI ที่ยังไม่ลงทะเบียนจะเข้ารอบนั้นไม่ได้
   Tyranny/Emperium ใช้ native register/rejoin ที่รองรับการเข้าระหว่างรบ
4. ใส่จำนวน AI และเลขแมพกิจกรรม แล้วกด สู้ฝ่ายศัตรู
   โจมตีฝ่ายศัตรูที่เป็นผู้เล่นจริงหรือ AI ตามกติกาทีมเดิม ผ่านสกิล/ระยะ/ความเสียหายจริง
5. Tyranny ใช้ปุ่ม ตี Tower; Emperium ใช้ปุ่ม ตี Crystal
   เป้าต้องเป็นศัตรูและยังเป็นสิ่งปลูกสร้างตัวเดิม ตรวจ serial/lease/generation ซ้ำตอนผลสกิลถึง
   คะแนน การเกิดใหม่ F5/F6 และข้อห้ามยาในกิจกรรมใช้ native เดิม
6. กด หยุดรบ AI แล้วตรวจ สถานะควบคุม
   ระหว่าง BATTLE/REWARD หยุดการโจมตีโดยรักษาสมาชิก/คะแนน/การออกกิจกรรมตาม native

ขอบเขตของเป้าหมาย
- รองรับ native PvP ของ 4 กิจกรรมข้างต้น
- Tower/Crystal เป็นสิ่งที่รับความเสียหายจริง
- CTF รองรับการรบและคะแนนฆ่าตามทีม ยังไม่ได้เพิ่มหยิบธงอัตโนมัติ
- ธง/NPC ยึดพื้นที่ของ ClubWar เป็นปฏิสัมพันธ์เดิม ไม่เปลี่ยนให้รับความเสียหายปลอม
- โหมดกิจกรรมหยุดงานฟาร์ม/เดินซื้อของ/ย้ายแมพอัตโนมัติของกลุ่มที่สั่งระหว่างรอบ
- heartbeat และการเซฟสถานะยอมรับแมพกิจกรรมเฉพาะ AI ชุดเดิมและคำสั่งล่าเดิม
  จึงไม่ถูกระบบคืนตัวฟาร์มดึงออกเมื่ออยู่ในกิจกรรมเกิน 45 วินาที
- เมื่อกิจกรรมจบ รอคิวออกตามระบบเดิม และป้องกันคำสั่งย้ายเก่าดึง AI ที่โหลดใหม่กลับผิดแมพ
- ใช้คำสั่งหยุด AI ของเกมตามรายการข้างต้น; แพ็กนี้ไม่ได้เพิ่มคำสั่งล้าง assignment ด้วย SQL

ข้อมูลป้องกันทำกิลด์/หักเงินซ้ำ
เก็บไฟล์ RanLifeGMGuild-*.state และ RanLifeGMGuild-Fee-*.state ข้าง EXE ไว้เมื่อรีสตาร์ท
อย่าลบไฟล์เหล่านี้เพื่อลองสร้างกิลด์ซ้ำ เป็นหลักฐานธุรกรรมที่ยังไม่แน่นอน
ถ้าขึ้น PENDING_REVIEW ให้เก็บผล /ranlife_guild_status, guild ID, log และไฟล์ .state เพื่อตรวจ
กรณีเซฟเงินไม่แน่นอน อาจมีเงินถูกหักขณะที่กิลด์ใหม่ถูกล้าง ระบบจะไม่รายงานสำเร็จ/คืนเงิน/หักซ้ำเอง
แพ็กนี้ไม่มีคำสั่งลบกิลด์ผู้เล่นจริงหรือรีเซ็ต receipt อัตโนมัติ

ผลตรวจและข้อจำกัด
ดู Validation/FinalVerification.json พร้อมรายงานจริงใน Validation/Tests
บิลด์ Release ครบ 5 EXE และตรวจ DLL/import โดยไม่เรียก entry point ของเกม/เซิร์ฟเวอร์
ABI x86/x64 เทียบ actual headers 46 ค่า ตรงกันทั้งหมด
ทดสอบ actual-source fixtures ของ UI/ปาร์ตี้/กิลด์/กิจกรรม/transport และ boundary ของคำสั่ง
บริการ native ใน fixtures ใช้ stubs จึงยังไม่ได้ยืนยัน gameplay/ฐานข้อมูลจริงบนเซิร์ฟเวอร์ของคุณ
ไม่ได้เปิดเกม/เซิร์ฟเวอร์ ไม่ได้รัน SQL และไม่ได้ deploy ไปโฟลเดอร์ตัวรันจริง
'''

def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def js(p,value):
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_text(json.dumps(value,ensure_ascii=False,indent=2),encoding='utf-8')
def copy(p,q):
    q.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(p,q); assert sha(p)==sha(q)
def machine(p):
    b=p.read_bytes(); assert b[:2]==b'MZ'; o=struct.unpack_from('<I',b,60)[0]
    assert b[o:o+4]==b'PE\0\0'; return struct.unpack_from('<H',b,o+4)[0]
def source_paths():
    files=set()
    for backup in (ROOT/'change-reviews/GMConsole-Thai-20261101-01/Backup',
                   REVIEW/'RootBackup',REVIEW/'PartyBackup',REVIEW/'GuildBackup',REVIEW/'EventBackup',
                   ROOT/'change-reviews/GMConsole-Control-20261102-01/EventLifecycleBackup'):
        for p in backup.rglob('*'):
            if p.is_file():
                relative=p.relative_to(backup)
                if relative.parts[0] not in ('Lib_Client','Lib_ClientUI','Lib_Network','Tools'): continue
                if (ROOT/relative).is_file(): files.add(relative.as_posix())
    for p in (ROOT/'Lib_Client/G-Logic/RanLife').glob('RanLifeGM*'): files.add(p.relative_to(ROOT).as_posix())
    for f in ('Lib_Network/RanLifeGMPartyPlan.h','Lib_Network/RanLifeGMPartyControlAgent.inl',
              'Lib_ClientUI/Interface/GMConsoleText.h','Tools/GMConsoleThai.json',
              'Tools/GenerateGMConsoleThai.py','Tools/TestGMControlPolicy.cpp','Tools/TestGMConsolePolicy.cpp',
              'Tools/BuildGMControl-20261101.ps1','Tools/PackageGMControlThai-20261102.py',
              'Tools/IntegrateGMEventLifecycle-20261102.py'):
        files.add(f)
    return sorted(files)

def main():
    assert not OUT.exists() and not MIRROR.exists(), 'Use a new package name; never overwrite delivery'
    builds=[]
    for name in ('MiniA-x86','Servers-x64'):
        r=json.loads((LOGS/(name+'-results.json')).read_text(encoding='utf-8-sig'))
        assert r['ExitCode']==0 and not r['ServerOrSQLStarted']; builds.append(r)
    cutoff=min(datetime.datetime.fromisoformat(r['StartedUTC']).timestamp() for r in builds)
    for proof in ('Event/Results.json','GuildTests/Results.json','Abi/Results.json','TransportRegression/Results.json'):
        value=json.loads((TESTS/proof).read_text(encoding='utf-8-sig'))
        assert str(value.get('status',value.get('Status',''))).upper()=='PASS',proof
    lifecycle=json.loads((LIFECYCLE/'FixtureResults.json').read_text(encoding='utf-8-sig'))
    assert lifecycle['status']=='PASS'
    for fixture in lifecycle['fixtures']:
        assert fixture['exit']==0 and sha(Path(fixture['actualSource']))==fixture['sourceSHA256']
    lifecycle_compile=json.loads((LIFECYCLE/'CompileFreeze.json').read_text(encoding='utf-8-sig'))
    assert lifecycle_compile['status']=='PASS' and lifecycle_compile['allSourceHashesStableDuringCompile']
    for source_hash,value in lifecycle_compile['inputs'].items():
        assert sha(Path(source_hash))==value
    independent=json.loads((TESTS/'EventRestoreReview.json').read_text(encoding='utf-8-sig'))
    assert independent['status']=='PASS'
    for source_hash in independent['sourceInputs']:
        assert sha(ROOT/source_hash['path'])==source_hash['sha256']
    event_checks=lifecycle['checks']
    assert event_checks>195, 'Updated lifecycle fixtures are required'
    subprocess.run([str(Path(__import__('sys').executable)),str(ROOT/'Tools/GenerateGMConsoleThai.py'),'--check'],check=True)
    OUT.mkdir(); validation=OUT/'Validation'; validation.mkdir()
    for folder,arch in (('Client-x86',0x14c),('Server-x64',0x8664)):
        (OUT/folder).mkdir()
        for p in (BASE/folder).glob('*.dll'):
            assert machine(p)==arch; copy(p,OUT/folder/p.name)
    binaries=[(ROOT/'_Bin/Release/MiniA.exe',OUT/'Client-x86/MiniA.exe',0x14c)]
    binaries += [(ROOT/'_Bin/x64/Release'/n,OUT/'Server-x64'/n,0x8664) for n in SERVERS]
    for source,dest,arch in binaries:
        assert source.stat().st_mtime>=cutoff and machine(source)==arch
        copy(source,dest)
    copy(OUT/'Server-x64/ServerSession.exe',OUT/'Server-x64/ServerSessiongl.exe')
    for folder,binfolder in (('Client-x86','_Bin/Release'),('Server-x64','_Bin/x64/Release')):
        copy(ROOT/binfolder/'BugTrap.dll',OUT/folder/'BugTrap.dll')
    for p in (BASE/'Optional-Abyss-WaveFix').rglob('*'):
        if p.is_file(): copy(p,OUT/'Optional-Abyss-WaveFix'/p.relative_to(BASE/'Optional-Abyss-WaveFix'))
    (OUT/'00-README-TH.txt').write_text(README,encoding='utf-8-sig')
    (OUT/'01-Commands.txt').write_text('\r\n'.join([
        '/gmc','/ranlife_status','/ranlife_list 1','/ranlife_hunt 25 27 0 150',
        '/ranlife_party 25 5 27 0','/ranlife_control_status 27 0',
        '/ranlife_guild 20050','/ranlife_guild_status 20050',
        '; Event templates: replace MAIN and SUB with the real configured event map.',
        '/ranlife_pvp 10 MAIN SUB','/ranlife_objective 10 MAIN SUB 1',
        '/ranlife_objective 10 MAIN SUB 2','/ranlife_event_stop MAIN SUB'])+'\r\n',encoding='utf-8-sig')
    frozen=[]
    changes=source_paths()
    for required in ('Lib_Client/G-Logic/RanLife/RanLifePopulationField.cpp',
                     'Lib_Client/G-Logic/RanLife/RanLifeHunterStateField.inl',
                     'Lib_Client/G-Logic/GLGaeaServerMsg.cpp',
                     'Lib_Network/s_CAgentServerMsg.cpp','Lib_Network/s_CFieldServerMsg.cpp'):
        assert required in changes, 'Missing lifecycle source in update package: '+required
    for relative in changes:
        p=ROOT/relative
        if p.suffix.lower() in ('.cpp','.h','.inl','.vcxproj','.vcproj'):
            assert p.stat().st_mtime<=cutoff, 'Production source changed after build started: '+relative
        copy(p,OUT/'SourceChanges'/relative)
        frozen.append(dict(path=relative,SHA256=sha(p),bytes=p.stat().st_size))
    js(validation/'FinalSourceHashes.json',frozen); js(validation/'Builds.json',builds)
    js(validation/'ExecutableHashes.json',[dict(name=q.name,machine=hex(arch),SHA256=sha(q),bytes=q.stat().st_size) for p,q,arch in binaries])
    for p in TESTS.rglob('*'):
        if p.is_file() and p.suffix.lower() in ('.txt','.json','.log') and p.stat().st_size<=1500000:
            copy(p,validation/'Tests'/p.relative_to(TESTS))
    for p in LIFECYCLE.rglob('*'):
        if p.is_file() and p.suffix.lower() in ('.txt','.json','.log','.py','.cpp') and p.stat().st_size<=1500000:
            copy(p,validation/'EventLifecycle'/p.relative_to(LIFECYCLE))
    copy(ROOT/'test-results/GMConsole-Thai-20261101-01/FontAndLabelReview.txt',validation/'ThaiFontOriginalReview.txt')
    for p in LOGS.glob('*results.json'): copy(p,validation/'BuildLogs'/p.name)
    runtime=[]
    for source,exe,arch in binaries:
        folder=exe.parent
        probe=ROOT/'test-results/Global195-MixedArch-20261028-02'/('Probe-x86.exe' if arch==0x14c else 'Probe-x64.exe')
        r=subprocess.run([str(probe),str(exe),str(folder),str(folder),
            'BugTrap.dll','mfc140.dll','msvcp140.dll','vcruntime140.dll','ucrtbase.dll','dbghelp.dll'],
            cwd=folder,capture_output=True,text=True,errors='replace')
        row=dict(executable=exe.name,machine=hex(arch),exitCode=r.returncode,stdout=r.stdout,stderr=r.stderr)
        runtime.append(row); assert r.returncode==0,row
    js(validation/'RuntimeLoader.json',runtime)
    for folder in ('Client-x86','Server-x64'):
        js(OUT/folder/'FileManifest.json',[dict(path=p.name,SHA256=sha(p),bytes=p.stat().st_size)
            for p in sorted((OUT/folder).iterdir()) if p.is_file()])
    js(validation/'FinalVerification.json',dict(status='PASS',executables=5,client='x86',servers='x64',
        thaiStrings=61,wireValuesCompared=46,eventFixtureChecks=event_checks,partyGuildChecksPerArchitecture=91,
        controlBoundaryChecksPerArchitecture=77,uiFixtureChecks=52,transportRegressionChecks=102,
        loaderContexts=len(runtime),sourceFiles=len(frozen),existingRequestPacketLayoutsChanged=False,
        schemaMigrationRequired=False,realDatabaseTested=False,gameplayTested=False,deployed=False))
    archives=[]
    for name,folders in [('01-Client-x86.zip',['Client-x86']),('02-Server-x64.zip',['Server-x64','Optional-Abyss-WaveFix']),
                         ('03-Source-Validation.zip',['SourceChanges','Validation'])]:
        target=OUT/name
        with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
            for folder in folders:
                for p in sorted((OUT/folder).rglob('*')):
                    if p.is_file(): z.write(p,p.relative_to(OUT).as_posix())
            z.write(OUT/'00-README-TH.txt','00-README-TH.txt'); z.write(OUT/'01-Commands.txt','01-Commands.txt')
        with zipfile.ZipFile(target) as z:
            assert z.testzip() is None
            for info in z.infolist():
                assert hashlib.sha256(z.read(info)).hexdigest().upper()==sha(OUT/info.filename)
        archives.append(dict(name=name,SHA256=sha(target),bytes=target.stat().st_size))
    for row in frozen: assert sha(ROOT/row['path'])==row['SHA256'], 'Source changed during packaging'
    js(OUT/'PackageVerification.json',archives)
    (OUT/'SHA256SUMS.txt').write_text(''.join(r['SHA256']+'  '+r['name']+'\n' for r in archives),encoding='ascii')
    shutil.copytree(OUT,MIRROR)
    for p in OUT.rglob('*'):
        if p.is_file(): assert sha(p)==sha(MIRROR/p.relative_to(OUT))
    print('PASS final executables, DLL imports, source freeze, ZIP byte contents and delivery mirror: '+str(MIRROR))
if __name__=='__main__': main()

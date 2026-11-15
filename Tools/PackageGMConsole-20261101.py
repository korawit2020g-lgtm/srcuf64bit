"""Package a runtime overlay only. Does not start or deploy a game/server/SQL."""
from pathlib import Path
import argparse, datetime, hashlib, json, shutil, struct, subprocess, zipfile, difflib

ROOT = Path(r'F:\srcuf64bit')
OUT = ROOT / 'GMConsole-20261101-01'
BASE = ROOT / 'DungeonBuild-20261101-01'
LOGS = ROOT / 'build-logs/GMConsole-20261101-01'
TESTS = ROOT / 'test-results/GMConsole-20261101-01'
MIRROR = Path(r'D:\Global Ran\Global Ran 195') / OUT.name
SERVERS = ('ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe')
SOURCES = ('Lib_ClientUI/Interface/GMConsoleWindow.cpp','Lib_ClientUI/Interface/GMConsoleWindow.h',
           'Lib_ClientUI/Interface/GMConsolePolicy.h','Lib_ClientUI/Interface/InnerInterfaceGuid.h',
           'Lib_ClientUI/Interface/InnerInterfaceSimple.cpp','Lib_ClientUI/Interface/InnerInterfaceModalMsg.cpp',
           'Lib_Client/dxincommand.cpp','Lib_ClientUI/Lib_ClientUI.vcxproj','Lib_ClientUI/Lib_ClientUI.vcproj')

README = '''GM Console — Global195 / Ran Refresh — 01/11/2026

ใช้กับโฟลเดอร์เกม Global195 ที่มี Data/Gui เดิมครบแล้ว เป็นแพ็กอัปเดต ไม่ใช่เกมเต็ม
MiniA.exe เป็น x86; ServerAgent/Field/Login/Session.exe เป็น x64
ใช้ซอร์ส F:\\srcuf64bit ไม่ได้แก้ต้นฉบับบน D:\\srcuf

วิธีติดตั้ง
1. สำรอง MiniA.exe และ EXE/DLL ของเซิร์ฟเวอร์ชุดที่ใช้อยู่ก่อน
2. ปิดตัวรันก่อนเปลี่ยนไฟล์ วางเนื้อหา Client-x86 ใน client สำหรับผู้เล่น/GM
3. หากต้องการใช้ EXE ชุดบิลด์เดียวกัน วาง Server-x64 ในโฟลเดอร์เซิร์ฟเวอร์เดิม
   คง Config.ini, cfg, RanLifeHunt.ini และ Data ของเครื่องนั้นไว้
   แยก DLL x86 ของ client กับ DLL x64 ของ server ตามโฟลเดอร์ที่จัดให้
4. เปิดเกมด้วยบัญชี GM แล้วพิมพ์ /gmconsole หรือ /gmc
   คำสั่งเดิมบน Agent/Field ตรวจสิทธิ์เหมือนเดิม; ไม่มีการเพิ่มสิทธิ์ในฐานข้อมูล

ไม่ต้องรัน SQL เพิ่มสำหรับ GM Console และไม่ต้องเข้ารหัส/นำเข้า RCC เพิ่ม
ไม่มี GUI XML ใหม่: ใช้หน้าต่าง ปุ่ม ช่องพิมพ์ และ scrollbar จาก Global195 เดิม
ไม่ต้องรีเซิร์ฟเวอร์เพียงเพื่อเปิดหน้าต่าง หากยังใช้ Server x64 ชุดดันเจี้ยนล่าสุดเดิม

การใช้งาน
- GM3/GM2/GM1/MASTER เปิดหน้าต่างได้ ตามสิทธิ์ที่มีอยู่แล้ว
- AI และเรียกผู้เล่นมาหา ต้องเป็น MASTER
- ปุ่มลัดเติมคำสั่งในช่องพิมพ์ก่อน แก้จำนวน/แมพ/ชื่อ แล้วกด Run หรือ Enter
- AI status, AI list, Hunt prison 27/0, Hunt tiger 30/0, Hunt prison 2 227/0
- Shop 25, AFK 25, หยุดล่าเฉพาะแมพ, หยุดร้าน/AFK และหยุด AI ทุกโหมด
- ย้ายไปหาผู้เล่น, เรียกผู้เล่น, วาร์ป gate, วาร์ปพิกัด และ Abyss GM test
- คำสั่ง GM อื่นที่มีอยู่แล้ว พิมพ์ในช่องได้โดยตรง
- ปุ่ม Move/Recall ใช้ CharacterName เป็นตัวอย่าง ต้องเปลี่ยนเป็นชื่อจริงก่อน Run
- คำสั่งล่า: /ranlife_hunt จำนวน แมพหลัก แมพย่อย รัศมี
  จำนวน 1–450, รัศมี 50–300; ตัวอย่าง /ranlife_hunt 25 27 0 150
- Stop hunt 27/0 หยุดเฉพาะแมพ 27/0 หากล่าที่อื่นให้แก้เลขแมพก่อน Run
- กดลูกศรขึ้น/ลงในช่องพิมพ์เพื่อเรียกประวัติ 50 คำสั่ง; เก็บ output 200 บรรทัด
- Clear output ล้างเฉพาะข้อความในหน้าต่าง ประวัติและ output ไม่เขียนลงดิสก์
- /pvp abyss เป็นห้องทดสอบ GM ซึ่งแยกจากโควต้าเข้าดันปกติ

ข้อความ Command handled หมายถึง parser รับคำสั่งแล้ว ต้องอ่าน feedback ว่าฝั่งเซิร์ฟเวอร์สำเร็จหรือไม่
หน้าต่างแสดงข้อความจาก parser และแชต feedback ชื่อ RanLife; ไม่ได้ใช้ชื่อแชตเป็นหลักฐานยืนยันผล

วิธีทดสอบในเกม
1. บัญชีผู้เล่นทั่วไป: /gmc ต้องเปิดไม่ได้ และช่องแชตยังพิมพ์ได้ตามปกติ
2. MASTER: /gmc เปิดหน้าต่าง คลิก AI status แล้ว Run ต้องเห็น feedback ของ /ranlife_status
3. คลิก AI list แก้หน้าเป็น 2 แล้ว Enter; ทดสอบลูกศรขึ้น/ลง คืนคำสั่งก่อนหน้าและข้อความที่ยังไม่ส่ง
4. คลิก Hunt prison แก้จำนวนเป็น 1 แล้ว Run; ตรวจ AI 1 ตัวที่ 27/0 ตามระบบเดิม
5. คลิก Stop hunt 27/0 แล้ว Run; ตรวจว่าโหมดล่าของแมพนี้หยุด
6. ปิด/เปิดหน้าต่าง ทดสอบช่องแชต ช่องพิมพ์อื่น และการออกเกม/เปลี่ยนตัวละคร

การตรวจอัตโนมัติและข้อจำกัด
ดู Validation/FinalVerification.json และรายงานข้างเคียง
บิลด์ Release, ทดสอบ policy/history 120 ข้อต่อสถาปัตยกรรม และตรวจ loader/imports แบบไม่เรียก EXE entry point
ตรวจคีย์ GUI 44/44 และอ่าน XML เข้ารหัสด้วย native loader ผ่าน
ยังไม่ได้เชื่อมเซิร์ฟเวอร์/รันคำสั่ง GM/ทดสอบหน้าต่างในเกมจริง จึงไม่อ้างผล gameplay pass
ไม่ได้รัน SQL, ไม่เปลี่ยนตัวละครผู้เล่น, ไม่สั่ง AI และไม่ได้ deploy ไปโฟลเดอร์ตัวรันจริง

Optional-Abyss-WaveFix เป็นสำเนา INI แก้กระจายมอนสเตอร์/เริ่ม wave ถัดไปที่ส่งก่อนหน้านี้
ไม่จำเป็นสำหรับ GM Console; หากติดตั้ง fix นี้แล้วไม่ต้องวางซ้ำ
'''

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest().upper()
def js(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2), encoding='utf-8')
def copy(source, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source,dest)
    assert sha(source)==sha(dest)
def machine(path):
    b=path.read_bytes(); assert b[:2]==b'MZ'
    o=struct.unpack_from('<I',b,60)[0]; assert b[o:o+4]==b'PE\0\0'
    return struct.unpack_from('<H',b,o+4)[0]

def stage():
    assert not OUT.exists(), 'Never overwrite an existing package'
    OUT.mkdir()
    for folder,arch in (('Client-x86',0x14c),('Server-x64',0x8664)):
        target=OUT/folder; target.mkdir()
        for p in (BASE/folder).glob('*.dll'):
            assert machine(p)==arch, str(p)
            copy(p,target/p.name)
    copy(Path(r'D:\Global Ran\Global Ran 195\Abyss-WaveFix-20261101-01\Server-x64\Data\GLogicServer\AbyssInvasion.ini'),
         OUT/'Optional-Abyss-WaveFix/Server-x64/Data/GLogicServer/AbyssInvasion.ini')
    (OUT/'00-README-TH.txt').write_text(README,encoding='utf-8-sig')
    print('STAGED overlay runtime DLLs and instructions; no EXEs released yet')

def finalize():
    assert OUT.exists() and not MIRROR.exists()
    policy=json.loads((TESTS/'PolicyResults.json').read_text(encoding='utf-8-sig'))
    assert policy['Status']=='PASS' and policy['ChecksPerArchitecture']==120
    assert policy['Architectures']==['x86','x64'] and not policy['ServerStarted'] and not policy['GameStarted']
    for row in policy['InputHashes']: assert sha(Path(row['Path']))==row['Hash']
    assert '44/44' in (TESTS/'UIAssetsAndFocusReview.txt').read_text(encoding='utf-8-sig')
    for arch in ('Release','x64/Release'):
        obj=ROOT/'_Build'/arch/'Lib_ClientUI/GMConsoleWindow.obj'
        assert obj.stat().st_mtime >= max((ROOT/SOURCES[i]).stat().st_mtime for i in (0,1,2))
    builds=[]
    for name in ('MiniA-x86','Servers-x64'):
        row=json.loads((LOGS/(name+'-results.json')).read_text(encoding='utf-8-sig'))
        assert row['ExitCode']==0 and not row['ServerOrSQLStarted']
        builds.append(row)
    cutoff=min(datetime.datetime.fromisoformat(x['StartedUTC'].replace('Z','+00:00')).timestamp() for x in builds)
    binaries=[(ROOT/'_Bin/Release/MiniA.exe',OUT/'Client-x86/MiniA.exe',0x14c)]
    binaries += [(ROOT/'_Bin/x64/Release'/n,OUT/'Server-x64'/n,0x8664) for n in SERVERS]
    for source,dest,arch in binaries:
        assert source.stat().st_mtime>=cutoff and machine(source)==arch
        copy(source,dest)
    copy(OUT/'Server-x64/ServerSession.exe',OUT/'Server-x64/ServerSessiongl.exe')
    for folder,binfolder in (('Client-x86','_Bin/Release'),('Server-x64','_Bin/x64/Release')):
        copy(ROOT/binfolder/'BugTrap.dll',OUT/folder/'BugTrap.dll')
    verification=OUT/'Validation'; verification.mkdir()
    js(verification/'BuildResults.json',builds)
    records=[]
    for relative in SOURCES:
        path=ROOT/relative
        records.append({'path':str(path),'SHA256':sha(path),'bytes':path.stat().st_size})
        copy(path,OUT/'SourceChanges'/relative)
        old=ROOT/'change-reviews/GMConsole-20261101-01/Backup'/relative
        if old.exists():
            diff=''.join(difflib.unified_diff(old.read_bytes().decode('latin1').splitlines(True),path.read_bytes().decode('latin1').splitlines(True),fromfile=relative+' before',tofile=relative))
            (verification/(path.name+'.diff')).write_text(diff,encoding='utf-8')
    js(verification/'FinalSourceHashes.json',records)
    copy(ROOT/'Tools/TestGMConsolePolicy.cpp',OUT/'SourceChanges/Tools/TestGMConsolePolicy.cpp')
    for p in TESTS.rglob('*'):
        if p.is_file() and p.suffix.lower() in ('.txt','.json'):
            copy(p,verification/'Tests'/p.relative_to(TESTS))
    runtime=[]
    for source,dest,arch in binaries:
        folder=dest.parent
        probe=ROOT/'test-results/Global195-MixedArch-20261028-02'/('Probe-x86.exe' if arch==0x14c else 'Probe-x64.exe')
        deps=['BugTrap.dll','mfc140.dll','msvcp140.dll','vcruntime140.dll','ucrtbase.dll','dbghelp.dll']
        r=subprocess.run([str(probe),str(dest),str(folder),str(folder)]+deps,cwd=folder,capture_output=True,text=True,errors='replace')
        runtime.append(dict(executable=dest.name,machine=hex(arch),exitCode=r.returncode,stdout=r.stdout,stderr=r.stderr))
        assert r.returncode==0, runtime[-1]
    js(verification/'RuntimeLoader.json',runtime)
    manifests=[]
    for folder in ('Client-x86','Server-x64'):
        files=[dict(path=str(p.relative_to(OUT/folder)).replace('\\','/'),SHA256=sha(p),bytes=p.stat().st_size) for p in sorted((OUT/folder).rglob('*')) if p.is_file()]
        js(OUT/folder/'FileManifest.json',files)
        manifests+=files
    js(verification/'FinalVerification.json',dict(status='PASS',builds=len(builds),executables=5,
       policyChecksPerArchitecture=120,policyArchitectures=['x86','x64'],guiKeys=44,loaderContexts=len(runtime),
       packetChanges=False,databaseChanges=False,gameplayTested=False,serverStarted=False,deployed=False))
    (OUT/'Optional-Abyss-WaveFix/00-README-TH.txt').write_text(
        'ไฟล์เสริมจาก Abyss-WaveFix-20261101-01 ไม่จำเป็นสำหรับ GM Console\n'
        'หากลง fix แล้ว ไม่ต้องวางซ้ำ หากต้องการลง ให้วาง INI ใน Data/GLogicServer ของ Agent และ Field ให้ตรงกัน\n'
        'มีผลกับห้องดันเจี้ยนที่สร้างใหม่ ห้องที่เริ่มไปแล้วใช้ค่าเดิม การออกแมพอย่างเดียวไม่ปลดสมาชิกจากห้อง Agent\n'
        'ทดสอบด้วยตัวละคร/ปาร์ตี้ใหม่ที่ไม่ได้ค้างห้อง หรือรอห้องเดิมจบ ไม่ต้องรัน SQL เพิ่ม\n',encoding='utf-8-sig')
    zips=[]
    for folder,name in (('Client-x86','01-Client-x86-GMConsole.zip'),('Server-x64','02-Server-x64-GMConsole.zip')):
        path=OUT/name
        with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
            for p in sorted((OUT/folder).rglob('*')):
                if p.is_file(): z.write(p,str(p.relative_to(OUT)).replace('\\','/'))
            z.write(OUT/'00-README-TH.txt','00-README-TH.txt')
            if folder=='Server-x64':
                for p in sorted((OUT/'Optional-Abyss-WaveFix').rglob('*')):
                    if p.is_file(): z.write(p,str(p.relative_to(OUT)).replace('\\','/'))
        with zipfile.ZipFile(path) as z:
            assert z.testzip() is None
            for p in sorted((OUT/folder).rglob('*')):
                if p.is_file(): assert hashlib.sha256(z.read(str(p.relative_to(OUT)).replace('\\','/'))).hexdigest().upper()==sha(p)
        zips.append(dict(name=name,bytes=path.stat().st_size,SHA256=sha(path)))
    js(OUT/'PackageVerification.json',zips)
    (OUT/'SHA256SUMS.txt').write_text(''.join(x['SHA256']+'  '+x['name']+'\n' for x in zips),encoding='ascii')
    shutil.copytree(OUT,MIRROR)
    for p in OUT.rglob('*'):
        if p.is_file(): assert sha(p)==sha(MIRROR/p.relative_to(OUT))
    print('PASS build, source diff, loader, ZIP contents and final mirror checks: '+str(MIRROR))

if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('mode',choices=['stage','finalize'])
    args=parser.parse_args(); stage() if args.mode=='stage' else finalize()

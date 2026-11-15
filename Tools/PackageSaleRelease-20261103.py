from pathlib import Path
import hashlib
import json
import shutil
import struct
import subprocess
import zipfile


ROOT = Path(r'F:\srcuf64bit')
GAME_DATA = Path(r'D:\RAN RETURN 150\RAN RETURN 150')
BASE = ROOT / 'GMConsole-Control-Thai-20261102-01'
LOGS = ROOT / 'build-logs/SaleRelease-20261103-01'
OUT = ROOT / 'RAN-RETURN-150-Build-20261103-01'
TOOLS = ('EditorItem', 'EditorSkill', 'EditorMobNpc', 'EditorNpcAction', 'EditorQuest',
         'EditorLevel', 'EditorMapsList', 'EditorSkinChar', 'EditorSkinPiece', 'EditorItemMix',
         'EditorTaxi', 'EditorActivity', 'EditorCodex', 'EditorText', 'EditGenItem',
         'CryptionRCC', 'FileCrypt', 'GameViewer', 'GMTool', 'GameEmulator')
SERVERS = ('ServerAgent', 'ServerField', 'ServerLogin', 'ServerSession')


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def copy(source, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)
    assert sha(source) == sha(target)


def machine(path):
    data = path.read_bytes()
    offset = struct.unpack_from('<I', data, 60)[0]
    assert data[:2] == b'MZ' and data[offset:offset+4] == b'PE\0\0', str(path)
    return struct.unpack_from('<H', data, offset+4)[0]


def save_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding='utf-8')


def current_build_outputs():
    builds = {}
    for report in sorted(LOGS.glob('*/Results.json')):
        for build in json.loads(report.read_text(encoding='utf-8-sig')):
            previous = builds.get(build['Target'])
            if not previous or build['FinishedUTC'] > previous['FinishedUTC']:
                builds[build['Target']] = build
    expected = {'MiniA', 'Servers-x64', *TOOLS}
    assert expected <= builds.keys(), sorted(expected - builds.keys())
    for name in expected:
        assert builds[name]['ExitCode'] == 0, (name, builds[name]['Log'])
    outputs = {item['Name']: item for build in builds.values() for item in build['Outputs']}
    assert set(outputs) == {'MiniA', *SERVERS, *TOOLS}
    for item in outputs.values():
        assert sha(Path(item['Path'])) == item['SHA256'], item['Path']
    return builds, outputs


def copy_runtime(role, arch):
    base_role = 'Server-x64' if arch == 0x8664 else 'Client-x86'
    for dll in (BASE / base_role).glob('*.dll'):
        assert machine(dll) == arch, str(dll)
        copy(dll, OUT / role / dll.name)
    bugtrap = ROOT / ('_Bin/x64/Release/BugTrap.dll' if arch == 0x8664 else '_Bin/Release/BugTrap.dll')
    assert machine(bugtrap) == arch
    copy(bugtrap, OUT / role / 'BugTrap.dll')


def verify_loader(exe, arch):
    suffix = 'x64' if arch == 0x8664 else 'x86'
    probe = ROOT / 'test-results/Global195-MixedArch-20261028-02' / f'Probe-{suffix}.exe'
    dlls = ['BugTrap.dll', 'mfc140.dll', 'msvcp140.dll', 'vcruntime140.dll', 'ucrtbase.dll', 'dbghelp.dll']
    result = subprocess.run([str(probe), str(exe), str(exe.parent), str(exe.parent), *dlls],
                            cwd=exe.parent, capture_output=True, text=True, errors='replace', timeout=30)
    return dict(file=exe.relative_to(OUT).as_posix(), machine=hex(arch), exitCode=result.returncode,
                output=result.stdout, error=result.stderr)


POST = '''ขาย RAN RETURN 150 | Data + Source

ซอร์ส C++ พร้อมโปรเจกต์ Visual Studio และดาต้าเกม
บิลด์ Release ใหม่วันที่ 03/11/2026 รวม 25 EXE จากซอร์สชุดเดียวกัน

ตัวเกมและเครื่องมือบิลด์ใหม่
• MiniA.exe x86 สำหรับผู้เล่น
• ServerAgent, ServerField, ServerLogin และ ServerSession x64
• Editor x86 14 ตัวสำหรับ Item, Skill, Mob/NPC, NPC Action, Quest, Level, MapsList, SkinChar, SkinPiece, ItemMix, Taxi, Activity, Codex และ Text
• เครื่องมือ x86 อีก 6 ตัว ได้แก่ EditGenItem, CryptionRCC, FileCrypt, GameViewer, GMTool และ GameEmulator
• แยกไฟล์ Client, Server และ Tools พร้อม DLL ตามสถาปัตยกรรม

ดันเจี้ยนและกิจกรรม
• เมืองหิมะ ดันล่ามอนและบอสแบบปาร์ตี้ แยกห้องและกำหนดสิทธิ์เข้ารายวันได้
• มอนเตอร์เวฟ ตั้งไว้ 10 เวฟ เวฟละ 15 นาที เคลียร์หมดแล้วขึ้นเวฟถัดไปทันที บอสเวฟ 9 และ 10
• ปรับชนิดมอน จำนวน จุดเกิด รัศมี และเวลาผ่าน INI รองรับสูงสุด 32 เวฟ
• ทั้งสองดันมีแท็บ หัวหน้าต่าง รายละเอียดและแถบนับเวลาภาษาไทย พร้อมบัตรรีเซ็ตแยกดัน
• มี Tyranny, School Wars, CTF และ Emperium

RanLife AI และ GM Console
• มีชุดสร้างและจัดกลุ่ม AI 500 ตัว แบ่งล่า ตั้งร้าน และ AFK
• AI ล่าพัฒนาได้ถึงเลเวล 135 ใช้สกิล 127 ตามสาย นักเวทย์ซัพพอร์ตฮีลและบัฟปาร์ตี้ได้
• เก็บของ คัดอุปกรณ์ ตีบวก ขายของส่วนเกินให้ NPC แล้วซื้อยา ลูกธนู หรือยันต์
• ชุดร้านค้า AI 25 ร้าน รับของดรอปมาตั้งขาย กำหนดราคาตามประเภทและประกาศพร้อมลิงก์สินค้าได้ตามเงื่อนไข
• GM Console ภาษาไทยสั่งปล่อย หยุด และดูสถานะ AI จัดปาร์ตี้ 2–8 คน และสร้างกิลด์ตามกติกาเกม
• สั่ง AI เข้ารบตามฝ่ายในกิจกรรม ตี Tower ของ Tyranny และ Crystal ของ Emperium

AutoBot และระบบออฟไลน์
• AutoBot และยา HP/MP/SP ผ่าน F5/F6
• Offline Bot ล่าต่อฝั่งเซิร์ฟเวอร์หลังปิดเกม ตามสิทธิ์และแมพที่กำหนด รองรับยาและอาหารสัตว์จากกระเป๋า
• Offline AFK รับรางวัลตามโซนและเวลา พร้อมบันทึกผลฝั่งเซิร์ฟเวอร์

ดาต้าและชุดเสริม
• ดาต้าไอเทม สกิล มอนสเตอร์ NPC เควสต์ แผนที่ มินิแมพ UI โมเดล Texture แอนิเมชัน เสียง และเอฟเฟกต์
• ระบบเกมพื้นฐานมีปาร์ตี้ กิลด์ แลกเปลี่ยน ตลาด คลัง ผสมไอเทม ตีบวก สัตว์เลี้ยง ยานพาหนะ และหน้าต่างดูบอส
• มี INI และ SQL ของระบบที่ต้องติดตั้งฐานข้อมูล รวมถึงแพ็กเสริมไอเทมและออร่า INTER แยกเป็นเซ็ต
• ชุดปรับ Global195 มีบอทใช้สกิลอย่างเดียว เปิดปิดเก็บกล่องบัฟ จำกัด 3 จอ และจุดรถบัสเพิ่ม

ระบบ AI, Offline และดันรายวันใช้ไฟล์ตั้งค่าและ SQL ตามชุดที่ส่งมอบ
สนใจทักสอบถามรายการไฟล์และแพ็กเสริมที่ต้องการได้ครับ
'''


def main():
    builds, outputs = current_build_outputs()
    marker = OUT / '.sale-release-staging'
    assert not (OUT / 'PackageVerification.json').exists(), 'Preserve the completed package.'
    if OUT.exists():
        assert marker.is_file(), 'Preserve the existing directory.'
    else:
        OUT.mkdir()
        marker.write_text('SaleRelease-20261103-01', encoding='ascii')
    executables = []
    for role, names, arch in [('Client-x86', ('MiniA',), 0x14c), ('Server-x64', SERVERS, 0x8664),
                               ('Tools-x86', TOOLS, 0x14c)]:
        copy_runtime(role, arch)
        for name in names:
            source = Path(outputs[name]['Path'])
            assert machine(source) == arch
            destination = OUT / role / f'{name}.exe'
            copy(source, destination)
            executables.append((destination, arch))

    copy(OUT / 'Server-x64/ServerSession.exe', OUT / 'Server-x64/ServerSessiongl.exe')

    copy(GAME_DATA / 'Data/Gui/gameintext.xml', OUT / 'Client-x86/Data/Gui/gameintext.xml')
    for name in ('mh1.ini', 'AbyssInvasion.ini'):
        copy(GAME_DATA / 'Data/glogicserver' / name, OUT / 'Server-x64/Data/GLogicServer' / name)

    loader = [verify_loader(exe, arch) for exe, arch in executables]
    save_json(OUT / 'LoaderVerification.json', loader)
    assert all(item['exitCode'] == 0 for item in loader), [item for item in loader if item['exitCode'] != 0]
    save_json(OUT / 'BuildVerification.json', dict(status='PASS', builds=builds, executables=len(executables),
              toolExecutables=len(TOOLS), loaderContexts=len(loader), gameOrServerStarted=False,
              editorWindowsOpened=False, liveDatabaseTested=False, deployed=False))
    (OUT / 'โพสต์ขาย-อัปเดต.txt').write_text(POST, encoding='utf-8-sig')
    readme = '''RAN RETURN 150 ชุดบิลด์ Release วันที่ 03/11/2026

Client-x86 มี MiniA และไฟล์ภาษาเมืองหิมะ/มอนเตอร์เวฟ
Server-x64 มี Agent, Field, Login, Session และ INI ดันเจี้ยนสองไฟล์
ServerSessiongl.exe เป็นสำเนาของ ServerSession.exe สำหรับชุดที่ใช้ชื่อไฟล์เดิม
Tools-x86 มีเครื่องมือ 20 ตัว

ใช้กับ Data ตัวเต็มของชุด RAN RETURN 150 และค่าฐานข้อมูลของปลายทาง
วางเครื่องมือในโฟลเดอร์ทำงานที่เข้าถึง Data และ Textures ของชุดที่ต้องการแก้
แต่ละโฟลเดอร์มี DLL ตามสถาปัตยกรรมของตัวรัน
ตรวจบิลด์ Release, PE และ DLL imports ครบ 25 EXE
การตรวจครั้งนี้ใช้ตัวตรวจโหลดไฟล์โดยไม่เรียกโปรแกรมจริง จึงยังไม่มีผลทดสอบเข้าเกมหรือเปิดดาต้าจาก Editor
'''
    (OUT / '00-README-TH.txt').write_text(readme, encoding='utf-8-sig')
    archives = []
    for number, role in enumerate(('Client-x86', 'Server-x64', 'Tools-x86'), 1):
        archive = OUT / f'{number:02d}-{role}.zip'
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
            for path in sorted((OUT / role).rglob('*')):
                if path.is_file():
                    z.write(path, path.relative_to(OUT).as_posix())
            z.write(OUT / '00-README-TH.txt', '00-README-TH.txt')
        with zipfile.ZipFile(archive) as z:
            assert z.testzip() is None
            for entry in z.infolist():
                assert hashlib.sha256(z.read(entry)).hexdigest().upper() == sha(OUT / entry.filename)
        archives.append(dict(file=archive.name, bytes=archive.stat().st_size, SHA256=sha(archive)))
    save_json(OUT / 'PackageVerification.json', archives)
    print('PASS 25 rebuilt EXEs, 25 native loader checks, three archives and updated sale post')
    print(OUT)


if __name__ == '__main__':
    main()

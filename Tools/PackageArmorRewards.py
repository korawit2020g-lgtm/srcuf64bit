"""Package the latest armor definitions, curated rewards and matching binaries."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import shutil
import struct
import zipfile

from InstallArmorExpansion import safe_child

ROOT=Path(__file__).resolve().parents[1]
GAME=Path(r'D:\Global Ran\Global Ran 195')


def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def read(path): return json.loads(path.read_text(encoding='utf-8-sig'))
def save(path,value):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('x',encoding='utf-8') as f: json.dump(value,f,ensure_ascii=False,indent=2)


def package(work,data,output,build_report):
    work,data,output=(x.resolve() for x in (work,data,output))
    if output.exists() or output.parent!=GAME.resolve(): raise ValueError('Use a new package directly below the authorized game')
    preparation=read(data/'Preparation.json')
    if preparation['status']!='STAGED': raise ValueError('Data preparation incomplete')
    protected=read(work/'Inputs.json')
    for row in protected:
        if sha(GAME/row['relative'])!=row['sha256']: raise ValueError('Latest user inputs changed: '+row['relative'])
    ref=read(data/'Reference-Input.json')
    if sha(Path(ref['path']))!=ref['sha256']: raise ValueError('Reference recipes changed')
    report=read(build_report)
    if report.get('Status',report.get('status'))!='PASS': raise ValueError('A final passing build report is required')
    payload={}
    # Include the preceding armor feature's resources using CURRENT game bytes.
    # New item/crow/mix archives below always supersede the preceding package.
    armor=read(GAME/'Armor-Equipment-Latest/Install-Manifest.json')
    for row in armor['files']:
        rel=row['relative']
        if rel.startswith('Data/Glogic/'): continue
        source=safe_child(GAME,rel)
        payload[('Client',rel)]=source
    for source in sorted((data/'Ready').rglob('*')):
        if source.is_file():
            rel=source.relative_to(data/'Ready').as_posix()
            payload[('Client',rel)]=source;payload[('Server',rel)]=source
    for side,rel,source,machine in [('Client','MiniA.exe',ROOT/'_Bin/Release/MiniA.exe',0x14c),
                                  ('Server','ServerField.exe',ROOT/'_Bin/x64/Release/ServerField.exe',0x8664)]:
        raw=source.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
        if raw[:2]!=b'MZ' or struct.unpack_from('<H',raw,pe+4)[0]!=machine: raise ValueError('Binary architecture mismatch')
        payload[side,rel]=source
    # Snapshot exact content hashes before copying anything to the package.
    packaged=[];install={}
    for (side,rel),source in payload.items():
        value=sha(source);dest=safe_child(GAME,rel)
        row=dict(side=side,relative=rel,source=str(source),sha256=value,bytes=source.stat().st_size)
        packaged.append(row)
        if not dest.exists() or sha(dest)!=value:
            if rel in install and install[rel]['sha256']!=value: raise ValueError('Client/server data diverged')
            install.setdefault(rel,dict(relative=rel,sha256=value,packageSide=side,server=side=='Server',
                                        action='replace' if dest.exists() else 'add',
                                        originalSHA256=sha(dest) if dest.exists() else None))
    output.mkdir()
    for row in packaged:
        dest=safe_child(output/row['side'],row['relative']);dest.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(Path(row['source']),dest)
        if sha(dest)!=row['sha256']:raise ValueError('Copied package input changed')
    docs=output/'Docs';docs.mkdir()
    for source in (data/'Docs').iterdir():
        if source.is_file():shutil.copy2(source,docs/source.name)
    for name in ('Selected-Routes.csv','Existing-Global260-Armor-Bridges.csv','Approved-Rate-Cost-Analysis.json'):
        shutil.copy2(work/'Selection'/name,docs/name)
    shutil.copy2(GAME/'Armor-Equipment-Latest/Catalog/Catalog.html',docs/'Armor-Catalog.html')
    for name in ('Catalog-All-Armor-200-260.csv','Catalog-New-Armor.csv'):
        shutil.copy2(GAME/'Armor-Equipment-Latest/Catalog'/name,docs/name)
    verification=output/'Verification';verification.mkdir()
    shutil.copy2(data/'Preparation.json',verification/'Data-Preparation.json')
    shutil.copy2(build_report,verification/'Build-Summary.json')
    source_hashes={str(p.relative_to(ROOT)):sha(p) for p in [ROOT/'Lib_Client/G-Logic'/name for name in
                   ['ArmorRewardsCraftPolicy.h','Global260CraftPolicy.h','Global260CraftTransaction.h',
                    'GLChar.h','GLCharInvenMsg.cpp','GLCharInvenMsg2.cpp']]}
    save(verification/'Source-Hashes.json',source_hashes)
    manifest=dict(status='PACKAGE_READY',game=str(GAME),data=str(data),work=str(work),
                  oldRecipes=164,newRecipes=160,totalRecipes=324,files=list(install.values()),
                  packagedFiles=packaged,sqlUsed=False,liveGameTested=False)
    save(output/'Install-Manifest.json',manifest)
    readme='''เกราะและดรอป/ผสมล่าสุด — ใช้ข้อมูลที่ผู้ใช้เซฟล่าสุดเป็นฐาน

เส้นทาง: ชุดฟาร์ม200 (เก็บไว้ใช้หลังจุติ) → ฐาน205 → 207 → 210 → 215 → 225 → 230 → Global260 ขั้น2 → ขั้น3
คัด CHAMPION ถาวรครบ5อาชีพ 4ชิ้นต่อขั้น ไม่เพิ่มค่าสเตตัสและไม่เพิ่มสายให้ชุดฐาน
พัก CUSTOM/ของจำกัดเวลาและรายการนอกเส้นทาง: Docs/Held-Out-Imports.json

โอกาสสำเร็จและ Keep
205→207 90% ไม่ Keep: ผสมพลาดเสียชุดฐานพร้อมวัสดุ/เงิน
207→210 90%, 210→215 85%, 215→225 80%, 225→230 75%: Keep ชิ้นหลักเมื่อพลาด
230→Global260ขั้น2 70%: Keep ชุด230เมื่อพลาด
สูตร Global260 เดิมขั้น2 70%: ไม่ Keep ของต้นแบบดรอป
Global260ขั้น2→ขั้น3 60%: Keep ขั้น2เมื่อพลาด
ทุกสูตรเสียเงินและวัตถุดิบเมื่อพลาด และเมื่อสำเร็จจะใช้ชิ้นหลักไปด้วย
Keep เป็นกติกาตามสูตร/ขั้น ไม่ตรวจประวัติแยกรายชิ้นว่าตกจากบอสหรือผสมมา
ดังนั้นชุด210/215/225/230ที่บอสสุ่มให้ ใช้สูตรขั้นถัดไปจะ Keep ตามกติกาขั้นนั้นด้วย
ไม่รับของตีบวก ออปชันสุ่ม คอสตูม หรือของดัดแปลงเป็นชิ้นหลัก และผสมครั้งละ1ชิ้น

สูตรและการเลือกสาย
เพิ่ม160สูตร key526–685 รวมสูตรจริง324สูตร
เก็บสูตรเดิม164สูตรไว้:8สูตรทั่วไปเดิมไม่แตะ;156Global260ปรับเฉพาะเรทและKeep
100สูตรช่วง205–230 แยก5อาชีพ4ชิ้น ครบ5ช่วง
60สูตร230→Global260ขั้น2 เลือกตามอาชีพ/ชิ้น/สาย โดยใช้โลหะ POW20,DEX21,SPI(INT)22 + น้ำแข็ง5 + ผลึกเวฟ5 + เงิน100000
ใช้จำนวนโลหะต่างกันเพื่อให้ระบบผสมเดิมแยกผลลัพธ์3สายได้ ไม่ให้ส่วนผสมเดียวกันออกผิดสาย
สูตรเก่า260ยังใช้จำนวนวัสดุและได้ของเดิม;สูตรใหม่ให้ Global260ขั้น2รหัสเดิม ไม่สร้างของ260ซ้ำชุด
ตารางละเอียด: Docs/Craft-Recipes.csv และ Old-Recipes-Rate-Keep-Changes.json

ดรอปใหม่ (โอกาสฐานก่อนบัฟ/ตัวคูณ หนึ่งชิ้นสุ่มจาก20ชิ้น ไม่ใช่ต่อผู้เล่น)
65/30 ผีเสื้อกลายพันธุ์ R513: ชุด200 2%, ชุด205 0.5%
48/13 หัวหน้าหมีไทเทเนียม เวฟ1: ชุด205 5%
48/15 นักวิทยาศาสตร์กลายพันธุ์ เวฟ2: ชุด210 1%
48/16 Mosa เวฟ3: ชุด215 1%
48/22 เทพ Miya เวฟ4: ชุด225 20%
48/23 วิญญาณแห่งไฟ Lucian เวฟ5: ชุด230 10%
ของและวัตถุดิบที่เคยดรอปยังอยู่ทั้งหมด ไม่แก้เวลา/พิกัด/จำนวนมอนหรือ INI ดัน
ดรอปผูก CrowID ตามระบบเดิม ถ้าใช้ Crow เดียวกันในแมพอื่นจะใช้ตารางดรอปนี้ด้วย

ติดตั้ง
ปิดโปรแกรมเกม/เซิร์ฟเวอร์/Editor ก่อนเสมอ
Client/ วางเนื้อหาลงราก client โดยคง Data และ Textures ตามพาธ พร้อม MiniA.exe
Server/ วางเนื้อหาลงราก server พร้อม ServerField.exe ใหม่
ห้ามใช้แค่ ItemMix ใหม่กับ ServerField เก่า เพราะตัวเก่าตรวจสูตรเดิมและสำเร็จ100%
สำหรับ D:\\Global Ran\\Global Ran 195 ดู Install-State.json: INSTALLED หมายถึงลงแล้ว
สำรองเฉพาะไฟล์ที่ถูกแทนที่ใน Backup-Before-Install ไม่สำรองทั้งเกม
ไม่ใช้ SQL และไม่มีการแก้โปรโตคอลหรือโครงสร้างฐานข้อมูล

ทดสอบ
เปิดหน้าผสมเดิม ตรวจหมวดเสื้อ/กางเกง/ถุงมือ/รองเท้า และเรทจากตาราง
ใช้ไอเท็มเปล่า+วัสดุครบ+ช่องว่างกระเป๋า ทดสอบขั้น205→207 และขั้น207→210ทั้งสำเร็จ/พลาด
ขั้นแรกพลาดชิ้น205หาย;ขั้นต่อไปพลาดชิ้นหลักยังอยู่ วัสดุ/เงินลดและไม่มีของผลลัพธ์
ทดสอบสูตร260เก่าและ230→260ใหม่ให้ได้ ItemID เดียวกันตามสายที่เลือก
ทดสอบบอส/มอนตามตาราง ตรวจของเดิมยังตก และสุ่มครบ5อาชีพ ไม่ใช่ได้ทุกชิ้นต่อการฆ่า
ผลตรวจออฟไลน์อยู่ Verification; การทดสอบนี้ไม่แทนการลงดัน/ผสมและบันทึกฐานข้อมูลจริง
'''
    (output/'README-TH.txt').write_text(readme,encoding='utf-8-sig')
    return dict(output=str(output),clientFiles=sum(r['side']=='Client' for r in packaged),
                serverFiles=sum(r['side']=='Server' for r in packaged),localInstallChanges=len(install))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--work',type=Path,required=True);p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True);p.add_argument('--build-report',type=Path,required=True)
    a=p.parse_args();print(json.dumps(package(a.work,a.data,a.output,a.build_report),ensure_ascii=False,indent=2))

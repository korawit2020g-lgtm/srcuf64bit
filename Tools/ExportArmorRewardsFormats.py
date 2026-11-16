"""Export current armor data as editor files, decoded references and ready RCCs.

Never writes into the game's Data/Textures or overwrites an existing export.
"""
import argparse
import csv
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import struct
import zipfile
import shutil

from PrepareGlobal260Progression import Cipher, byte_table, outer
from PrepareGlobal260Content import item_records
from PrepareGlobal260ItemsMix import mix_records
from BuildArmorRewardsData import archive_patch
from InstallArmorExpansion import safe_child

ROOT=Path(__file__).resolve().parents[1]
GAME=Path(r'D:\Global Ran\Global Ran 195')
PACK=GAME/'Armor-Rewards-Latest'


def sha(raw):return hashlib.sha256(raw).hexdigest()
def save_json(path,value):
    with path.open('x',encoding='utf-8') as f:json.dump(value,f,ensure_ascii=False,indent=2)


def export():
    folders={name:safe_child(PACK,name) for name in
             ['Loose-GameFormat','Raw-Unencrypted','Encrypted-RCC']}
    metadata=PACK/'Format-Manifest.json'
    if metadata.exists() or any(p.exists() for p in folders.values()):
        raise ValueError('Preserve existing editable/export folders; use a reviewed new revision')
    manifest=json.loads((PACK/'Install-Manifest.json').read_text(encoding='utf-8'))
    cipher=Cipher(Path(r'D:\srcuf\_Build\GlobalRan195Data\GlobalRanCrypto.dll'))
    snapshots={};rows=[];codecs=[]

    def capture(rel):
        path=safe_child(GAME,rel)
        if rel not in snapshots:
            raw=path.read_bytes();info=path.stat()
            snapshots[rel]=dict(raw=raw,sha256=sha(raw),mtimeNs=info.st_mtime_ns)
        return snapshots[rel]['raw']

    def put(scope,rel,raw,source_rel):
        path=safe_child(folders[scope],rel)
        path.parent.mkdir(parents=True,exist_ok=True)
        with path.open('xb') as f:f.write(raw)
        stamp=snapshots[source_rel]['mtimeNs'];os.utime(path,ns=(stamp,stamp))
        rows.append(dict(scope=scope,relative=rel,source=source_rel,bytes=len(raw),sha256=sha(raw)))

    core=['Data/Glogic/'+n for n in
          ['item.isf','ItemStrTable.txt','crow.mnsf','ItemMix.ims','global260-recipes.ims']]
    for rel in core:capture(rel)
    # Native structural readers additionally prove that decoded byte streams
    # have valid counts and consume all records, without saving through an editor.
    _,_,items=item_records(capture('Data/Glogic/item.isf'))
    _,_,recipes=mix_records(capture('Data/Glogic/ItemMix.ims'))
    _,_,reference=mix_records(capture('Data/Glogic/global260-recipes.ims'))
    spec=importlib.util.spec_from_file_location('format_crow_parser',ROOT/'Global260-MaterialDrops-20261114-27/Authoring/CrowPatch.py')
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    crow_plain=capture('Data/Glogic/crow.mnsf')[132:].translate(byte_table('ARRAY_CROW_VER301'))
    _,crow_count,crows=module.parse(crow_plain)
    genfiles=set()
    for identity in [(65,30),(48,13),(48,15),(48,16),(48,22),(48,23)]:
        names=crows[identity]['gen']['genFileBytes'].decode('ascii')
        genfiles.update(s for s in names.split(';') if s)
    profiles=['Data/glogicserver/'+n for n in sorted(genfiles)]
    configs=['Data/glogicserver/mh1.ini','Data/glogicserver/AbyssInvasion.ini']
    assets=sorted({r['relative'] for r in manifest['packagedFiles']
                   if r['side']=='Client' and not r['relative'].lower().endswith(('.rcc','.exe'))
                   and (r['relative'].startswith(('Textures/','Data/Skin/','Data/Skinobject/','Data/Effect/')))})
    for rel in profiles+configs+assets:capture(rel)
    archive_names=['Data/Glogic/glogic.rcc','Data/glogicserver/glogicserver.rcc',
                   'Data/Skinobject/skinobject.rcc','Data/Effect/Effect.rcc']
    for rel in archive_names:capture(rel)
    # All source reads and counts succeed before creating the export folders.
    for path in folders.values():path.mkdir()
    for rel in core+profiles+configs+assets:
        raw=capture(rel);put('Loose-GameFormat',rel,raw,rel)
        if rel in assets:continue  # Native model/texture formats are already editable.
        filename=Path(rel).name
        if filename in ('item.isf','crow.mnsf','ItemMix.ims','global260-recipes.ims'):
            symbol=('ARRAY_ITEM_VER301' if filename=='item.isf' else
                    'ARRAY_CROW_VER301' if filename=='crow.mnsf' else 'ARRAY_ITEMMIX_VER301')
            table=byte_table(symbol);decoded=raw[:132]+raw[132:].translate(table)
            inverse=bytes(table.index(i) for i in range(256))
            reconstructed=decoded[:132]+decoded[132:].translate(inverse)
            if reconstructed!=raw:raise ValueError('Native byte-table roundtrip failed')
            target=rel+'.decoded.bin'
            put('Raw-Unencrypted',target,decoded,rel)
            codecs.append(dict(file=target,native=rel,kind='binary-reference-not-for-stock-editor',
                               codec=symbol,payloadOffset=132,roundtripExact=True))
        elif rel in profiles or filename=='ItemStrTable.txt':
            plain=cipher.transform(raw);text=cipher.text(raw)
            padding=plain[4+len(text):]
            if cipher.transform(raw[:4]+text+padding,True)!=raw:
                raise ValueError('Encrypted text roundtrip failed')
            target=rel+'.txt' if rel in profiles else 'Data/Glogic/ItemStrTable.cp874.txt'
            put('Raw-Unencrypted',target,text,rel)
            codecs.append(dict(file=target,native=rel,kind='text-reference-reencrypt-before-use',
                               encoding=('ASCII' if all(b<128 for b in text) else 'Legacy bytes preserved') if rel in profiles else 'Windows-874',
                               encryptionVersion=int.from_bytes(raw[:4],'little'),
                               originalPaddingBytes=len(padding),roundtripExact=True))
        else:
            put('Raw-Unencrypted',rel,raw,rel)
            codecs.append(dict(file=rel,native=rel,kind='current-plain-ini',roundtripExact=True))

    # Preserve every unrelated archive member. The ready copies reconcile only
    # the exported current loose files with their native outer-wrapped members.
    replacements={
        archive_names[0]:{Path(p).name:capture(p) for p in core},
        archive_names[1]:{Path(p).name:capture(p) for p in profiles},
        archive_names[2]:{Path(p).name:capture(p) for p in assets if p.lower().endswith('.cps')},
        archive_names[3]:{Path(p).name:capture(p) for p in assets if p.lower().endswith('.egp')},
    }
    archive_reports=[]
    for rel,updates in replacements.items():
        source=safe_child(GAME,rel);dest=safe_child(folders['Encrypted-RCC'],rel)
        if rel==archive_names[1]:
            # The native archive uses encrypted INIs; the loose INIs are plain.
            with zipfile.ZipFile(source) as z:
                names={n.lower():n for n in z.namelist()}
                for config in configs:
                    name=Path(config).name;old=outer(z.read(names[name.lower()]))
                    value=cipher.encode(old,capture(config))
                    if cipher.text(value)!=capture(config):raise ValueError('INI archive cipher mismatch')
                    updates[name]=value
        with zipfile.ZipFile(source) as z:
            names={n.lower():n for n in z.namelist()}
            changed=[n for n,v in updates.items() if n.lower() not in names or outer(z.read(names[n.lower()]))!=v]
        if not changed:
            put('Encrypted-RCC',rel,capture(rel),rel)
            archive_reports.append(dict(file=rel,sourceByteIdentical=True,reconciledMembers=[]))
        else:
            info=archive_patch(source,dest,updates)
            rows.append(dict(scope='Encrypted-RCC',relative=rel,source=rel,bytes=dest.stat().st_size,sha256=sha(dest.read_bytes())))
            archive_reports.append(dict(file=rel,sourceByteIdentical=False,reconciledMembers=changed,details=info))
        with zipfile.ZipFile(dest) as z:
            names={n.lower():n for n in z.namelist()}
            if z.testzip() is not None:raise ValueError('Ready RCC integrity failure')
            for name,value in updates.items():
                if outer(z.read(names[name.lower()]))!=value:raise ValueError('Ready RCC does not match native loose')
    # Human-readable report only; stock ItemMix editors load the encoded IMS.
    csv_path=folders['Raw-Unencrypted']/'ItemMix-Recipes-Reference.csv'
    with csv_path.open('x',encoding='utf-8-sig',newline='') as f:
        fields=['Key','Result','Rate','Gold','Level','Category']+[v for i in range(1,6) for v in (f'Input{i}',f'Qty{i}',f'Keep{i}')]
        writer=csv.DictWriter(f,fields);writer.writeheader()
        for key,(rec,_) in recipes.items():
            mid,sub=struct.unpack_from('<HH',rec,53)
            row=dict(Key=key,Result=f'{mid}/{sub}',Rate=struct.unpack_from('<I',rec,58)[0],
                     Gold=struct.unpack_from('<I',rec,62)[0],Level=struct.unpack_from('<H',rec,80)[0],
                     Category=struct.unpack_from('<H',rec,82)[0])
            for i in range(5):
                mid,sub,qty,keep=struct.unpack_from('<HHBI',rec,8+i*9)
                row.update({f'Input{i+1}':f'{mid}/{sub}',f'Qty{i+1}':qty,f'Keep{i+1}':bool(keep)})
            writer.writerow(row)
    for rel,snapshot in snapshots.items():
        if sha(safe_child(GAME,rel).read_bytes())!=snapshot['sha256']:
            raise ValueError('A live source file changed during export; preserve and review the snapshot')
    readme='''ไฟล์แยกรูปแบบ — อ้างอิงไฟล์ล่าสุดใน D:\\Global Ran\\Global Ran 195

1. Loose-GameFormat — ไฟล์แยกสำหรับเปิดแก้ด้วย Editor ของเรา
   item.isf → EditorItem; crow.mnsf → EditorCrow; ItemMix.ims → EditorItemMix
   คงการเข้ารหัส native ที่ Editor ต้องใช้; ไม่ใช่แฟ้ม RCC
   โมเดลและภาพอยู่ Data/Skin, Data/Skinobject, Data/Effect และ Textures ตามพาธจริง
   ใช้เครื่องมือในพาธจริงของ Global195 แล้วเลือกเปิดไฟล์แยกนี้

2. Raw-Unencrypted — ข้อความ/โครงสร้างที่ถอดรหัส สำหรับอ่านและตรวจแก้
   *.genitem.txt เป็นข้อความดรอป เปิดด้วย Notepad ได้ แต่ต้องเข้ารหัสคืนก่อนใช้ในเกม
   ItemStrTable.cp874.txt ใช้ encoding Windows-874 ตามต้นฉบับ
   *.decoded.bin เป็นไบนารีถอดรหัสสำหรับดูโครงสร้าง ไม่ใช้กับ Editor ปกติ/ไม่วางทับเกม
   ItemMix-Recipes-Reference.csv เป็นตารางอ้างอิง ไม่ใช่ CSV สำหรับ Import เข้า Editor โดยตรง
   ถ้าจะแก้สูตรจริง ให้เปิด Loose-GameFormat/Data/Glogic/ItemMix.ims ด้วย EditorItemMix

3. Encrypted-RCC — ไฟล์ RCC พร้อมใช้ โดยคงโครงสร้าง Data ตามพาธ
   Data/Glogic/glogic.rcc — ไอเท็ม/ข้อความ/มอน/สูตร
   Data/glogicserver/glogicserver.rcc — ตารางดรอปและ INI ดัน
   Data/Skinobject/skinobject.rcc — โมเดล CPS
   Data/Effect/Effect.rcc — เอฟเฟกต์
   ใช้คู่กับไฟล์ loose ของโมเดล X และภาพ DDS ซึ่งไม่ได้บรรจุใน RCC เหล่านี้

RCC ชุดนี้สร้างจาก snapshot ล่าสุดก่อนแก้ไขไฟล์แยกครั้งต่อไป
เมื่อแก้ไฟล์แยกเสร็จ ต้องแพ็ก RCC ใหม่ก่อนนำไปใช้งานโหมด ZIP
การแยกไฟล์รอบนี้ไม่เปลี่ยน Data หลัก/EXE/SQL/โอกาสผสมหรือค่าสเตตัส
ผลตรวจรหัสและรายชื่อไฟล์ดู Format-Manifest.json
'''
    (PACK/'README-Formats-TH.txt').write_text(readme,encoding='utf-8-sig')
    result=dict(status='PASS',gameRoot=str(GAME),outputRoot=str(PACK),productionModified=False,
                counts=dict(items=len(items),crow=crow_count,recipes=len(recipes),referenceRecipes=len(reference),
                            boundGenFiles=len(profiles),plainIni=len(configs),visualAssets=len(assets),readyArchives=4),
                files=rows,codecs=codecs,archives=archive_reports,
                sourceHashes={rel:s['sha256'] for rel,s in snapshots.items()})
    save_json(metadata,result)
    return {k:v for k,v in result.items() if k in ('status','outputRoot','productionModified','counts')}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.parse_args()
    print(json.dumps(export(),ensure_ascii=False,indent=2))

"""Assemble an armor-only client/server package and an auditable item catalog.

Builds a new directory; does not install or overwrite game data.
"""
import argparse
import base64
import collections
import csv
import hashlib
import html
import io
import json
import os
import re
import shutil
import struct
from pathlib import Path, PurePosixPath

from PIL import Image
from BuildArmorExpansionData import (Cipher, branch, classes, family, native_rows,
                                     SLOTS, sha)


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8'))


def save_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('x', encoding='utf-8') as f:
        json.dump(value, f, ensure_ascii=False, indent=2)


def relative(value):
    p = PurePosixPath(str(value).replace('\\', '/'))
    if p.is_absolute() or any(x in ('..', '.') or ':' in x for x in p.parts):
        raise ValueError('Unsafe relative package path')
    return p.as_posix()


def copy_new(source, target, expected):
    if sha(source.read_bytes()) != expected:
        raise ValueError('Changed package input: ' + str(source))
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists():
        raise ValueError('Refuse to overwrite package file: ' + str(target))
    shutil.copy2(source, target)
    if sha(target.read_bytes()) != expected:
        raise ValueError('Package copy mismatch')


ADDONS = ['NONE', 'Hit', 'Avoid', 'Damage', 'Defense', 'HP', 'MP', 'SP',
          'POW', 'STR', 'SPI', 'DEX', 'INT', 'STA', 'PA', 'SA', 'MA']
STATS = ['POW', 'STR', 'SPI', 'DEX', 'INT', 'STA']


def catalog_row(native, name, source, source_id, source_level, tier_reason):
    suit = bytes.fromhex(native['suit112Hex'])
    row = dict(ItemID=f"{native['main']}/{native['sub']}", Level=native['levelMin'],
               Family=family(name), Class=classes(native['classMask']), Branch=branch(name),
               Slot=SLOTS[native['slot']], Name=name, SourceName=name, Source=source, SourceID=source_id,
               SourceLevel=source_level, LevelRule=tier_reason, Defense=native['defense'],
               AttackLow=native['attackLow'], AttackHigh=native['attackHigh'], Hit=native['hit'],
               Avoid=native['avoid'], Addons='; '.join(f'{ADDONS[k]}:{v}' for k, v in native['addons'] if k),
               DurationSeconds=native['timeLimitSeconds'] if native['isTimed'] else 0,
               ClassMask=native['classMask'], SchoolMask=native['schoolMask'],
               LevelMax=native['levelMax'], PA=native['requiredPA'], SA=native['requiredSA'],
               Bright=native['requiredBright'], Activity=native['requiredActivityPoint'],
               Contribution=native['requiredContributionPoint'], User=native['requiredUserNum'],
               Flags=native['flags'], BuyPrice=native['buyPrice'], SellPrice=native['sellPrice'],
               Enabled=native['enabled'], Icon=native['iconTexture'],
               IconX=native['iconXY'][0], IconY=native['iconXY'][1],
               Models='; '.join(dict.fromkeys(x for x in native['wearingRight']+native['wearingLeft'] if x)))
    row.update({f'Req{k}': v for k, v in zip(STATS, native['requiredStats'])})
    row.update(dict(zip(['ResFire', 'ResIce', 'ResElectric', 'ResPoison', 'ResSpirit'],
                        struct.unpack_from('<5h', suit, 22))))
    return row


def csv_new(path, rows):
    if not rows:
        raise ValueError('Empty catalog')
    with path.open('x', encoding='utf-8-sig', newline='') as f:
        writer = csv.DictWriter(f, list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def build_catalog(root, data, assets, game, cipher_library):
    plan = read_json(data/'Item-Plan.json')
    final = {(r['main'], r['sub']): r for r in native_rows(data/'Final-Native-Loose.jsonl')}
    new_rows = [catalog_row(final[r['main'], r['sub']], r['name'], r['source'],
                            r['sourceID'], r['sourceLevel'], r['levelMapping']) for r in plan]
    for row, item in zip(new_rows, plan):
        row['SourceName'] = item['sourceName']
    labels = Cipher(cipher_library).text((data/'Ready/Data/Glogic/ItemStrTable.txt').read_bytes())
    # The existing table contains a few legacy non-Thai bytes. This catalog
    # display must not recode or modify those original game label bytes.
    names = {m[1].decode('ascii'): m[2].decode('cp874', errors='replace') for m in
             re.finditer(rb'(?m)^((?:IN|ID)_\d+_\d+)[ \t]+([^\r\n]*)', labels)}
    old = native_rows(data.parent/'Bridge-01/Current-Global-Native-Full.jsonl')
    old_rows = [catalog_row(r, names.get(r['nameKey'], r['nameKey']), 'GLOBAL เดิม',
                            f"{r['main']}/{r['sub']}", r['levelMin'], 'คงค่าของเดิม')
                for r in old if r['itemType'] == 0 and r['slot'] in range(5)
                and 200 <= r['levelMin'] <= 260 and classes(r['classMask'])]
    order = lambda r: (r['Level'], r['Family'], r['Class'], r['Slot'], r['Name'], r['Source'])
    csv_new(root/'Catalog-New-Armor.csv', sorted(new_rows, key=order))
    csv_new(root/'Catalog-All-Armor-200-260.csv', sorted(old_rows+new_rows, key=order))
    shutil.copy2(data/'Source-Aliases.json', root/'Existing-Duplicates.json')
    excluded = assets.parent/'Excluded-NonPlayable-01.json'
    if excluded.is_file():
        shutil.copy2(excluded, root/'Excluded-Other-Classes.json')

    manifest = read_json(assets/'Asset-Staging-Manifest.json')
    icons = {(r['source'], r['id']): r for r in manifest['icons']}
    atlas_by_pixels = {}
    for path in (assets/'ValidationImages').glob('*.dds'):
        raw = path.read_bytes()
        if struct.unpack_from('<II', raw, 12) != (256, 512):
            continue  # This catalog uses icon atlases, not character textures.
        with Image.open(path) as im:
            if im.size == (512, 256):
                rgba = im.convert('RGBA')
                atlas_by_pixels.setdefault(sha(rgba.tobytes()), rgba)
    crops, cards = {}, []
    for row, item in zip(new_rows, plan):
        icon = icons[item['source'], item['sourceID']]
        digest = icon['sourcePixels']['pixelSHA256']
        xy = tuple(icon['icon'])
        key = (digest, xy)
        if key not in crops:
            x, y = xy
            crop = atlas_by_pixels[digest].crop((x*35, y*35, (x+1)*35, (y+1)*35))
            buf = io.BytesIO(); crop.save(buf, format='PNG')
            crops[key] = base64.b64encode(buf.getvalue()).decode('ascii')
        cards.append(dict(row, Image=crops[key]))
    payload = json.dumps(cards, ensure_ascii=False).replace('<', '\\u003c')
    page = '''<!doctype html><html lang="th"><meta charset="utf-8">
<title>ชุดเกราะ Global / CHAMPION / CUSTOM</title>
<style>body{font:15px Tahoma,sans-serif;background:#101923;color:#e8eff6;margin:24px}h1{font-size:25px;margin-bottom:8px}p{color:#b3c3d4}header{position:sticky;top:0;background:#101923;padding:8px 0 16px;z-index:1}input,select{padding:10px;background:#223344;color:white;border:1px solid #496078;border-radius:6px;margin:3px}input{min-width:280px}#grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(315px,1fr));gap:12px}.card{background:#1c2938;border:1px solid #3a5064;border-radius:8px;padding:14px}.card img{width:35px;height:35px;float:left;margin-right:12px}.name{font-weight:bold;min-height:39px}.meta{color:#85cbe7;margin:9px 0}.stats{line-height:1.65;font-size:13px;color:#cad6e4}.id{color:#f4cb73}a{color:#85cbe7}</style>
<h1>ชุดเกราะเพิ่มใหม่ เรียงเลเวล 200–230</h1>
<p>คงค่าสเตตัสต้นทาง • ไม่สร้างสาย POW/DEX/SPI เพิ่ม • ชุด Global เดิมถึงเลเวล 260 อยู่ใน <a href="Catalog-All-Armor-200-260.csv">ตารางรวม</a></p>
<header><input id="q" placeholder="ค้นชื่อชุด / ไอเท็ม / รหัส เช่น 2706/0"><select id="lv"><option value="">ทุกเลเวล</option></select><select id="cl"><option value="">ทุกอาชีพ</option></select><select id="sl"><option value="">ทุกชิ้น</option></select><select id="src"><option value="">ทุกต้นทาง</option></select><span id="count"></span></header><div id="grid"></div>
<script>const rows=PAYLOAD; const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
for(const [id,k] of [['lv','Level'],['cl','Class'],['sl','Slot'],['src','Source']]){const v=[...new Set(rows.map(r=>r[k]))].sort((a,b)=>typeof a==='number'?a-b:String(a).localeCompare(String(b)));for(const x of v){const o=document.createElement('option');o.value=x;o.textContent=x;document.getElementById(id).append(o)}}
function draw(){const q=document.getElementById('q').value.toLowerCase(),filters=[['lv','Level'],['cl','Class'],['sl','Slot'],['src','Source']];const out=rows.filter(r=>filters.every(([i,k])=>!document.getElementById(i).value||String(r[k])===document.getElementById(i).value)&&[r.Name,r.Family,r.ItemID,r.SourceID,r.Source].join(' ').toLowerCase().includes(q));document.getElementById('count').textContent=' '+out.length+' ชิ้น';document.getElementById('grid').innerHTML=out.map(r=>`<article class="card"><img src="data:image/png;base64,${r.Image}" alt="ไอคอน"><div class="name">${esc(r.Name)}</div><div class="meta">Lv${r.Level} · ${esc(r.Class)} · ${esc(r.Slot)}</div><div class="id">Item ID: ${esc(r.ItemID)}</div><div class="stats">ต้นทาง ${esc(r.Source)} ${esc(r.SourceID)} (Lv${r.SourceLevel})<br>DEF ${r.Defense} · Hit ${r.Hit} · Avoid ${r.Avoid}<br>${esc(r.Addons||'ไม่มีออปชันประจำชิ้น')}<br>${r.DurationSeconds?'อายุ '+(r.DurationSeconds/3600)+' ชั่วโมง':'ไม่จำกัดอายุ'}<br>${esc(r.Branch)}</div></article>`).join('')};for(const x of document.querySelectorAll('input,select'))x.addEventListener('input',draw);draw();</script></html>'''.replace('PAYLOAD', payload)
    (root/'Catalog.html').write_text(page, encoding='utf-8')
    samples = []
    for cls in ('หมัด', 'ดาบ', 'ธนู', 'เวทย์', 'ปืน'):
        for slot in ('เสื้อ', 'กางเกง', 'ถุงมือ', 'รองเท้า'):
            options = [r for r in new_rows if r['Class'] == cls and r['Slot'] == slot]
            if options:
                samples.append(next((r for r in options if r['Level'] == 230 and not r['DurationSeconds']), options[0]))
    csv_new(root/'Test-Items-5-Classes.csv', samples)
    return dict(newItems=len(new_rows), existingCatalogItems=len(old_rows),
                sources=dict(collections.Counter(r['Source'] for r in new_rows)),
                levels=dict(sorted(collections.Counter(r['Level'] for r in new_rows).items())),
                iconCellsChecked=len(cards), uniqueIconCells=len(crops))


def build(data, assets, resources, output, game, cipher_library, deploy_assets=None):
    data, assets, resources, output, game = (p.resolve() for p in (data, assets, resources, output, game))
    if output.exists() or output.resolve().parent != game.resolve():
        raise ValueError('Use a new package directory directly below the named game')
    prep = read_json(data/'Preparation.json')
    staging = read_json(assets/'Asset-Staging-Manifest.json')
    archives = read_json(resources/'Resource-Rcc-Manifest.json')
    allowed = set(deploy_assets) if deploy_assets is not None else None
    inputs = []
    for path in sorted((data/'Ready').rglob('*')):
        if path.is_file():
            rel = path.relative_to(data/'Ready').as_posix()
            inputs.append(dict(relative=rel, source=str(path), sha256=sha(path.read_bytes()),
                               action='replace', originalSHA256=prep['currentInputs'][str(game/rel)], server=True))
    for archive in archives['archives']:
        path = Path(archive['target']); rel = path.relative_to(resources/'Payload').as_posix()
        inputs.append(dict(relative=rel, source=str(path), sha256=archive['targetSHA256'],
                           action='replace', originalSHA256=archive['sourceSHA256'], server=False))
    for asset in staging['assets']:
        if asset['action'] != 'stage-new' or (allowed is not None and asset['target'] not in allowed):
            continue
        rel = relative(asset['target'])
        inputs.append(dict(relative=rel, source=str(assets/'Payload'/rel), sha256=asset['sha256'],
                           action='add', originalSHA256=None, server=False,
                           sourceModifiedNs=asset['sourceModifiedNs']))
    if len({r['relative'].lower() for r in inputs}) != len(inputs):
        raise ValueError('Duplicate package destination')
    # Fail before creating the package if any canonical input changed.
    for row in inputs:
        if sha(Path(row['source']).read_bytes()) != row['sha256']:
            raise ValueError('Changed staged file: '+row['relative'])
    reuse = {}
    def guard(path, expected=None):
        path = Path(path)
        rel = path.relative_to(game).as_posix()
        if not path.is_file() or path.is_symlink():
            raise ValueError('Missing reused Global dependency: '+str(path))
        actual = sha(path.read_bytes())
        if expected is not None and actual != expected:
            raise ValueError('Reused Global dependency changed: '+str(path))
        reuse[rel.lower()] = dict(relative=rel, sha256=actual)
    for asset in staging['assets']:
        if asset['action'] == 'reuse-identical-global':
            guard(game/relative(asset['target']), asset['sha256'])
    for dependency in staging['borrowedGlobalDependencies']:
        guard(dependency['resolution']['path'])
    # Icon reuse is by proved pixels; guard every potential loose DDS/MTF
    # basename winner, so a changed existing atlas cannot silently win lookup.
    icon_names = {Path(r['inventoryFile']).name.lower() for r in staging['icons']
                  if r.get('samePixelsAsGlobal')}
    icon_names |= {str(PurePosixPath(x).with_suffix('.mtf')) for x in icon_names}
    found_icons = set()
    for parent, dirs, files in os.walk(game/'Textures'):
        dirs[:] = [d for d in dirs if not (Path(parent)/d).is_symlink()]
        for name in files:
            if name.lower() in icon_names:
                guard(Path(parent)/name); found_icons.add(name.lower())
    for name in (n for n in icon_names if n.endswith('.dds')):
        if name not in found_icons and str(PurePosixPath(name).with_suffix('.mtf')) not in found_icons:
            raise ValueError('Reused icon atlas no longer exists: '+name)
    output.mkdir()
    for row in inputs:
        copy_new(Path(row['source']), output/'Client'/row['relative'], row['sha256'])
        if row['server']:
            copy_new(Path(row['source']), output/'Server'/row['relative'], row['sha256'])
    docs = output/'Catalog'; docs.mkdir()
    counts = build_catalog(docs, data, assets, game, cipher_library)
    tiers = '\n'.join(f"Lv{level}: Main {', '.join(map(str, banks))}" for level, banks in prep['banks'].items())
    readme = f'''ชุดเกราะ Global / CHAMPION / CUSTOM

เพิ่มใหม่ {counts['newItems']} ชิ้น: CHAMPION {counts['sources'].get('CHAMPION', 0)} / CUSTOM {counts['sources'].get('CUSTOM', 0)}
รายการซ้ำกับของเดิม {prep['sourceDuplicates']} ชิ้น: ดู Catalog/Existing-Duplicates.json
รายการเดิม {prep['originalItemCount']:,} ชิ้นคงเดิมทั้งหมด รวมชุด Global เลเวล 260

นโยบายข้อมูล
- เสื้อ กางเกง ถุงมือ รองเท้า และหมวก/หน้ากากที่มีจริง เฉพาะอาชีพหมัด ดาบ ธนู เวทย์ ปืน
- รายการเฉพาะอาชีพอื่น 152 ชิ้นไม่ได้เปลี่ยนเป็นอาชีพของเรา ดู Excluded-Other-Classes.json
- คงค่าป้องกัน ออปชัน ค่าสเตตัสที่ต้องการ เงื่อนไข อัตราซื้อขาย และอายุใช้งานตามต้นทาง
- ปรับเฉพาะเลเวลสวมใส่: ของต้นทางตั้งแต่ 200 คงเลเวล; ชิ้นในกลุ่ม 190–195 เป็น 200;
  Dark Lunar ที่ต้นทางตั้ง Lv1 เป็น 215; มังกรขาววิญญาณที่ตั้ง Lv0 เป็น 230
- ไม่สร้างสาย POW/DEX/SPI ขึ้นเอง ป้ายสายแสดงเฉพาะเมื่อชื่อต้นทางระบุไว้แล้ว
- ค่าสเตตัสที่คงไว้เป็นค่ารายชิ้น ไม่ได้เชื่อมโบนัสสวมครบเซ็ตเฉพาะของเซิร์ฟเวอร์ต้นทาง
  ไม่ใช้ Generate ID ของต้นทางร่วมกับโบนัสเซ็ตหรือกลุ่มดรอปของ Global เพื่อป้องกันค่าชนกัน
- ของนำเข้าสูงสุดที่พบคือ 230 ไม่สร้างชุด 250/260/280 โดยเดาค่าสเตตัส
- แบบจำกัดเวลาคงอายุจริง บางชิ้นต้นทางเขียน 7 วันแต่บันทึก 162000 วินาที (45 ชั่วโมง)
  จึงแก้ชื่อของชิ้นใหม่ให้ตรงอายุจริง ทั้งนี้ชิ้นใหม่ยังคงระยะเวลาตามต้นทาง

วิธีหาไอเท็ม
เปิด Catalog/Catalog.html เพื่อดูไอคอนและกรองเลเวล อาชีพ ชิ้นส่วน ต้นทาง หรือค้น Item ID
Catalog/Catalog-New-Armor.csv = ของเพิ่มใหม่
Catalog/Catalog-All-Armor-200-260.csv = รวมของเดิมกับของใหม่ เรียงเลเวลและกลุ่มชุด
Catalog/Test-Items-5-Classes.csv = ตัวอย่างเสื้อ กางเกง ถุงมือ รองเท้า ครบ 5 อาชีพ

หมายเลข Main ของใหม่ (Sub ดูจากตาราง)
{tiers}

ไฟล์สำหรับแพตช์
Client/ : วางเนื้อหาในโฟลเดอร์นี้ลงราก client โดยคง Data และ Textures ตามพาธ
Server/ : Data/Glogic/item.isf, ItemStrTable.txt และ glogic.rcc ชุดเดียวกับ client
สำหรับเครื่องนี้ ดู Install-State.json: ถ้า status=INSTALLED คือวางลง {game} แล้ว
ไฟล์ที่ถูกแทนที่สำรองไว้เฉพาะ 5 ไฟล์ใน Backup-Before-Install/ ไม่ได้สำรอง client ทั้งชุด
ภาพโมเดลใหม่เก็บ Date modified ตามต้นฉบับ ไฟล์ข้อมูลที่ประกอบใหม่ใช้วันที่สร้างแพ็ก
ไม่มี minia.exe/ServerField.exe ใหม่ในงานนี้ ไม่ต้องบิลด์เกมเพิ่มสำหรับรูปแบบข้อมูลเดิม
ไม่มีการเพิ่ม SQL, ร้านค้า, ดรอป หรือสูตรผลิตให้ไอเท็มใหม่โดยอัตโนมัติ

วิธีตรวจในเกม
1. ปิดเกมและ server ก่อนแพตช์ จากนั้นเปิดใหม่เพื่อโหลดข้อมูลชุดเดียวกัน
2. เปิดเครื่องมือ Item ที่ใช้กับ Global 195 แล้วหา Main/Sub ตาม Catalog
3. ตรวจชื่อ ไอคอน เลเวล เงื่อนไข และ DEF/ออปชันเทียบตาราง
4. ใช้ระบบเสกไอเท็มของเซิร์ฟเวอร์ทดสอบรายการใน Test-Items-5-Classes.csv
5. สวมใส่ทดสอบทั้งชาย/หญิง ตรวจผิวโมเดล ท่ายืน/วิ่ง และค่าสเตตัสจริง

ผลตรวจอัตโนมัติ
ตัวอ่านจริงของซอร์ส x86 และ x64 อ่านครบและตรงกัน ทั้ง loose และ RCC
ชื่อ/คำอธิบายใหม่โหลดครบ ไบต์ไอเท็มเก่าคงเดิม ไม่มี ID ชน
รูปภาพผ่าน D3DX และโมเดล/เอฟเฟกต์ใหม่ใน RCC ตรงกับไฟล์ loose
ดูรายละเอียด Verification/ และรายงานหลังติดตั้ง
การตรวจนี้ยังไม่แทนการทดสอบสวมใส่/ต่อสู้ทุกชิ้นในเกมจริง
'''
    (output/'README-TH.txt').write_text(readme, encoding='utf-8-sig')
    verification = output/'Verification'; verification.mkdir()
    # Reports are explicit inputs, never a wholesale copy of build-logs.
    revision = assets.name.rsplit('-', 1)[-1]
    reports = [(data/'Preparation.json', 'Data-Preparation.json'),
               (data.parent/f'Schema/X86/{data.name.replace("-", "")}-Validation.json', 'Native-X86-Validation.json'),
               (data.parent/'Schema/Source-Property-Scope.json', 'Source-Property-Scope.json'),
               (assets.parent/f'Native-Packed-Armor-Verification-{revision}.json', 'Native-Resource-Validation.json'),
               (assets.parent/f'Final-Asset-Verification-{revision}.json', 'Asset-Validation.json')]
    for source, name in reports:
        if not source.is_file(): raise ValueError('Missing final validation: '+str(source))
        shutil.copy2(source, verification/name)
    save_json(output/'Install-Manifest.json', dict(status='PACKAGE_READY', game=str(game),
               data=str(data), assetStaging=str(assets), resourceStaging=str(resources),
               counts=counts, sourceDuplicates=prep['sourceDuplicates'], files=inputs,
               reuseChecks=list(reuse.values())))
    return dict(output=str(output), clientFiles=len(inputs), serverFiles=sum(r['server'] for r in inputs), **counts)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', required=True, type=Path)
    parser.add_argument('--assets', required=True, type=Path)
    parser.add_argument('--resources', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--game', type=Path, default=Path(r'D:\Global Ran\Global Ran 195'))
    parser.add_argument('--cipher-library', type=Path, default=Path(r'D:\srcuf\_Build\GlobalRan195Data\GlobalRanCrypto.dll'))
    parser.add_argument('--deploy-list', type=Path)
    args = parser.parse_args()
    keep = read_json(args.deploy_list) if args.deploy_list else None
    print(json.dumps(build(args.data, args.assets, args.resources, args.output, args.game,
                           args.cipher_library, keep), ensure_ascii=False, indent=2))

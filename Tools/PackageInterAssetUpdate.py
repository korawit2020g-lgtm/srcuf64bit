"""Classify and package our converted assets; originals remain read-only."""
import csv
import hashlib
import json
import zipfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from ConvertInterAssetUpdate import SOURCE, OUTPUT, sha


def main():
    report_path = OUTPUT / 'Conversion.json'
    report = json.loads(report_path.read_text(encoding='utf-8'))
    if (OUTPUT / 'Ready').exists() or (OUTPUT / 'NeedsReview').exists():
        raise ValueError('Classification already staged; do not mutate it again')
    dependencies = json.loads((OUTPUT / 'Validation/Dependencies.json').read_text(encoding='utf-8'))
    native = json.loads((OUTPUT / 'Validation/NativeSummary.json').read_text(encoding='utf-8'))
    if native['modelFailures'] or native['textureFailures']:
        raise ValueError('Native data validation has not passed')
    reasons = defaultdict(list)
    for row in report['issues']:
        reasons[row['path'].lower()].append(row['detail'])
    for row in report['unresolved']:
        reasons[row['parent'].lower()].append('Missing source reference: '+row['reference'])
    for row in native['absentReferences']:
        reasons[Path(row['model']).as_posix().lower()].append('Missing source image: '+row['reference'])
    for row in native['ambiguousBasenameReferences']:
        reasons[Path(row['model']).as_posix().lower()].append('Conflicting image basename: '+row['reference'])
    for row in report['duplicateTextureNames']:
        if not row['sameContent']:
            reasons[row['parent'].lower()].append('Conflicting source basename: '+row['reference'])
    changed = True
    while changed:
        changed = False
        for row in dependencies:
            child = (row.get('resolved') or '').lower()
            if child.endswith('.mxf'):
                child = child[:-4]+'.x'
            parent = row['parent'].lower()
            if child in reasons and parent not in reasons:
                reasons[parent].append('Depends on an asset needing review: '+row['resolved'])
                changed = True

    def verify_source(item):
        relative, expected = item
        if sha((SOURCE / relative).read_bytes()) != expected:
            raise ValueError('Original source changed: '+relative)
    with ThreadPoolExecutor(max_workers=16) as pool:
        list(pool.map(verify_source, report['sourceHashes'].items()))
    print('SOURCE_HASHES_UNCHANGED', len(report['sourceHashes']), flush=True)

    counts, review_rows, shadows = Counter(), [], []
    output_root = OUTPUT.resolve(strict=True)
    for row in report['files']:
        original_relative = row['path']
        source = OUTPUT / original_relative
        if sha(source.read_bytes()) != row['outputSHA256']:
            raise ValueError('Staged hash mismatch: '+original_relative)
        group = 'NeedsReview' if original_relative.lower() in reasons else 'Ready'
        # Retain source202 for the10 out-of-range ABLs rather than leaving a
        # previously mapped201 file that could index outside Refresh arrays.
        if group == 'NeedsReview' and any(c.get('warning') for c in row.get('formatChanges', [])):
            before = OUTPUT / 'Validation/BeforeFormatConversion' / original_relative
            raw = before.read_bytes()
            if sha(raw) != row['beforeFormatSHA256']:
                raise ValueError('Before-format backup mismatch')
            source.write_bytes(raw)
            row['formatMappingRevertedForReview'] = True
            row['outputSHA256'], row['bytes'] = sha(raw), len(raw)
        destination = OUTPUT / group / original_relative
        source.resolve(strict=True).relative_to(output_root)
        destination.resolve(strict=False).relative_to(output_root)
        destination.parent.mkdir(parents=True, exist_ok=True)
        if destination.exists():
            raise ValueError('Classification destination already exists')
        source.rename(destination)
        if sha(destination.read_bytes()) != row['outputSHA256']:
            raise ValueError('Classified asset hash mismatch')
        row['originalRelativePath'] = original_relative
        row['path'] = group+'/'+original_relative
        row['classification'] = group
        counts[group] += 1
        if group == 'NeedsReview':
            row['reviewReasons'] = sorted(set(reasons[original_relative.lower()]))
            review_rows.append({'path': row['path'], 'reasons': ' | '.join(row['reviewReasons'])})
        elif destination.suffix.lower() in ('.x', '.dds', '.png', '.jpg', '.tga', '.bmp'):
            encrypted_suffix = '.mxf' if destination.suffix.lower() == '.x' else '.mtf'
            sibling = (SOURCE / original_relative).with_suffix(encrypted_suffix)
            if sibling.is_file():
                shadows.append({'converted': row['path'], 'originalEncryptedCounterpart': str(sibling),
                                'action': 'Use loose converted files in an editor copy; keep this counterpart outside that copy.'})
    report['classification'] = dict(counts)
    report['sourceHashesVerifiedUnchanged'] = len(report['sourceHashes'])
    report['nativeValidation'] = {'models': native['models'], 'modelPass': native['modelPass'],
                                  'textures': native['textures'], 'texturePass': native['texturePass'],
                                  'dll': native['dll'], 'rendered': False,
                                  'scope': 'all staged X data trees and standard image headers before classification; their bytes unchanged'}
    report['readyMetadataValidation'] = 'Supported native loader metadata, decoded blocks and references checked; effect payload semantics not rendered.'
    report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    for filename, rows, fields in (
            ('NeedsReview.csv', review_rows, ['path', 'reasons']),
            ('Validation/EncryptedCounterparts.csv', shadows, ['converted', 'originalEncryptedCounterpart', 'action']),
            ('FileList.csv', [{'path': r['path'], 'bytes': r['bytes'], 'sha256': r['outputSHA256'], 'source': r['source']} for r in report['files']],
             ['path', 'bytes', 'sha256', 'source'])):
        with (OUTPUT / filename).open('w', encoding='utf-8-sig', newline='') as stream:
            writer = csv.DictWriter(stream, fieldnames=fields)
            writer.writeheader()
            writer.writerows(rows)
    instructions = f'''ชุดแปลงโมเดล/ภาพไอเท็ม INTER สำหรับเครื่องมือ Refresh — 30 ตุลาคม 2026

ต้นทาง: {SOURCE}
เลือกข้อมูล asset ใหม่/เปลี่ยนจาก RCC เมื่อเทียบไฟล์ loose เดิม และไฟล์ที่คัดลอกมาวันที่30 ตุลาคม รวมไฟล์ที่อ้างถึง

Ready: {counts['Ready']} ไฟล์ ผ่านการอ่านโครงสร้าง/อ้างอิงที่ตรวจได้ เหมาะสำหรับนำไปเปิดตรวจในเครื่องมือ
NeedsReview: {counts['NeedsReview']} ไฟล์ แยกไฟล์เสีย รูปแบบไม่รองรับ อ้างอิงขาด/ชื่อภาพขัดแย้ง และไฟล์ที่พึ่งพารายการเหล่านี้
รายการเฉพาะรายอยู่ NeedsReview.csv ไม่ให้นำโฟลเดอร์ NeedsReview ไปรวมกับชุดใช้งาน

วิธีใช้
1. ใช้สำเนา client Refresh สำหรับเครื่องมือ แล้วคัดลอก Data และ Textures ภายใน Ready ไปไว้ตามโครงสร้างเดิมในสำเนานั้น
2. ตั้งฐานพาธของ EditorSkinPiece / EditorSkinChar ให้ชี้ client สำเนานั้น เปิดไฟล์ .cps/.aps/.abl/.abf ตามประเภท
   ตัว editor บางตัวใช้แค่ชื่อไฟล์ที่เลือก จึงต้องวาง Data/Skinobject, Data/skin, Data/Skeleton, Data/Animation และ Textures ให้ตรงฐานพาธ
3. ให้ editor อ่าน loose files สำหรับชุดทดสอบนี้ ไม่ต้องเข้ารหัส RXF2 หรือนำเข้า RCC ก่อนเปิดเครื่องมือ
   ถ้าสำเนานั้นมี .mxf/.mtf ชื่อเดียวกัน ให้แยก counterpart ออกจากสำเนาทดสอบก่อน เพราะ Refresh ค้น encrypted ก่อน plain
   รายชื่อ counterpart ที่ตรวจพบอยู่ Validation/EncryptedCounterparts.csv ห้ามลบต้นทางจริง

ผลตรวจ
- ตรวจ native DirectX9_35: X {native['modelPass']}/{native['models']} ไฟล์ และภาพ {native['texturePass']}/{native['textures']} ไฟล์ผ่าน ก่อนแยกประเภท
- แปลง ABL202 ที่เข้ากันได้เป็น201 และเข้ารหัส payload ABL201 plaintext ที่ตรวจ semantic roundtrip ผ่าน
- ABLที่ strikeType=30 เกินขอบเขต Refresh ถูกแยก NeedsReview โดยไม่เดา remap
- เก็บ texture มาตรฐาน byteเดิม ไม่เปลี่ยนสี alpha หรือบีบอัดซ้ำ ส่วน wrapper RXF2 ตรวจ authentication ก่อนถอด
- ไม่ได้เปิดเรนเดอร์ GUIทุกโมเดล/ทดสอบเกมจริง เอฟเฟกต์ตรวจเพียงขอบเขตข้อมูลและคง payloadเดิม
- ต้นทาง/RCC/item.isf/ItemStrTable/EXE/ฐานข้อมูลไม่ได้ถูกแก้ไข

รายงาน NativeX/NativeTextures และ Dependencies บันทึกพาธก่อนแยกReady/NeedsReview ให้ใช้ FileList.csv/Conversion.json อ้างพาธสุดท้าย
'''
    (OUTPUT / 'README-TH.txt').write_text(instructions, encoding='utf-8-sig')
    archive_path = OUTPUT.with_suffix('.zip')
    if archive_path.exists():
        raise ValueError('Package archive already exists')
    with zipfile.ZipFile(archive_path, 'x', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for path in sorted(OUTPUT.rglob('*')):
            if path.is_file():
                z.write(path, path.relative_to(OUTPUT).as_posix())
    with zipfile.ZipFile(archive_path) as z:
        if z.testzip() is not None:
            raise ValueError('Package CRC verification failed')
    final = {'archive': str(archive_path), 'bytes': archive_path.stat().st_size,
             'sha256': sha(archive_path.read_bytes()), 'classification': dict(counts),
             'nativeModelsPassed': native['modelPass'], 'nativeTexturesPassed': native['texturePass'],
             'originalSourcesUnchanged': True, 'zipCRC': 'PASS'}
    (OUTPUT.parent / (OUTPUT.name+'-Verification.json')).write_text(json.dumps(final, indent=2), encoding='utf-8')
    print(json.dumps(final, indent=2), flush=True)


if __name__ == '__main__':
    main()

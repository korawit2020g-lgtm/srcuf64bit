"""Recheck source freshness and stamp a new asset delivery, preserving bytes."""
import csv
import datetime
import hashlib
import json
import os
import shutil
import sys
import zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
from ConvertInterAssetUpdate import Job, FOLDERS, EXTENSIONS, sha

ROOT = Path(__file__).resolve().parents[1]
BEFORE = ROOT / 'INTER-ItemAssets-RefreshTools-20261030-01'
AFTER = ROOT / 'INTER-ItemAssets-RefreshTools-20261030-02'
BANGKOK = datetime.timezone(datetime.timedelta(hours=7))


def main():
    previous = json.loads((BEFORE / 'Conversion.json').read_text(encoding='utf-8'))
    source = Path(previous['source'])
    if AFTER.exists() or AFTER.with_suffix('.zip').exists():
        raise ValueError('Fresh delivery destination must not already exist')
    checked = datetime.datetime.now(BANGKOK).replace(microsecond=0)
    checked = checked.replace(second=checked.second - checked.second % 2)
    modified_epoch = checked.timestamp()

    def verify_source(item):
        relative, digest = item
        path = source / relative
        if not path.is_file() or sha(path.read_bytes()) != digest:
            raise ValueError('Source changed; reconvert it before restamping: '+relative)
        return relative
    with ThreadPoolExecutor(max_workers=16) as pool:
        verified = list(pool.map(verify_source, previous['sourceHashes'].items()))
    print('SOURCE_FINGERPRINTS_MATCH', len(verified), flush=True)

    by_relative = {r['originalRelativePath'].lower(): r for r in previous['files']}
    same_day, equivalent = [], []
    decoder = None
    day_start = checked.replace(hour=0, minute=0, second=0).timestamp()
    for folder in FOLDERS:
        for path in (source / folder).rglob('*'):
            if not path.is_file() or path.suffix.lower() not in EXTENSIONS or path.stat().st_mtime < day_start:
                continue
            relative = path.relative_to(source).as_posix()
            same_day.append(relative)
            if relative in previous['sourceHashes']:
                continue
            target_name = str(Path(relative).with_suffix('.x')).replace('\\', '/') if path.suffix.lower() == '.mxf' else relative
            row = by_relative.get(target_name.lower())
            if row is None:
                raise ValueError('New or unrepresented updated asset needs conversion: '+relative)
            raw = path.read_bytes()
            if raw.startswith(b'RXF2'):
                if decoder is None:
                    decoder = Job()
                raw, _ = decoder.unwrap(raw)
            if sha(raw) != row['outputSHA256']:
                raise ValueError('An unrecorded source alias differs from packaged payload: '+relative)
            equivalent.append({'source': relative, 'packaged': row['path'], 'sha256': sha(raw)})

    for row in previous['files']:
        path = BEFORE / row['path']
        if sha(path.read_bytes()) != row['outputSHA256']:
            raise ValueError('Previous delivery changed unexpectedly: '+row['path'])
    shutil.copytree(BEFORE, AFTER, copy_function=shutil.copyfile)
    current = json.loads((AFTER / 'Conversion.json').read_text(encoding='utf-8'))
    current['output'] = str(AFTER)
    current['deliveryRevision'] = '02'
    current['sourceRecheckedAtBangkok'] = checked.isoformat()
    current['deliveryFileModifiedAtBangkok'] = checked.isoformat()
    current['payloadChangesThisRevision'] = 0
    current['timestampMeaning'] = 'Latest source recheck and delivery time; not a claim of new model content or additional rendering tests.'
    (AFTER / 'Conversion.json').write_text(json.dumps(current, ensure_ascii=False, indent=2), encoding='utf-8')
    freshness = {'checkedAtBangkok': checked.isoformat(), 'source': str(source),
                 'sourceFingerprintsVerified': len(verified), 'changedRecordedSources': [],
                 'sameDayLooseAssetsChecked': len(same_day), 'equivalentUnrecordedAliases': equivalent,
                 'unrepresentedSameDayAssets': [], 'payloadFilesVerified': len(previous['files']),
                 'payloadContentChanges': 0, 'originalSourcesModified': False,
                 'classification': current['classification'],
                 'nativeValidation': 'Existing DirectX/native metadata validation retained, payloads unchanged.',
                 'guiEditorRendered': False, 'liveGameTested': False}
    (AFTER / 'Validation/Freshness.json').write_text(json.dumps(freshness, ensure_ascii=False, indent=2), encoding='utf-8')
    with (AFTER / 'FileList.csv').open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=['path', 'bytes', 'sha256', 'source', 'modifiedAtBangkok'])
        writer.writeheader()
        for row in current['files']:
            writer.writerow({'path': row['path'], 'bytes': row['bytes'], 'sha256': row['outputSHA256'],
                             'source': row['source'], 'modifiedAtBangkok': checked.isoformat()})
    instructions = (AFTER / 'README-TH.txt').read_text(encoding='utf-8-sig')
    lead = (f'ชุดล่าสุด revision02 — ตรวจต้นทางและปรับวันที่ไฟล์ {checked:%d/%m/%Y %H:%M:%S} น. (ประเทศไทย)\n'
            f'ต้นทางที่บันทึก {len(verified):,} รายการตรงกับชุดเดิม ไม่พบข้อมูลอัปเดตตกหล่นจากการตรวจรอบนี้\n'
            'วันที่แก้ไขของไฟล์ในแพ็กหมายถึงรอบตรวจ/จัดส่งล่าสุด ข้อมูลโมเดลยังเป็นชุดที่ผ่านการตรวจเดิม\n'
            'Ready/NeedsReview ยังแยกตามผลเดิม ไม่ได้เพิ่มการทดสอบเรนเดอร์ Editor หรือเกมจริง\n\n')
    (AFTER / 'README-TH.txt').write_text(lead+instructions, encoding='utf-8-sig')

    for row in current['files']:
        if sha((AFTER / row['path']).read_bytes()) != row['outputSHA256']:
            raise ValueError('Copied payload content mismatch')
    files = sorted(p for p in AFTER.rglob('*') if p.is_file())
    for path in files:
        os.utime(path, (modified_epoch, modified_epoch))
    for directory in sorted((p for p in AFTER.rglob('*') if p.is_dir()), key=lambda p: len(p.parts), reverse=True):
        os.utime(directory, (modified_epoch, modified_epoch))
    os.utime(AFTER, (modified_epoch, modified_epoch))
    for path in files:
        if abs(path.stat().st_mtime - modified_epoch) > 0.001:
            raise ValueError('File date did not update: '+str(path))

    archive = AFTER.with_suffix('.zip')
    zip_date = (checked.year, checked.month, checked.day, checked.hour, checked.minute, checked.second)
    with zipfile.ZipFile(archive, 'x', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for path in files:
            info = zipfile.ZipInfo(path.relative_to(AFTER).as_posix(), date_time=zip_date)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            z.writestr(info, path.read_bytes())
    os.utime(archive, (modified_epoch, modified_epoch))
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None or any(i.date_time != zip_date for i in z.infolist()):
            raise ValueError('ZIP CRC/date validation failed')
    verified_result = {'archive': str(archive), 'sha256': sha(archive.read_bytes()),
                       'bytes': archive.stat().st_size, 'modifiedAtBangkok': checked.isoformat(),
                       'datedFiles': len(files), 'assetPayloadFiles': len(current['files']),
                       'sourceHashesVerified': len(verified), 'sameDayLooseAssetsChecked': len(same_day),
                       'unrepresentedUpdatedAssets': 0, 'payloadContentChanges': 0,
                       'classification': current['classification'], 'zipCRC': 'PASS',
                       'allFileAndZIPDatesMatch': True, 'originalSourcesModified': False}
    (ROOT / (AFTER.name+'-Verification.json')).write_text(json.dumps(verified_result, indent=2), encoding='utf-8')
    print(json.dumps(verified_result, indent=2), flush=True)


if __name__ == '__main__':
    main()

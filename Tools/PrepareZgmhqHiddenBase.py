"""Stage the inspected zgmhq base visibility flag without changing effects."""
import argparse
import hashlib
import io
import json
import struct
import zipfile
from pathlib import Path
from InspectAuraPiece import inspect
from InspectItemAssetLinks import table
from PrepareAura53HiddenBase import replace_zip_entry


def digest(data):
    return hashlib.sha256(data).hexdigest().upper()


def prepare(source, package):
    raw = source.read_bytes()
    expected = '1FE683337BDD709E08FAE386FC4D1DABA24CCFA533446269907B6D82551CF825'
    if digest(raw) != expected:
        raise ValueError('APS changed since inspection; inspect it again before patching')
    before = inspect(raw)
    if (before['Mesh'] != 'Box001[Mesh]' or before['Skeleton'] != 'b_ryg_sword_eff.x'
            or before['Skin'] != 's_ryg_sword_eff.x' or before['Flag'] != 1
            or len(before['Effects']) != 1 or before['Effects'][0]['Type'] != 0):
        raise ValueError('Unexpected base mesh or linked effect')
    decode = table('ARRAY_PIECE_VAR1')
    encode = bytes(decode.index(i) for i in range(256))
    plain = bytearray(raw[:136] + raw[136:].translate(decode))
    offset = before['FlagOffset']
    struct.pack_into('<I', plain, offset, before['Flag'] | 2)
    output = bytes(plain[:136]) + bytes(plain[136:]).translate(encode)
    if raw[:offset] != output[:offset] or raw[offset+4:] != output[offset+4:]:
        raise ValueError('Bytes outside saved visibility flags changed')
    after = inspect(output)
    if {k: v for k, v in before.items() if k not in ('NativeSHA256', 'Flag')} != {
            k: v for k, v in after.items() if k not in ('NativeSHA256', 'Flag')}:
        raise ValueError('Mesh/trace/effect data changed')
    target = package / 'Client/Data/Skinobject/ryg_eff_zgmhq.aps'
    if target.exists():
        raise ValueError('Staged APS already exists')
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(output)
    if target.read_bytes() != output:
        raise ValueError('Staged APS readback mismatch')
    report = {'Source': str(source), 'Target': str(target), 'Before': before, 'After': after,
              'OnlyFlagChanged': True, 'ABLandABFModified': False}
    (package / 'QA/asset-validation.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report, indent=2))


def prepare_archive(archive, package):
    raw = archive.read_bytes()
    output = (package / 'Client/Data/Skinobject/ryg_eff_zgmhq.aps').read_bytes()
    expected = json.loads((package / 'QA/asset-validation.json').read_text(encoding='utf-8'))
    entry = 'ryg_eff_zgmhq.aps'
    with zipfile.ZipFile(io.BytesIO(raw)) as original:
        if original.namelist().count(entry) != 1:
            raise ValueError('Missing or duplicate packed APS')
        info = original.getinfo(entry)
        stored = original.read(info)
        encrypted = not stored.startswith(b'default\0')
        native = bytes((((b - 175) & 255) ^ 85) for b in stored) if encrypted else stored
        if inspect(native) != expected['Before']:
            raise ValueError('Packed APS differs from inspected loose source')
        replacement = bytes((((b ^ 85) + 175) & 255) for b in output) if encrypted else output
        changed = replace_zip_entry(raw, info, original.start_dir, replacement)
        with zipfile.ZipFile(io.BytesIO(changed)) as staged:
            if original.namelist() != staged.namelist() or staged.testzip() is not None:
                raise ValueError('ZIP entries or CRC verification failed')
            old_infos, new_infos = original.infolist(), staged.infolist()
            for i, old in enumerate(old_infos):
                new = new_infos[i]
                old_end = old_infos[i+1].header_offset if i+1 < len(old_infos) else original.start_dir
                new_end = new_infos[i+1].header_offset if i+1 < len(new_infos) else staged.start_dir
                if old.filename != entry and raw[old.header_offset:old_end] != changed[new.header_offset:new_end]:
                    raise ValueError('Unrelated packed entry changed: ' + old.filename)
            if staged.read(entry) != replacement or inspect(staged.read(entry)) != expected['After']:
                raise ValueError('Packed APS verification failed')
    target = package / 'Client/Data/Skinobject/skinobject.rcc'
    backup = package / 'Before/Data/skinobject.rcc'
    for path, content in ((target, changed), (backup, raw)):
        with path.open('xb') as stream:
            stream.write(content)
        if path.read_bytes() != content:
            raise ValueError('Archive readback mismatch')
    report = {'Source': str(archive), 'Target': str(target), 'Backup': str(backup),
              'BeforeSHA256': digest(raw), 'AfterSHA256': digest(changed),
              'UntouchedEntries': len(old_infos)-1, 'ArchiveCRCVerified': True,
              'OnlyEntryChanged': entry}
    (package / 'QA/archive-validation.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('--package', type=Path, required=True)
    parser.add_argument('--archive-only', action='store_true')
    args = parser.parse_args()
    if args.archive_only:
        prepare_archive(args.source, args.package)
    else:
        prepare(args.source, args.package)

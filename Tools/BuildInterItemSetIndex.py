"""Read-only item/name to model index for the converted INTER asset delivery."""
import hashlib
import io
import json
import re
import struct
import sys
import zipfile
from collections import Counter, defaultdict
from pathlib import Path
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

sys.dont_write_bytecode = True
from AuditInterItems import tables

ROOT = Path(__file__).resolve().parents[1]
SOURCE = Path(r'F:\RanOnline_INTEReSports')
PACKAGE = ROOT / 'INTER-ItemAssets-RefreshTools-20261030-02'
OUT = ROOT / 'test-results/InterItemSets-20261030-01'
ASSET_EXTENSIONS = {'.cps', '.cpp', '.aps', '.abl', '.abf', '.chf', '.vcf', '.vps', '.x', '.mxf',
                    '.dds', '.png', '.bmp', '.tga', '.jpg', '.jpeg', '.mtf', '.egp', '.effskin', '.effskin_a'}
MODEL_EXTENSIONS = {'.cps', '.cpp', '.aps', '.abl', '.abf', '.chf', '.vcf', '.vps'}


def sha(value):
    return hashlib.sha256(value).hexdigest().upper()


def unwrap(raw, key):
    if raw[:4] != b'RXF2' or struct.unpack_from('<HBBI', raw, 4) != (2, 0, 1, len(raw)-32):
        raise ValueError('Unsupported RXF2 item-table wrapper')
    nonce = raw[16:28]
    if Cipher(algorithms.ChaCha20(key, bytes(4)+nonce), mode=None).encryptor().update(bytes(64))[:4] != raw[28:32]:
        raise ValueError('Wrapper profile confirmation failed')
    plain = Cipher(algorithms.ChaCha20(key, struct.pack('<I', 1)+nonce), mode=None).decryptor().update(raw[32:])
    digest = hashlib.sha256(key+plain).digest()
    if digest[:12] != nonce or digest[12:16] != raw[12:16]:
        raise ValueError('Wrapper content authentication failed')
    return plain


def ansi(value):
    # Match the Thai client's ANSI names without replacing unknown bytes.
    try:
        return value.decode('cp874')
    except UnicodeDecodeError:
        return value.decode('cp874', errors='surrogateescape')


def asset_refs(block):
    result = []
    for offset in range(len(block)-4):
        size = struct.unpack_from('<I', block, offset)[0]
        if not 4 <= size <= 1024 or offset+4+size > len(block):
            continue
        raw = block[offset+4:offset+4+size]
        if raw[-1:] != b'\0' or b'\0' in raw[:-1] or any(b < 32 for b in raw[:-1]):
            continue
        name = ansi(raw[:-1])
        if Path(name).suffix.lower() not in ASSET_EXTENSIONS:
            continue
        role = 'source-basic-asset'
        result.append({'path': name, 'role': role, 'basicOffset': offset,
                       'evidence': 'length-prefixed-NUL-string-in-basic-block'})
    return result


def parse_item_records(item):
    inverse = bytes(dict(tables())['ARRAY_ITEM_VER2'].index(i) for i in range(256))
    if item[:128] != b'GLITEM\0'+bytes(121) or struct.unpack_from('<I', item, 128)[0] != 0x200:
        raise ValueError('Source item header/version changed')
    plain = item[:132]+item[132:].translate(inverse)
    count = struct.unpack_from('<I', plain, 132)[0]
    if not 0 < count < 100000:
        raise ValueError('Unexpected item count')
    pos, records, ids, block_counts = 136, [], set(), Counter()
    for index in range(count):
        record_begin = pos
        rv = struct.unpack_from('<I', plain, pos)[0]
        pos += 4
        if rv != 0x104:
            raise ValueError('Unexpected source item record version')
        basic, basic_version = None, None
        kinds = set()
        for _ in range(100):
            kind = struct.unpack_from('<I', plain, pos)[0]
            pos += 4
            if kind == 0xedededed:
                break
            if kind in kinds:
                raise ValueError('Duplicate source item block')
            kinds.add(kind)
            if kind == 10:
                # Native old104 format: SRANDOM_OPT::LOAD_NO_VERSION reads
                # NAME_LEN64 bytes directly. Current game loader comments
                # this compatibility branch out, but source records retain it.
                size = 64
                block_counts['10:legacy104-raw64'] += 1
            else:
                version, size = struct.unpack_from('<II', plain, pos)
                pos += 8
                if not 0 < kind <= 1000:
                    raise ValueError('Unknown source item block range')
                block_counts[f'{kind}:{version:#x}'] += 1
                if kind == 1:
                    basic_version = version
                    basic = plain[pos:pos+size]
            if size > len(plain)-pos:
                raise ValueError('Source block past EOF')
            pos += size
        else:
            raise ValueError('Source item block budget exceeded')
        if basic is None or basic_version != 0x205 or len(basic) < 24:
            raise ValueError('Unsupported source basic block')
        main, sub = struct.unpack_from('<HH', basic)
        if (main, sub) in ids:
            raise ValueError('Duplicate source item ID')
        ids.add((main, sub))
        name_size = struct.unpack_from('<I', basic, 16)[0]
        raw_key = basic[20:20+name_size]
        if not 1 <= name_size <= 128 or raw_key[-1:] != b'\0':
            raise ValueError('Invalid source name-key field')
        key = raw_key[:-1].decode('ascii')
        if not re.fullmatch(r'IN_\d{3,5}_\d{3,5}', key):
            raise ValueError('Unexpected source item name key')
        refs = asset_refs(basic)
        records.append({'main': main, 'sub': sub, 'nameKey': key, 'recordIndex': index,
                        'basicVersion': basic_version, 'assetRefs': refs,
                        'recordOffset': record_begin, 'recordBytes': pos-record_begin,
                        'recordSemanticSHA256': sha(plain[record_begin:pos])})
    if pos != len(plain):
        raise ValueError('Item index did not reach exact EOF')
    encoder = bytes(inverse.index(i) for i in range(256))
    if plain[132:].translate(encoder) != item[132:]:
        raise ValueError('Item full-byte cipher roundtrip failed')
    return records, {'items': count, 'position': pos, 'size': len(plain), 'exactEOF': True,
                     'sourceCipher': 'ARRAY_ITEM_VER2', 'blocks': dict(block_counts)}


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    image = (SOURCE/'MiniA.exe').read_bytes()
    archive = (SOURCE/'Data/Glogic/glogic.rcc').read_bytes()
    with zipfile.ZipFile(io.BytesIO(archive)) as z:
        raws = {}
        for name in ('item.isf', 'ItemStrTable.txt'):
            choices = [i for i in z.infolist() if Path(i.filename.replace('\\', '/')).name.lower() == name.lower()]
            if len(choices) != 1:
                raise ValueError('Ambiguous item/name RCC member')
            raws[name] = z.read(choices[0])
    matches, start = [], 0
    while True:
        at = image.find(b'RXF2', start)
        if at < 0:
            break
        start = at+4
        candidate = image[at+4:at+36]
        if len(candidate) == 32 and Cipher(algorithms.ChaCha20(candidate, bytes(4)+raws['item.isf'][16:28]), mode=None).encryptor().update(bytes(64))[:4] == raws['item.isf'][28:32]:
            matches.append((at, candidate))
    if len(matches) != 1:
        raise ValueError('Source wrapper profile is ambiguous')
    key_at, key = matches[0]
    unwrapped = {name: unwrap(value, key) for name, value in raws.items()}
    records, audit = parse_item_records(unwrapped['item.isf'])
    strings = unwrapped['ItemStrTable.txt']
    if struct.unpack_from('<I', strings)[0] != 6 or (len(strings)-4)%16:
        raise ValueError('Unexpected source string encryption')
    location = 0x5d9fb4 + key_at-0x5e0418
    material = image[location:location+32]
    aes_key = bytes(((v ^ 0x21)+0x31)&255 for v in material)
    decoded = Cipher(algorithms.AES(aes_key), modes.ECB()).decryptor().update(strings[4:]).rstrip(b'\0')
    names, duplicate_keys = {}, []
    for line in decoded.splitlines():
        columns = line.split(b'/', 1)[0].split(b'\t')
        # Match CString::Tokenize: skip empty tab tokens; source first key wins.
        columns = [p for p in columns if p]
        if not columns or not re.fullmatch(rb'IN_\d{3,5}_\d{3,5}', columns[0]):
            continue
        key_name = columns[0].decode('ascii')
        value = ansi(columns[1]) if len(columns)>1 else ''
        if key_name in names:
            duplicate_keys.append(key_name)
        else:
            names[key_name] = value
    if len(names) < 10000:
        raise ValueError('Name-table decode did not produce structured item rows')
    converted = json.loads((PACKAGE/'Conversion.json').read_text(encoding='utf-8'))
    package_names = defaultdict(list)
    primary_new_names = set()
    for row in converted['files']:
        native_path = row['originalRelativePath']
        package_names[Path(native_path).name.lower()].append(row['path'])
        if Path(native_path).suffix.lower() in MODEL_EXTENSIONS and row['reason'] in ('added-in-rcc', 'changed-in-rcc', 'new-loose-update-20261030'):
            primary_new_names.add(Path(native_path).name.lower())
    linked, roots = [], set()
    for record in records:
        record['name'] = names.get(record['nameKey'], '')
        record['nameStatus'] = 'table-name' if record['name'] else 'missing-or-empty-name-table-row'
        record['nameEncoding'] = 'cp874'
        direct = []
        for ref in record['assetRefs']:
            name = Path(ref['path'].replace('\\', '/')).name.lower()
            ref['packageMatches'] = package_names.get(name, [])
            if name in primary_new_names:
                direct.append(ref['path'])
                roots.add(name)
        record['updatedPrimaryRefs'] = sorted(set(direct), key=str.lower)
        if direct:
            linked.append(record)
    summary = {**audit, 'source': str(SOURCE), 'package': str(PACKAGE),
               'sourceHashes': {'MiniA.exe': sha(image), 'Data/Glogic/glogic.rcc': sha(archive),
                                **{f'glogic.rcc::{k}': sha(v) for k,v in raws.items()}},
               'itemNames': len(names), 'duplicateNameKeys': duplicate_keys,
               'linkedItems': len(linked), 'linkedUpdatedPrimaryRoots': len(roots),
               'sourceFilesModified': False, 'itemTablesConvertedOrDeployed': False,
               'assetRoleLimitation': 'Source205 layout differs from current Refresh. Asset refs are proved length-prefixed source strings; no guessed class-slot remap.'}
    (OUT/'all-items.json').write_text(json.dumps(records, ensure_ascii=True, indent=2), encoding='utf-8')
    (OUT/'linked-items.json').write_text(json.dumps(linked, ensure_ascii=True, indent=2), encoding='utf-8')
    (OUT/'index-audit.json').write_text(json.dumps(summary, ensure_ascii=True, indent=2), encoding='utf-8')
    print(json.dumps({k:v for k,v in summary.items() if k not in ('sourceHashes', 'blocks', 'duplicateNameKeys')}, ensure_ascii=True, indent=2))
    cats = [r for r in linked if any('thecat_lovely' in a['path'].lower() for a in r['assetRefs'])]
    print('CAT_ITEMS', json.dumps([{'main':r['main'], 'sub':r['sub'], 'name':r['name'], 'primary':r['updatedPrimaryRefs']} for r in cats], ensure_ascii=True))


if __name__ == '__main__':
    main()

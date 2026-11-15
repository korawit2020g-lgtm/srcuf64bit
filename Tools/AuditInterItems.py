"""Read only the updated INTER item pair from RCC; stage verified payloads."""
import hashlib
import json
import re
import struct
import sys
import zipfile
from collections import Counter
from pathlib import Path
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
SOURCE = Path(r'F:\RanOnline_INTEReSports')
OUT = ROOT / 'test-results/ItemCompatibility-INTEReSports-20261030-01'


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


def tables():
    for filename in ('ByteCryptDef.h', 'ByteCryptDefVer1.h', 'ByteCryptDefVer2.h'):
        text = (ROOT / 'Lib_Engine/Common' / filename).read_text(encoding='latin1')
        for match in re.finditer(r'\b(ARRAY_\w+)\s*\[256\]\s*=\s*\{([^}]+)\}', text, re.S):
            table = bytes(int(v, 16) for v in re.findall(r'0x[0-9a-fA-F]{2}\b', match[2]))
            if len(table) == 256 and len(set(table)) == 256:
                yield match[1], table


def parse_items(data):
    if not data.startswith(b'GLITEM\0') or len(data) < 136:
        raise ValueError('Not a GLITEM file')
    count = struct.unpack_from('<I', data, 132)[0]
    if not 0 < count < 100000:
        raise ValueError('Invalid item count')
    at, ids, blocks, records = 136, set(), Counter(), []
    for index in range(count):
        begin = at
        record_version = struct.unpack_from('<I', data, at)[0]
        at += 4
        if record_version > 0x104:
            raise ValueError('Unexpected record version')
        item_id, name = None, None
        for _ in range(100):
            kind = struct.unpack_from('<I', data, at)[0]
            at += 4
            if kind == 0xEDEDEDED:
                break
            version, size = struct.unpack_from('<II', data, at)
            at += 8
            if not 0 < kind < 100 or size > len(data) - at:
                raise ValueError('Block bounds invalid')
            blocks[f'{kind}:{version:#x}:{size}'] += 1
            if kind == 1:
                item_id = struct.unpack_from('<HH', data, at)
                if item_id in ids:
                    raise ValueError('Duplicate item ID')
                ids.add(item_id)
                key = re.search(rb'IN_\d{3}_\d{3}', data[at:at+min(size, 256)])
                name = key[0].decode('ascii') if key else None
            at += size
        else:
            raise ValueError('Item block budget exceeded')
        if item_id is None:
            raise ValueError('Missing basic block')
        records.append({'main': item_id[0], 'sub': item_id[1], 'nameKey': name,
                        'offset': begin, 'size': at-begin, 'semanticSHA256': sha(data[begin:at])})
    if at != len(data):
        raise ValueError('Item reader did not reach exact EOF')
    return {'count': count, 'position': at, 'size': len(data),
            'blocks': dict(blocks), 'records': records}


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    archive = SOURCE / 'Data/Glogic/glogic.rcc'
    image = (SOURCE / 'MiniA.exe').read_bytes()
    hashes = {'MiniA.exe': sha(image), 'Data/Glogic/glogic.rcc': sha(archive.read_bytes())}
    with zipfile.ZipFile(archive) as z:
        entries = {}
        for name in ('item.isf', 'ItemStrTable.txt'):
            matches = [i for i in z.infolist() if Path(i.filename.replace('\\', '/')).name.lower() == name.lower()]
            if len(matches) != 1:
                raise ValueError('Ambiguous item RCC entry')
            info = matches[0]
            entries[name] = (z.read(info), {'entry': info.filename, 'timestamp': info.date_time})

    probe = entries['item.isf'][0]
    keys, start = [], 0
    while True:
        at = image.find(b'RXF2', start)
        if at < 0:
            break
        start = at + 4
        candidate = image[at+4:at+36]
        if len(candidate) == 32 and Cipher(algorithms.ChaCha20(candidate, bytes(4)+probe[16:28]), mode=None).encryptor().update(bytes(64))[:4] == probe[28:32]:
            keys.append((at, candidate))
    if len(keys) != 1:
        raise ValueError('No unique authenticated wrapper material in supplied client')
    key_at, key = keys[0]
    plains, inputs = {}, {}
    for name, (raw, meta) in entries.items():
        if raw[:4] != b'RXF2' or struct.unpack_from('<HBBI', raw, 4) != (2, 0, 1, len(raw)-32):
            raise ValueError('Unexpected updated source wrapper')
        nonce = raw[16:28]
        confirm = Cipher(algorithms.ChaCha20(key, bytes(4)+nonce), mode=None).encryptor().update(bytes(64))[:4]
        if confirm != raw[28:32]:
            raise ValueError('Wrapper material confirmation failed')
        plain = Cipher(algorithms.ChaCha20(key, struct.pack('<I', 1)+nonce), mode=None).decryptor().update(raw[32:])
        auth = hashlib.sha256(key+plain).digest()
        if auth[:12] != nonce or auth[12:16] != raw[12:16]:
            raise ValueError('Wrapper content authentication failed')
        plains[name] = plain
        inputs[name] = {**meta, 'wrappedSHA256': sha(raw), 'unwrappedSHA256': sha(plain), 'bytes': len(plain)}
        (OUT / ('inter-unwrapped-'+name)).write_bytes(plain)
        loose = (SOURCE / 'Data/Glogic' / name).read_bytes()
        hashes['Data/Glogic/'+name] = sha(loose)
        inputs[name]['olderLooseBytes'] = len(loose)
        inputs[name]['olderLooseSHA256'] = sha(loose)

    item = plains['item.isf']
    source_version = struct.unpack_from('<I', item, 128)[0]
    matches = []
    for symbol, table in tables():
        inverse = bytes(table.index(i) for i in range(256))
        head = item[132:156].translate(inverse)
        count, rec, kind, basic, size = struct.unpack_from('<5I', head)
        if not (0 < count < 100000 and rec <= 0x104 and kind == 1 and 0x100 <= basic <= 0x300 and 32 <= size <= 4096):
            continue
        decoded = item[:132] + item[132:].translate(inverse)
        try:
            layout = parse_items(decoded)
        except (ValueError, struct.error):
            continue
        if decoded[132:].translate(table) != item[132:]:
            raise ValueError('Item byte-cipher roundtrip failed')
        matches.append((symbol, decoded, layout))
    if len(matches) != 1:
        raise ValueError(f'Expected one completely parsed native item cipher, got {len(matches)}')
    symbol, decoded, layout = matches[0]
    # Version 0 does not select any cipher in GLItemMan, preserving all records.
    candidate = decoded[:128] + struct.pack('<I', 0) + decoded[132:]
    (OUT / 'inter-native-candidate.isf').write_bytes(candidate)
    (OUT / 'item-records.json').write_text(json.dumps(layout, indent=2), encoding='utf-8')

    strings = plains['ItemStrTable.txt']
    if struct.unpack_from('<I', strings)[0] != 6 or (len(strings)-4) % 16:
        raise ValueError('Unexpected source name-table format')
    material_candidates = [(0x5d9fb4 + key_at-0x5e0418, image[0x5d9fb4+key_at-0x5e0418:0x5d9fb4+key_at-0x5e0418+32])]
    begin, end = max(0, key_at-0x10000), min(len(image), key_at+0x10000)
    for m in re.finditer(rb'[\x20-\x7e]{16,64}\x00', image[begin:end]):
        at = begin+m.start()
        material_candidates.extend([(at, image[at:at+32]), (at, m[0][:-1][:32].ljust(32, b'\0'))])
    seen, string_matches = set(), []
    for at, material in material_candidates:
        if len(material) != 32:
            continue
        aes_key = bytes(((v ^ 0x21)+0x31) & 255 for v in material)
        if aes_key in seen:
            continue
        seen.add(aes_key)
        first = Cipher(algorithms.AES(aes_key), modes.ECB()).decryptor().update(strings[4:4100])
        if len(re.findall(rb'IN_\d{3}_\d{3}', first)) < 3:
            continue
        plain = Cipher(algorithms.AES(aes_key), modes.ECB()).decryptor().update(strings[4:]).rstrip(b'\0')
        if len(re.findall(rb'(?m)^\s*IN_\d{3}_\d{3}', plain)) > 100:
            string_matches.append((at, plain))
    if len(string_matches) != 1:
        raise ValueError('No unique verified item name table material')
    material_at, strings_plain = string_matches[0]
    (OUT / 'inter-strings-plain.bin').write_bytes(strings_plain)
    if sha(archive.read_bytes()) != hashes['Data/Glogic/glogic.rcc']:
        raise ValueError('Input archive changed during inspection')
    report = {'source': str(SOURCE), 'sourceHashes': hashes, 'inputs': inputs,
              'sourceItemVersion': hex(source_version), 'sourceCipher': symbol,
              'items': layout['count'], 'exactEOF': layout['position'] == layout['size'],
              'semanticBodySHA256': sha(decoded[132:]), 'stringBytes': len(strings_plain),
              'nameRows': len(re.findall(rb'(?m)^\s*IN_\d{3}_\d{3}', strings_plain)),
              'wrapperMaterialOffset': hex(key_at), 'stringMaterialOffset': hex(material_at),
              'keysExported': False, 'sourceFilesModified': False}
    (OUT / 'Audit.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps({k: v for k, v in report.items() if k not in ('sourceHashes', 'inputs')}, indent=2))


if __name__ == '__main__':
    main()

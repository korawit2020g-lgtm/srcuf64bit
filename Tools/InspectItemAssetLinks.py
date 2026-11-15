"""Read-only bounded item/asset inspection using native item block layout."""
import argparse
import json
import re
import struct
import zipfile
from pathlib import Path


def u32(data, pos):
    return struct.unpack_from('<I', data, pos)[0]


def table(symbol):
    for filename in ('ByteCryptDef.h', 'ByteCryptDefVer1.h', 'ByteCryptDefVer2.h'):
        text = (Path(__file__).resolve().parents[1] / 'Lib_Engine/Common' / filename).read_text(encoding='latin1')
        match = re.search(r'\b' + symbol + r'\s*\[256\]\s*=\s*\{([^}]+)\}', text, re.S)
        if match:
            encode = bytes(int(v, 16) for v in re.findall(r'0x[0-9a-fA-F]{2}\b', match[1]))
            if len(encode) != 256 or len(set(encode)) != 256:
                raise ValueError('Invalid table')
            return bytes(encode.index(i) for i in range(256))
    raise ValueError('Table not found: ' + symbol)


def strings(data):
    result = []
    for pos in range(len(data) - 4):
        length = u32(data, pos)
        if not 2 <= length <= 1024 or pos + 4 + length > len(data):
            continue
        value = data[pos+4:pos+4+length]
        if value[-1] == 0 and all(32 <= b <= 126 for b in value[:-1]):
            result.append({'Offset': pos, 'Value': value[:-1].decode('ascii')})
    return result


def inspect(raw, main, sub, related_asset=None):
    if not raw.startswith(b'GLITEM\0'):
        # Native CCrypt::Decryption for RCC entries, Crypt.h EN/EN2.
        decoded = bytes((((value - (548848 ^ 659865)) & 255) ^ (548848 & 255)) for value in raw)
        if not decoded.startswith(b'GLITEM\0'):
            # This deployed RCC uses a different outer key. Header-derived
            # inverse; require a full byte roundtrip and all item block bounds.
            decoded = bytes((((value - 175) & 255) ^ 85) for value in raw)
            if bytes((((value ^ 85) + 175) & 255) for value in decoded) != raw:
                raise ValueError('RCC outer roundtrip mismatch')
        if not decoded.startswith(b'GLITEM\0'):
            raise ValueError('Unrecognized GLITEM header/outer cipher')
        raw = decoded
    if len(raw) < 136:
        raise ValueError('Short item file')
    version = u32(raw, 128)
    symbol = ('ARRAY_ITEM_VER301' if version >= 0x301 else 'ARRAY_ITEM_VER4' if version >= 0x201
              else 'ARRAY_ITEM_VAR1' if version >= 0x200 else 'ARRAY_OLD' if version >= 0x100 else None)
    data = raw[:132] + (raw[132:].translate(table(symbol)) if symbol else raw[132:])
    count, pos = u32(data, 132), 136
    if count > 100000:
        raise ValueError('Invalid item count/version/cipher')
    matches = []
    related = []
    for index in range(count):
        record_version = u32(data, pos)
        if record_version > 0x104:
            raise ValueError('Invalid item record at %d' % pos)
        pos += 4
        item_id, basic = None, None
        while True:
            kind = u32(data, pos)
            pos += 4
            if kind == 0xEDEDEDED:
                break
            block_version, size = struct.unpack_from('<II', data, pos)
            pos += 8
            if kind > 100 or size > len(data) - pos:
                raise ValueError('Invalid block at %d' % pos)
            block = data[pos:pos+size]
            if kind == 1:
                item_id = struct.unpack_from('<HH', block)
                basic = (block_version, block)
            pos += size
        if item_id == (main, sub):
            matches.append({'Index': index, 'ItemVersion': hex(record_version),
                            'BasicVersion': hex(basic[0]), 'Strings': strings(basic[1])})
        if related_asset and basic and related_asset.lower().encode('ascii') in basic[1].lower():
            related.append({'Main': item_id[0], 'Sub': item_id[1]})
    return {'FileVersion': hex(version), 'Items': count, 'Matches': matches, 'RelatedItems': related}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('--main', type=int, required=True)
    parser.add_argument('--sub', type=int, required=True)
    parser.add_argument('--related-asset')
    args = parser.parse_args()
    if args.source.suffix.lower() == '.rcc':
        with zipfile.ZipFile(args.source) as archive:
            entries = [n for n in archive.namelist() if Path(n).name.lower() == 'item.isf']
            if len(entries) != 1:
                raise ValueError('Expected exactly one item.isf entry: ' + repr(entries))
            raw = archive.read(entries[0])
    else:
        raw = args.source.read_bytes()
    print(json.dumps({'Source': str(args.source), **inspect(raw, args.main, args.sub, args.related_asset)}, indent=2))

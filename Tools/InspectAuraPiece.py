"""Read-only native APS core, trace, and effect-block inspection."""
import argparse
import hashlib
import json
import struct
import zipfile
from pathlib import Path
from InspectItemAssetLinks import table


def inspect(raw):
    if not raw.startswith(b'default\0'):
        raw = bytes((((b - 175) & 255) ^ 85) for b in raw)
    if raw[:128] != b'default\0' + bytes(120):
        raise ValueError('Invalid piece container header')
    piece_version = struct.unpack_from('<I', raw, 132)[0]
    if piece_version not in (0x201, 0x302):
        raise ValueError('Expected piece 0x201 or 0x302')
    data = raw[:136] + raw[136:].translate(table('ARRAY_PIECE_VAR1'))
    pos = 136

    def integer():
        nonlocal pos
        value = struct.unpack_from('<I', data, pos)[0]
        pos += 4
        return value

    def skip(size):
        nonlocal pos
        if size < 0 or pos + size > len(data):
            raise ValueError('Block past EOF')
        pos += size

    def string():
        nonlocal pos
        length = integer()
        start = pos
        skip(length)
        value = data[start:pos]
        if not value or value[-1] != 0:
            raise ValueError('Invalid string')
        return value[:-1].decode('ascii')

    def block():
        version, size = integer(), integer()
        start = pos
        skip(size)
        return version, size, data[start:pos]

    ref = integer()
    skeleton, skin, mesh = string(), string(), string()
    materials = integer()
    for _ in range(materials):
        block()
    piece_type, weapon_where = integer(), integer()
    slot = string()
    skip(68)  # user-slot matrix + slot DWORD
    traces = integer()
    for _ in range(traces):
        string()
        version, recorded_size = integer(), integer()
        if version == 0x101:
            # Match SVERTEXINFLU::LoadFile; its SAVE overcounts bone bytes
            # in recorded_size, so do not use that size for known 0x101.
            skip(28)  # vertex index + vector + normal
            bones = integer()
            if bones and bones != 0xFFFFFFFF:
                if bones > 4096:
                    raise ValueError('Invalid bone count')
                skip(bones * 8)
        else:
            skip(recorded_size)
    effects = []
    effect_count_offset = pos
    for _ in range(integer()):
        kind = integer()
        version, size, payload = block()
        printable = [s.decode('ascii') for s in __import__('re').findall(rb'[ -~]{5,}', payload)]
        effects.append({'Type': kind, 'Version': hex(version), 'Size': size, 'Strings': printable,
                        'PayloadSHA256': hashlib.sha256(payload).hexdigest().upper()})
    flag_offset = pos
    flag = integer()
    if piece_version == 0x302:
        # Match LoadPiece_0301: hair, cape, and waist option/string pairs.
        for _ in range(3):
            integer()
            string()
    if pos != len(data):
        raise ValueError('Trailing bytes / layout mismatch')
    return {'NativeSHA256': hashlib.sha256(raw).hexdigest().upper(), 'Skeleton': skeleton,
            'Skin': skin, 'Mesh': mesh, 'MaterialCount': materials, 'Traces': traces,
            'Effects': effects, 'Flag': flag, 'EffectCountOffset': effect_count_offset,
            'FlagOffset': flag_offset, 'FullLayoutChecked': True}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('--entry')
    args = parser.parse_args()
    if args.entry:
        with zipfile.ZipFile(args.source) as archive:
            raw = archive.read(args.entry)
    else:
        raw = args.source.read_bytes()
    print(json.dumps({'Source': str(args.source), 'Entry': args.entry, **inspect(raw)}, indent=2))

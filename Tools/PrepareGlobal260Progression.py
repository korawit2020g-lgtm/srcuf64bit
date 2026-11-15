"""Build an isolated Global 260/237 data package. Never writes to the game tree."""
import argparse
import collections
import copy
import ctypes
import hashlib
import json
from pathlib import Path
import re
import struct
import zipfile

SOURCE = Path(__file__).resolve().parents[1]
MAX_LEVEL = 260
CAPACITY = 300


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


class Cipher:
    def __init__(self, library):
        self.library = ctypes.CDLL(str(library))
        self.library.transform.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_int,
                                          ctypes.c_char_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
        source = (SOURCE / 'Lib_Engine/Common/Rijndael.cpp').read_text(encoding='latin1')
        self.keys = re.findall(r'"([^"]+)"', source.split('sm_Version[VERSION]')[1].split('};')[0])
        if len(self.keys) != 9:
            raise ValueError('Unsupported native text cipher')

    def transform(self, raw, encrypt=False):
        version = struct.unpack_from('<I', raw)[0]
        if not 1 <= version <= 9 or (len(raw) - 4) % 16:
            raise ValueError('Invalid native text version/length')
        length = 16 if version < 3 else 32
        key = self.keys[version - 1].encode('ascii').ljust(length, b'\0')
        output = ctypes.create_string_buffer(len(raw) - 4)
        if not self.library.transform(version, key, length, raw[4:], output, len(raw) - 4, int(encrypt)):
            raise ValueError('Native cipher failed')
        return raw[:4] + output.raw

    def text(self, raw):
        plain = self.transform(raw)
        if self.transform(plain, True) != raw:
            raise ValueError('Cipher roundtrip failed')
        return plain[4:].rstrip(b'\0')

    def encode(self, original, text):
        payload = text + b'\0' * (-len(text) % 16)
        result = self.transform(original[:4] + payload, True)
        if self.transform(result) != original[:4] + payload:
            raise ValueError('Encoded text roundtrip failed')
        return result


def outer(raw, encrypt=False):
    # Lib_Engine/Crypt.h default profile; validated against each original entry.
    if encrypt:
        return bytes(((value ^ (4561237 & 255)) + ((4561237 ^ 12656634) & 255)) & 255 for value in raw)
    return bytes((((value - ((4561237 ^ 12656634) & 255)) & 255) ^ (4561237 & 255)) for value in raw)


def byte_table(symbol):
    for name in ('ByteCryptDef.h', 'ByteCryptDefVer1.h', 'ByteCryptDefVer2.h'):
        source = (SOURCE / 'Lib_Engine/Common' / name).read_text(encoding='latin1')
        match = re.search(r'\b' + symbol + r'\s*\[256\]\s*=\s*\{([^}]+)\}', source, re.S)
        if match:
            table = bytes(int(value, 16) for value in re.findall(r'0x[0-9a-fA-F]{2}\b', match[1]))
            if len(table) != 256 or len(set(table)) != 256:
                raise ValueError('Invalid byte cipher table')
            return bytes(table.index(i) for i in range(256))
    raise ValueError('Native byte cipher table not found')


def audit_skills(raw):
    if not raw.startswith(b'GLSKILL\0'):
        raise ValueError('Invalid skill header')
    version = struct.unpack_from('<I', raw, 128)[0]
    table = byte_table('ARRAY_SKILL_VER3' if version >= 0x200 else 'ARRAY_OLD')
    data = raw[:132] + raw[132:].translate(table)
    count = struct.unpack_from('<I', data, 132)[0]
    if not 0 < count < 10000:
        raise ValueError('Invalid skill count')
    pos = 136
    classes = collections.defaultdict(list)
    ids = set()
    for _ in range(count):
        if struct.unpack_from('<I', data, pos)[0] != 0x100:
            raise ValueError('Unsupported skill record')
        pos += 4
        for kind in range(1, 6):
            actual, bv, size = struct.unpack_from('<III', data, pos)
            if actual != kind or not 0 < size < 100000:
                raise ValueError('Invalid skill block')
            pos += 12
            if kind == 1:
                skill_id = struct.unpack_from('<HH', data, pos)
                if skill_id in ids:
                    raise ValueError('Duplicate skill ID')
                ids.add(skill_id)
            if kind == 3:
                if bv != 0x102 or size != 228:
                    raise ValueError('Unsupported SLEARN layout')
                mask = struct.unpack_from('<I', data, pos)[0]
                required = struct.unpack_from('<I', data, pos + 12)[0]
                if mask and 1 <= required <= 300:
                    for index in range(16):
                        if mask & (1 << index):
                            classes[index].append(required)
            if kind in (1, 3):
                pos += size
            else:
                # Variable-length fields do not use the advertised sizeof.
                next_kind = kind + 1 if kind < 5 else 0xedededed
                marker = struct.pack('<I', next_kind)
                candidate = pos
                while True:
                    candidate = data.find(marker, candidate)
                    if candidate < 0:
                        raise ValueError('Missing skill block boundary')
                    if next_kind == 0xedededed:
                        if candidate + 4 == len(data) or data[candidate+4:candidate+12] == struct.pack('<II', 0x100, 1):
                            break
                    elif candidate + 12 <= len(data):
                        nv, ns = struct.unpack_from('<II', data, candidate + 4)
                        if 0x100 <= nv <= 0x120 and 0 < ns < 100000:
                            break
                    candidate += 1
                pos = candidate
        if struct.unpack_from('<I', data, pos)[0] != 0xedededed:
            raise ValueError('Invalid skill record terminator')
        pos += 4
    if pos != len(data):
        raise ValueError('Skill table not fully consumed')
    if any(237 not in classes[i] for i in range(14)):
        raise ValueError('A supported class/sex is missing level237 skills')
    return {'records': count, 'classes': [
        {'classBit': i, 'highestFirstLearnLevel': max(v), 'level237Skills': v.count(237)}
        for i, v in sorted(classes.items())], 'sha256': sha(raw)}


def extend_experience(cipher, raw):
    text = cipher.text(raw)
    lines = text.splitlines()
    if not lines or any(not re.fullmatch(rb'[0-9]+', line.strip()) for line in lines):
        raise ValueError('Non-numeric experience row')
    values = [int(line) for line in lines]
    if not 2 <= len(values) <= CAPACITY or values[0] < 0:
        raise ValueError('Invalid experience table length')
    if any(value <= 0 or value >= 2**63 - 1 for value in values[1:]):
        raise ValueError('Invalid finite experience value')
    if any(a > b for a, b in zip(values, values[1:])):
        raise ValueError('Descending experience table')
    # Preserve the original curve. Fill only the absent indices with its last
    # finite value; balancing rates is a later, measured operation.
    missing = max(0, MAX_LEVEL + 1 - len(values))
    additions = b'\r\n'.join(str(values[-1]).encode('ascii') for _ in range(missing))
    if missing:
        prefix = text if text.endswith((b'\r', b'\n')) else text + b'\r\n'
        result = cipher.encode(raw, prefix + additions + b'\r\n')
    else:
        result = raw
    output_values = [int(line) for line in cipher.text(result).splitlines()]
    if output_values[:len(values)] != values or len(output_values) <= MAX_LEVEL:
        raise ValueError('Experience extension changed existing values or missed cap')
    return result, {'beforeRows': len(values), 'afterRows': len(output_values),
                    'addedRows': missing, 'existingValuesPreserved': True,
                    'capIndex': MAX_LEVEL, 'capExperience': output_values[MAX_LEVEL],
                    'beforeSHA256': sha(raw), 'afterSHA256': sha(result)}


def write_new(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('xb') as stream:
        stream.write(data)


def prepare(game, package, library):
    game = game.resolve(strict=True)
    package = package.resolve()
    if package == game or game in package.parents or package in game.parents:
        raise ValueError('Output must be separate from the entire game tree')
    report_path = package / 'QA/Data260.json'
    if report_path.exists():
        raise ValueError('Preserve existing package/report; choose another output')
    cipher = Cipher(library)
    base = game / 'Data/Glogic'
    protected = [game/'config.ini', base/'default.charclass', base/'skill.ssf',
                 base/'exptable_max.bin', base/'exptable_max_2nd.bin', base/'glogic.rcc']
    protected += [p for p in (game/'ServerField.exe', game/'MiniA.exe',
                   game/'Server-x64/ServerField.exe', game/'Client-x86/MiniA.exe') if p.is_file()]
    fingerprints = {str(p): sha(p.read_bytes()) for p in protected}
    defaults = cipher.text((base/'default.charclass').read_bytes())
    caps = {name.decode(): int(value) for name, value in re.findall(
        rb'(?m)^\s*(wMAX_(?:EXTREME_)?LEVEL)\s+(\d+)', defaults)}
    if caps != {'wMAX_LEVEL': MAX_LEVEL, 'wMAX_EXTREME_LEVEL': MAX_LEVEL}:
        raise ValueError('Both existing level caps must already be260; review before changing')
    report = {'gameRoot': str(game), 'sourceRoot': str(SOURCE), 'caps': caps,
              'requiredRows': MAX_LEVEL+1, 'skills': audit_skills((base/'skill.ssf').read_bytes()),
              'experience': {}, 'rccPreservedEntries': 0, 'runtimeDataModeNotAssumed': True,
              'deployed': False, 'liveSQL': False, 'originalSHA256': fingerprints}
    replacements = {}
    for name in ('exptable_max.bin', 'exptable_max_2nd.bin'):
        original = (base/name).read_bytes()
        replacements[name], report['experience'][name] = extend_experience(cipher, original)
    archive = base/'glogic.rcc'
    with zipfile.ZipFile(archive) as source:
        entries = source.infolist()
        names = [info.filename for info in entries]
        if len(names) != len(set(names)):
            raise ValueError('Duplicate RCC member names')
        for name in ('default.charclass', 'skill.ssf'):
            matches = [info for info in entries if Path(info.filename).name.lower() == name]
            if len(matches) != 1:
                raise ValueError('Missing or ambiguous RCC compatibility entry')
            archived = outer(source.read(matches[0]))
            loose = (base/name).read_bytes()
            same = (cipher.text(archived) == cipher.text(loose)) if name.endswith('.charclass') else archived == loose
            if not same:
                raise ValueError('Loose/RCC caps or skills differ; reconcile before packaging')
        report['looseRccCapsAndSkillsMatch'] = True
        for name in replacements:
            matches = [info for info in entries if Path(info.filename).name.lower() == name]
            if len(matches) != 1:
                raise ValueError('Missing or ambiguous RCC experience entry')
            raw = source.read(matches[0])
            decoded = outer(raw)
            if outer(decoded, True) != raw or cipher.text(decoded) != cipher.text((base/name).read_bytes()):
                raise ValueError('Loose/RCC experience differs; reconcile before packaging')
        for side in ('Client', 'Server'):
            out = package/'Ready'/side/'Data/Glogic'
            for name, data in replacements.items():
                write_new(out/name, data)
            destination = out/'glogic.rcc'
            if destination.exists():
                raise ValueError('Preserve existing prepared RCC')
            with zipfile.ZipFile(destination, 'x') as target:
                target.comment = source.comment
                for info in entries:
                    name = Path(info.filename).name.lower()
                    raw = outer(replacements[name], True) if name in replacements else source.read(info)
                    # ZipFile writes offsets/sizes back into ZipInfo. Never let
                    # it mutate the source archive's own member descriptors.
                    target.writestr(copy.copy(info), raw)
            with zipfile.ZipFile(destination) as target:
                if target.namelist() != names or target.comment != source.comment:
                    raise ValueError('RCC membership changed')
                for info in entries:
                    name = Path(info.filename).name.lower()
                    expected = outer(replacements[name], True) if name in replacements else source.read(info)
                    if target.read(info.filename) != expected:
                        raise ValueError('RCC member verification failed')
            report['rccPreservedEntries'] = len(entries) - len(replacements)
    for path, digest in fingerprints.items():
        if sha(Path(path).read_bytes()) != digest:
            raise ValueError('Original game file changed during preparation')
    report['originalFilesUnchanged'] = True
    report['preparedSHA256'] = {str(p.relative_to(package)): sha(p.read_bytes())
                                for p in (package/'Ready').rglob('*') if p.is_file()}
    write_new(report_path, json.dumps(report, ensure_ascii=False, indent=2).encode('utf-8'))
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--cipher-library', type=Path, required=True)
    args = parser.parse_args()
    result = prepare(args.game, args.output, args.cipher_library)
    print(json.dumps({'report': str(args.output/'QA/Data260.json'), 'caps': result['caps'],
                      'experience': result['experience'], 'skillRecords': result['skills']['records'],
                      'originalFilesUnchanged': result['originalFilesUnchanged']}, indent=2))

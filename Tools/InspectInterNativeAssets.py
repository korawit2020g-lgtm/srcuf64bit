"""Bounded read-only metadata inspection for canonical Refresh skin assets.

Call inspect(raw_bytes, '.aps') after removing any external transport wrapper.
Native piece/container byte substitution remains in the input. No rendering is
performed; effect payloads are checked for bounds, not semantic compatibility.
"""
import argparse
import functools
import json
import math
import re
import struct
import sys
from pathlib import Path

sys.dont_write_bytecode = True
from InspectItemAssetLinks import table


class AssetFormatError(ValueError):
    pass


@functools.lru_cache(maxsize=None)
def native_table(symbol):
    return table(symbol)


class Reader:
    def __init__(self, data, pos=0):
        self.data, self.pos = data, pos

    def take(self, size):
        if size < 0 or self.pos + size > len(self.data):
            raise AssetFormatError('Read past EOF at %d + %d' % (self.pos, size))
        value = self.data[self.pos:self.pos + size]
        self.pos += size
        return value

    def u32(self):
        return struct.unpack('<I', self.take(4))[0]

    def boolean(self):
        value = self.u32()
        # Win32 BOOL is any nonzero DWORD; native loaders use truthiness.
        return bool(value)

    def count(self, limit=4096):
        value = self.u32()
        if value > limit:
            raise AssetFormatError('Count budget exceeded: %d' % value)
        return value

    def string(self):
        length = self.count(65536)
        value = self.take(length)
        if not value or value[-1] != 0 or b'\0' in value[:-1]:
            raise AssetFormatError('Invalid length-prefixed NUL string')
        # Preserve ANSI bytes reversibly; filesystem resolver chooses encoding.
        return value[:-1].decode('latin1')

    def floats(self, count):
        values = struct.unpack('<' + 'f' * count, self.take(4 * count))
        if not all(math.isfinite(value) for value in values):
            raise AssetFormatError('Non-finite transform/bounds')
        return values

    def block(self):
        version, size = self.u32(), self.count(len(self.data))
        offset = self.pos
        return version, size, offset, self.take(size)

    def eof(self):
        if self.pos != len(self.data):
            raise AssetFormatError('Trailing bytes/layout mismatch: %d/%d' % (self.pos, len(self.data)))


def reference(result, kind, path, **extra):
    if path:
        result['references'].append({'kind': kind, 'path': path, **extra})


def material(r, result):
    version, size, offset, payload = r.block()
    item = {'kind': 'material', 'version': version, 'size': size, 'offset': offset}
    result['blocks'].append(item)
    m = Reader(payload)
    if version in (0x200, 0x101):
        m.take(8)
        texture = m.string()
    elif version == 0x102:
        m.take(12)
        texture = m.string()
    elif version == 0x104:
        m.take(64)  # 2DWORD + 3vec3 + DWORD + 2vec2.
        texture = m.string()
    elif version == 0x100:
        texture = m.string()
        m.take(8)
    else:
        raise AssetFormatError('Unsupported SMATERIAL_PIECE version %x' % version)
    m.eof()
    reference(result, 'texture', texture)


def traces(r, result, fixed_count=None):
    result['traceCount'] = r.count() if fixed_count is None else fixed_count
    for index in range(result['traceCount']):
        trace_name = r.string() if fixed_count is None else 'legacy-trace-%d' % index
        trace_version, trace_size = r.u32(), r.count(len(r.data))
        offset = r.pos
        if trace_version != 0x101:
            raise AssetFormatError('Unsupported SVERTEXINFLU version %x' % trace_version)
        r.u32()  # vertex index
        r.floats(6)
        bones = r.u32()
        if bones not in (0, 0xffffffff):
            if bones > 4096:
                raise AssetFormatError('Trace bone budget')
            r.take(bones * 4)  # native reads all bone indices, then weights.
            r.floats(bones)
        # Native SAVE overcounts bone bytes in dwSize. Follow known LOAD101.
        result['blocks'].append({'kind': 'trace', 'name': trace_name,
                                 'version': trace_version, 'size': trace_size,
                                 'consumedSize': r.pos - offset, 'offset': offset})


def effects(r, result):
    result['effectCount'] = r.count()
    for _ in range(result['effectCount']):
        effect_type = r.u32()
        effect_version, effect_size, offset, payload = r.block()
        effect = {'kind': 'effect', 'type': effect_type,
                  'version': effect_version, 'size': effect_size,
                  'offset': offset, 'validation': 'bounds-only'}
        result['blocks'].append(effect)
        if effect_type == 22:  # DxEffCharParticle::LoadFile
            if effect_version not in (0x101, 0x102):
                raise AssetFormatError('Unsupported Particle effect version')
            if effect_version == 0x102:
                r.floats(r.count() * 4)  # DXPOSDELTA(vec3,rate).
                r.floats(r.count() * 3)  # edit vec3 positions.
            else:
                r.floats(r.count() * 3)
                r.floats(r.count() * 4)
            effect['consumedSize'] = r.pos - offset
        elif effect_type == 24:  # DxEffCharBoneListEff::LoadFile
            if effect_version not in (0x100, 0x101):
                raise AssetFormatError('Unsupported BoneList effect version')
            def positions():
                for _ in range(r.count()):
                    r.string()
                    r.boolean()
                    r.floats(4)  # base vec3 + rate.
            def edit_bones():
                for _ in range(r.count()):
                    r.string()
                    r.boolean()
                    r.floats(3)
            if effect_version == 0x101:
                positions()
                edit_bones()
            else:
                edit_bones()
                positions()
            effect['consumedSize'] = r.pos - offset
        elif effect_type == 27:  # DxEffCharLine2BoneEff::LoadFile
            if effect_version not in (0x100, 0x101, 0x102, 0x103):
                raise AssetFormatError('Unsupported Line2Bone effect version')
            # Its declared dwSize covers only the property; variable bone
            # names and line arrays are serialized immediately after it.
            if effect_version >= 0x102:
                line_count = r.count()
                r.take(line_count * 8)
                for _ in range(r.count()):
                    r.string()
            else:
                for _ in range(r.count()):
                    r.string()
                r.take(r.count() * 8)
            effect['consumedSize'] = r.pos - offset
        # Suggestions are explicitly heuristic, never counted as proved refs.
        for value in re.findall(rb'[ -~]{4,}', payload):
            if re.search(rb'\.(?:dds|png|tga|bmp|jpg|mtf|x|mxf|cps|aps|abl|abf|egp|efp)$', value, re.I):
                result['suggestedReferences'].append({'kind': 'effect-heuristic',
                                                       'path': value.decode('ascii')})
    result['effectSemanticsTested'] = False


def piece(r, version, result):
    if version not in (0x101, 0x102, 0x103, 0x104, 0x105, 0x106, 0x107,
                       0x108, 0x109, 0x110, 0x112, 0x113, 0x114, 0x115,
                       0x116, 0x200, 0x201, 0x302):
        raise AssetFormatError('Unsupported piece metadata version %x' % version)
    result['refCount'] = r.u32()
    if version < 0x108:
        reference(result, 'skin', r.string())
        reference(result, 'skeleton', r.string())
        result['pieceType'] = r.u32()
        if version >= 0x106:
            result['weaponWhere'] = r.u32()
        result['meshName'] = r.string()
        if version >= 0x104:
            for _ in range(r.count()):
                material(r, result)
    else:
        reference(result, 'skeleton', r.string())
        reference(result, 'skin', r.string())
        result['meshName'] = r.string()
        if 0x112 <= version <= 0x116:
            result['legacyMaterialOption'] = r.u32()
        for _ in range(r.count()):
            material(r, result)
        result['pieceType'], result['weaponWhere'] = r.u32(), r.u32()
        if version >= 0x112:
            result['slotBone'] = r.string()
            r.floats(16)
            r.u32()  # DXSUSER_SLOT::dwUserSlot.
    if version == 0x108:
        effects(r, result)
        traces(r, result)
    else:
        traces(r, result, 8 if version == 0x101 else 10 if version == 0x102 else None)
        effects(r, result)
    if version >= 0x105:
        result['flags'] = r.u32()
    if version == 0x116:
        result['legacyOption'] = r.u32()
        result['legacyString'] = r.string()
    if version == 0x302:
        for kind in ('hair-piece', 'cape-piece', 'waist-piece'):
            option = r.u32()
            reference(result, kind, r.string(), option=option)
    # Every known DxSkinPiece loader returns after these fields without an
    # EOF test. Keep opaque trailing source bytes unchanged and report them.
    result['nativeTrailingPermitted'] = True


def abl(r, version, result):
    if version in (0x200, 0x201):
        result['strikeType'], result['pieceType'], result['weaponWhere'] = r.u32(), r.u32(), r.u32()
        reference(result, 'mask-piece', r.string())
        reference(result, 'bone-data', r.string())
        reference(result, 'skeleton', r.string())
        result['boneName'] = r.string()
        r.floats(18)  # two36-byte DXAFFINEPARTS, including scale.
    elif version in (0x100, 0x101):
        r.u32()
        reference(result, 'bone-data', r.string())
        reference(result, 'mask-piece', r.string())
        reference(result, 'skeleton', r.string())
        result['boneName'] = r.string()
        r.u32()
        if version == 0x101:
            result['strikeType'] = r.u32()
        result['pieceType'], result['weaponWhere'] = r.u32(), r.u32()
        r.floats(18)
    elif version == 0x102:
        r.u32()
        reference(result, 'bone-data', r.string())
        reference(result, 'mask-piece', r.string())
        reference(result, 'skeleton', r.string())
        r.u32()
        result['strikeType'], result['pieceType'] = r.u32(), r.u32()
        block_version, size, offset, payload = r.block()
        if block_version != 0x100:
            raise AssetFormatError('Unsupported ABL102 transform version %x' % block_version)
        block = Reader(payload)
        result['boneName'] = block.string()
        result['weaponWhere'] = block.u32()
        block.floats(18)
        block.u32()
        block.floats(16)
        block.eof()
        result['blocks'].append({'kind': 'transform', 'version': block_version, 'size': size, 'offset': offset})
    else:
        raise AssetFormatError('Unsupported ABL version %x' % version)
    if version == 0x201 and (result['strikeType'] >= 29 or result['pieceType'] >= 29):
        raise AssetFormatError('ABL201 piece/strike enum outside native PIECE_SIZE29')


def group(r, extension, version, result):
    if version != 0x200 and not (extension == '.abf' and version in (0x100, 0x101, 0x102)) and not (extension == '.vcf' and version in (0x100, 0x101, 0x102, 0x103)) and not (extension == '.chf' and version in (0x101, 0x102, 0x107, 0x108)):
        raise AssetFormatError('Unsupported %s group version %x' % (extension, version))
    if extension == '.chf' and version in (0x101, 0x102):
        result['scale'] = r.floats(1)[0]
    if version == 0x200:
        reference(result, 'skeleton', r.string())
    result['pieceCount'] = r.count()
    for index in range(result['pieceCount']):
        if r.boolean():
            reference(result, 'piece', r.string(), slot=index)
    if version < 0x200:
        result['nativeTrailingPermitted'] = True
        reference(result, 'skeleton', r.string())
    result['animationCount'] = r.count(10000)
    for _ in range(result['animationCount']):
        value = r.string()
        # Native ABF/CHF/VCF loader normalizes animation extension to .x.
        dot = value.rfind('.')
        normalized = value if extension == '.chf' and version in (0x101, 0x102) else value[:dot] + '.x' if dot >= 0 else '.x'
        reference(result, 'animation', normalized, recordedPath=value)
    if version < 0x200:
        if extension == '.chf' and version in (0x101, 0x102):
            if r.boolean():
                r.floats(6)
            if not r.boolean():
                return
            result['worldObject'] = r.boolean()
            if not r.boolean():
                return
            result['height'], result['radius'] = r.floats(2)
            result['reservedExists'] = r.boolean()
            return
        result['scale'] = r.floats(1)[0]
        if extension == '.chf' and version in (0x107, 0x108):
            result['legacyFloat'] = r.floats(1)[0]
        if not r.boolean():
            return
        result['height'], result['radius'] = r.floats(2)
        for _ in range(r.count()):
            r.floats(3)
            r.string()  # native discarded SBONESCALE.
        if r.boolean():
            r.floats(6)
        if not r.boolean():
            return
        result['worldObject'] = r.boolean()
        result['reservedExists'] = r.boolean()
        if extension == '.vcf':
            r.floats(6)
            result['frontBone'] = r.string()
            r.floats(6)
            result['backBone'] = r.string()
        return
    result['scale'], result['height'], result['radius'] = r.floats(3)
    r.floats(6)
    result['worldObject'] = r.boolean()
    if extension == '.abf':
        result['reservedExists'] = r.boolean()
    elif extension == '.vcf':
        result['frontBone'] = r.string()
        r.floats(9)
        result['backBone'] = r.string()
        r.floats(9)
        result['reservedExists'] = r.boolean()


def inspect(raw, extension):
    """Return proved refs/structure for canonical native encrypted bytes.

    Unsupported versions raise AssetFormatError instead of being relabelled.
    This checks metadata layout and exact EOF; it does not render meshes.
    """
    extension = extension.lower()
    if not extension.startswith('.'):
        extension = '.' + extension
    if len(raw) < 136 or raw[:128] != b'default\0' + bytes(120):
        raise AssetFormatError('Expected canonical default132-byte header')
    version = struct.unpack_from('<I', raw, 132)[0]
    if extension in ('.aps', '.cps', '.vps', '.cpp'):
        symbol = 'ARRAY_PIECE_VAR1'
        parser = piece
    elif extension in ('.abl', '.abf', '.chf', '.vcf'):
        symbol = 'ARRAY_CONTAINER_VAR1'
        parser = abl if extension == '.abl' else None
    else:
        raise AssetFormatError('Unsupported asset extension ' + extension)
    data = raw[:136] + raw[136:].translate(native_table(symbol)) if version >= 0x200 else raw
    r = Reader(data, 136)
    result = {'extension': extension, 'version': version, 'versionHex': hex(version),
              'nativeTable': symbol if version >= 0x200 else None,
              'references': [], 'suggestedReferences': [], 'blocks': [],
              'validation': 'metadata-layout-and-exact-eof', 'renderTested': False}
    if parser:
        parser(r, version, result)
    else:
        group(r, extension, version, result)
    if r.pos != len(data) and not result.get('nativeTrailingPermitted'):
        r.eof()
    elif r.pos != len(data):
        result['validation'] = 'native-layout-consumed-trailing-preserved'
        result['trailingBytes'] = len(data) - r.pos
    result['position'] = r.pos
    result['size'] = len(data)
    result['exactEOF'] = r.pos == len(data)
    return result


def convert_for_refresh(raw, extension):
    """Return (native_bytes, changes) for the two proved ABL mappings.

    Files without a proved mapping are returned unchanged, including ABL100
    variants that also fail after inserting an initial zero runtime DWORD.
    Call inspect() on the result to classify remaining incompatible inputs.
    """
    extension = extension.lower()
    if not extension.startswith('.'):
        extension = '.' + extension
    if extension != '.abl' or len(raw) < 136 or raw[:128] != b'default\0' + bytes(120):
        return raw, []
    version = struct.unpack_from('<I', raw, 132)[0]
    if version == 0x201:
        try:
            inspect(raw, '.abl')
            return raw, []
        except AssetFormatError:
            pass
        # Four audited toy files have an unencrypted native201 body even
        # though their version instructs Refresh to decrypt it. Require
        # exact native201 field consumption before encoding that body.
        try:
            reader = Reader(raw, 136)
            decoded = {'references': [], 'suggestedReferences': [], 'blocks': []}
            abl(reader, version, decoded)
            reader.eof()
        except AssetFormatError:
            return raw, []
        inverse = native_table('ARRAY_CONTAINER_VAR1')
        encoder = bytes(inverse.index(index) for index in range(256))
        candidate = raw[:136] + raw[136:].translate(encoder)
        checked = inspect(candidate, '.abl')
        if not checked['exactEOF'] or candidate[136:].translate(inverse) != raw[136:]:
            raise AssetFormatError('Plain ABL201 semantic roundtrip failed')
        return candidate, [{'kind': 'abl-payload-cipher', 'offset': 136,
                            'from': 'none', 'to': 'ARRAY_CONTAINER_VAR1',
                            'version': '0x201', 'headerPreserved': True,
                            'decodedPayloadPreserved': True,
                            'proof': 'plaintext-native201-field-layout-exact-eof-and-roundtrip'}]
    if version != 0x202:
        return raw, []
    candidate = raw[:132] + struct.pack('<I', 0x201) + raw[136:]
    try:
        checked = inspect(candidate, '.abl')
    except AssetFormatError:
        return raw, []
    if not checked['exactEOF']:
        raise AssetFormatError('ABL202 payload does not exactly match native201')
    if checked['strikeType'] >= 29 or checked['pieceType'] >= 29:
        # GLStrikeSelector passes strikeType into GLStrikeM::SLOT_SELECT,
        # which indexes a PIECE_SIZE29 array without a bounds check.
        # A source-only extended enum cannot be safely relabelled.
        return raw, []
    change = {'kind': 'abl-header-version', 'offset': 132, 'length': 4,
              'from': '0x202', 'to': '0x201', 'payloadPreserved': True,
              'proof': 'native201-field-layout-and-exact-eof',
              'pieceType': checked['pieceType'], 'strikeType': checked['strikeType']}
    if candidate[:132] != raw[:132] or candidate[136:] != raw[136:]:
        raise AssetFormatError('ABL payload preservation failed')
    return candidate, [change]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('--extension')
    args = parser.parse_args()
    print(json.dumps(inspect(args.source.read_bytes(), args.extension or args.source.suffix), ensure_ascii=True, indent=2))

"""Back up and stage the user-approved aura53 Alpha=0 fix. No live writes."""
import argparse
import copy
import hashlib
import json
import struct
import zipfile
import zlib
from pathlib import Path
from InspectAuraPiece import inspect
from InspectItemAssetLinks import table

LOOSE = Path(r'F:\Ran Refresh\Refresh Ran 150\Data\Skinobject\jv_ran_aura53.aps')
ARCHIVE = Path(r'F:\Ran Refresh\RAN REFRESH\Data\Skinobject\skinobject.rcc')
ENTRY = 'jv_ran_aura53.aps'
EXPECTED = '374B9C0B2967B4CFDF804B351D2C40EB2653F62A9A7776716D23C16F6E52223E'


def digest(data):
    return hashlib.sha256(data).hexdigest().upper()


def new_file(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('xb') as stream:
        stream.write(data)
    if path.read_bytes() != data:
        raise ValueError('Readback mismatch: ' + str(path))


def patch_piece(native):
    before = inspect(native)
    if digest(native) != EXPECTED or before['Mesh'] != 'Box001[Mesh]' or len(before['Effects']) != 1 or before['Effects'][0]['Type'] != 0:
        raise ValueError('Source differs from inspected aura53')
    inverse = table('ARRAY_PIECE_VAR1')
    encode = bytes(inverse.index(i) for i in range(256))
    plain = native[:136] + native[136:].translate(inverse)
    count_pos, flag_pos = before['EffectCountOffset'], before['FlagOffset']
    # Supported DxEffCharAlpha 0x102: flags, wait, play, height, alpha.
    # USETRANSLUCENT=1 makes alpha permanently 0 instead of a timed fade.
    alpha = struct.pack('<III Iffff', 10, 0x102, 20, 1, 0.0, 1.0, 50.0, 0.0)
    changed = bytearray(plain[:flag_pos] + alpha + plain[flag_pos:])
    struct.pack_into('<I', changed, count_pos, 2)
    if changed[:count_pos] != plain[:count_pos] or changed[count_pos+4:flag_pos] != plain[count_pos+4:flag_pos] or changed[flag_pos+32:] != plain[flag_pos:]:
        raise ValueError('Unexpected original piece changes')
    output = bytes(changed[:136]) + bytes(changed[136:]).translate(encode)
    after = inspect(output)
    if after['Effects'][:1] != before['Effects'] or after['Effects'][1]['Type'] != 10 or after['Effects'][1]['Version'] != '0x102':
        raise ValueError('Original effect changed / Alpha invalid')
    if struct.unpack_from('<Iffff', changed, flag_pos+12) != (1, 0.0, 1.0, 50.0, 0.0):
        raise ValueError('Incorrect constant Alpha property')
    return output, before, after


def replace_zip_entry(raw, info, start_dir, new_data):
    # Surgical classic ZIP update: preserve every other local record byte-for-byte.
    offset = info.header_offset
    if raw[offset:offset+4] != b'PK\x03\x04' or info.flag_bits != 0 or info.compress_type != 8:
        raise ValueError('Unsupported ZIP target flags/method')
    namesize, extrasize = struct.unpack_from('<HH', raw, offset+26)
    data_start = offset+30+namesize+extrasize
    data_end = data_start+info.compress_size
    compressor = zlib.compressobj(6, zlib.DEFLATED, -15)
    compressed = compressor.compress(new_data) + compressor.flush()
    crc = zlib.crc32(new_data) & 0xFFFFFFFF
    local = bytearray(raw[offset:data_start])
    struct.pack_into('<III', local, 14, crc, len(compressed), len(new_data))
    delta = len(compressed)-info.compress_size
    end = len(raw)-22
    if raw[end:end+4] != b'PK\x05\x06' or struct.unpack_from('<H',raw,end+20)[0] != 0:
        raise ValueError('Unsupported archive tail/comment')
    disk, cd_disk, count_disk, count, cd_size, cd_offset = struct.unpack_from('<HHHHII',raw,end+4)
    if disk or cd_disk or count_disk != count or cd_offset != start_dir or start_dir+cd_size != end:
        raise ValueError('Unsupported ZIP layout')
    central = bytearray(raw[start_dir:end])
    pos, found = 0, 0
    for _ in range(count):
        if central[pos:pos+4] != b'PK\x01\x02':
            raise ValueError('Central record signature mismatch')
        name_len, extra_len, comment_len = struct.unpack_from('<HHH',central,pos+28)
        old_offset = struct.unpack_from('<I',central,pos+42)[0]
        if old_offset == offset:
            struct.pack_into('<III',central,pos+16,crc,len(compressed),len(new_data))
            found += 1
        elif old_offset > offset:
            struct.pack_into('<I',central,pos+42,old_offset+delta)
        pos += 46+name_len+extra_len+comment_len
    if found != 1 or pos != len(central):
        raise ValueError('ZIP target/count mismatch')
    tail = bytearray(raw[end:])
    struct.pack_into('<I',tail,16,start_dir+delta)
    return raw[:offset]+bytes(local)+compressed+raw[data_end:start_dir]+bytes(central)+bytes(tail)


def prepare(package, patcher=patch_piece, change='Add native Alpha 0x102 USETRANSLUCENT=1 Alpha=0', allow_compatible_packed=False):
    if package.exists():
        raise ValueError('Package already exists')
    loose_raw, archive_raw = LOOSE.read_bytes(), ARCHIVE.read_bytes()
    output, before, after = patcher(loose_raw)
    with zipfile.ZipFile(ARCHIVE) as source:
        info = source.getinfo(ENTRY)
        encrypted = source.read(info)
        native = bytes((((b-175)&255)^85) for b in encrypted)
        if bytes((((b^85)+175)&255) for b in native) != encrypted:
            raise ValueError('Packed cipher roundtrip mismatch')
        packed_before = inspect(native)
        if native != loose_raw:
            if not allow_compatible_packed:
                raise ValueError('Packed/loose mismatch')
            packed_output, packed_before, packed_after = patcher(native)
            if packed_output != output or packed_after != after:
                raise ValueError('Packed/loose patch outputs differ')
        encoded_output = bytes((((b^85)+175)&255) for b in output)
        archive_output = replace_zip_entry(archive_raw,info,source.start_dir,encoded_output)
    paths = [('Refresh Ran 150', LOOSE, loose_raw, output), ('RAN REFRESH', ARCHIVE, archive_raw, archive_output)]
    rows = []
    for name, target, raw, changed in paths:
        backup = package/'Before'/name/target.name
        stage = package/'Ready'/name/target.name
        new_file(backup,raw)
        new_file(stage,changed)
        rows.append({'Target':str(target),'Backup':str(backup),'Stage':str(stage),
                     'BeforeSHA256':digest(raw),'AfterSHA256':digest(changed)})
    staged_archive = Path(rows[1]['Stage'])
    with zipfile.ZipFile(ARCHIVE) as original, zipfile.ZipFile(staged_archive) as staged:
        if original.namelist() != staged.namelist() or original.comment != staged.comment or staged.testzip() is not None:
            raise ValueError('ZIP order/comment/CRC mismatch')
        original_infos, staged_infos = original.infolist(), staged.infolist()
        for index, old in enumerate(original_infos):
            new = staged_infos[index]
            old_end = original_infos[index+1].header_offset if index+1 < len(original_infos) else original.start_dir
            new_end = staged_infos[index+1].header_offset if index+1 < len(staged_infos) else staged.start_dir
            if old.filename != ENTRY:
                if archive_raw[old.header_offset:old_end] != archive_output[new.header_offset:new_end]:
                    raise ValueError('Unrelated raw ZIP entry changed: '+old.filename)
            elif staged.read(new) != encoded_output:
                raise ValueError('Patched ZIP entry mismatch')
        decoded_after = bytes((((b-175)&255)^85) for b in staged.read(ENTRY))
        if decoded_after != output or inspect(decoded_after) != after:
            raise ValueError('Packed decoded output mismatch')
        untouched = len(original_infos)-1
    for row in rows:
        if digest(Path(row['Target']).read_bytes()) != row['BeforeSHA256']:
            raise ValueError('Live source changed during staging')
    report = {'Status':'staged-not-installed','Item':'905_332','Piece':ENTRY,
              'Change':change,
              'OriginalEffectPreserved':True,'UntouchedArchiveEntries':untouched,
              'ArchiveCRCTestPassed':True,'GameOrEditorRendered':False,
              'BeforePiece':before,'BeforePackedPiece':packed_before,'AfterPiece':after,'Files':rows}
    new_file(package/'report.json',json.dumps(report,indent=2).encode('utf-8'))
    print(json.dumps({'Package':str(package),'UntouchedArchiveEntries':untouched,
                      'OriginalEffectPreserved':True,'Status':report['Status']}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package',required=True,type=Path)
    args = parser.parse_args()
    prepare(args.package)

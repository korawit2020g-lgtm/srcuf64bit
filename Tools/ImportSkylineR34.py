"""Decode and install only the requested Ginza Skyline R34 and dependencies."""
import argparse
import io
import json
import math
import re
import shutil
import struct
import subprocess
import zipfile
from datetime import datetime, timezone, timedelta
from pathlib import Path

from DecodeGinzaMeshes import decode_mesh
from DecodeGinzaSkinobjectFolder import decode_asset, DECODE_TABLE as OUTER_DECODE
from DecodeGinzaTextures import decode_texture, load_pixels, sha256
from InspectAuraPiece import inspect
from InspectItemAssetLinks import table

SOURCE = Path(r'C:\RAN GINZA EP1')
DEST = Path(r'F:\Ran Refresh\Refresh Ran 150')
STEM = 'ajl_car_1999_nissan_skyline_r34_r3'


class Reader:
    def __init__(self, data, pos=136):
        self.data, self.pos = data, pos

    def take(self, size):
        if size < 0 or self.pos + size > len(self.data):
            raise ValueError('Read past EOF')
        result = self.data[self.pos:self.pos+size]
        self.pos += size
        return result

    def integer(self):
        return struct.unpack('<I', self.take(4))[0]

    def string(self):
        value = self.take(self.integer())
        if not value or value[-1] != 0:
            raise ValueError('Invalid serialized string')
        return value[:-1].decode('ascii')


def verify_vcf(raw):
    if struct.unpack_from('<I', raw, 132)[0] != 0x200:
        raise ValueError('Unsupported VCF version')
    r = Reader(raw[:136]+raw[136:].translate(table('ARRAY_CONTAINER_VAR1')))
    skeleton = r.string()
    pieces = []
    for _ in range(r.integer()):
        used = r.integer()
        if used not in (0, 1):
            raise ValueError('Invalid VCF piece flag')
        if used:
            pieces.append(r.string())
    animations = [r.string() for _ in range(r.integer())]
    bounds = struct.unpack('<9fI', r.take(40))
    if not all(math.isfinite(f) for f in bounds[:9]) or bounds[-1] not in (0, 1):
        raise ValueError('Invalid VCF bounds')
    for _ in range(2):
        r.string()
        r.take(36)
    if r.integer() != 0 or r.pos != len(raw):
        raise ValueError('VCF full layout mismatch')
    return {'Skeleton': skeleton, 'Pieces': pieces, 'Animations': animations}


def verify_bin(raw, skeleton):
    if raw[:128] != b'AnimContainer\0'+bytes(114) or struct.unpack_from('<I', raw, 128)[0] != 0x200:
        raise ValueError('Unexpected animation BIN format')
    data = raw[:132]+raw[132:].translate(table('ARRAY_BIN_VAR1'))
    r = Reader(data, 132)
    bones = []
    for _ in range(2):
        count = r.integer()
        if count > 4096:
            raise ValueError('Invalid animation count')
        for _ in range(count):
            if r.integer() != 0x103:
                raise ValueError('Unsupported animation record version')
            bone = r.string()
            if bone.encode('ascii') not in skeleton:
                raise ValueError('Animated bone absent from skeleton: '+bone)
            bones.append(bone)
            for size, garbage in ((20, True), (16, False), (36, False), (80, True), (16, False)):
                amount = r.integer()
                if amount > 100000:
                    raise ValueError('Invalid animation key count')
                r.take(amount*size)
                if garbage:
                    r.integer()
    if r.pos != len(raw) or not bones:
        raise ValueError('Animation record bounds mismatch')
    return {'Bones': bones, 'CompleteLayout': True}


def mesh_cipher():
    mapping = [None]*256
    for stem in ('s_angelwings_a', 'sohot_spd_kuromi'):
        plain = (SOURCE/'Data/Skin'/(stem+'.x')).read_bytes()
        cipher = (SOURCE/'Data/Skin'/(stem+'.mxf')).read_bytes()
        if len(plain) != len(cipher):
            raise ValueError('Known mesh pair length mismatch')
        for a, b in zip(plain, cipher):
            if mapping[a] not in (None, b):
                raise ValueError('Conflicting known mesh pair')
            mapping[a] = b
    if None in mapping or len(set(mapping)) != 256:
        raise ValueError('Mesh permutation incomplete')
    encode = bytes(mapping)
    return encode, bytes(encode.index(i) for i in range(256))


def archive_encoder(z, marker, suffix):
    sample = next(z.read(i) for i in z.infolist() if i.filename.lower().endswith(suffix))
    for xor, add in ((0, 0), (85, 175), (40, 228), (240, 185)):
        decoded = bytes((((b-add)&255)^xor) for b in sample[:128])
        if decoded == marker+bytes(128-len(marker)):
            return bytes((((b^xor)+add)&255) for b in range(256))
    raise ValueError('Unrecognized destination archive cipher')


def run(package):
    if package.exists():
        raise ValueError('Package already exists')
    ready = package/'Ready'
    items, source_hashes, checks = {}, {}, {}

    def source_bytes(path):
        raw = path.read_bytes()
        source_hashes[str(path)] = sha256(raw)
        return raw

    def add(relative, data, source, method):
        if relative in items:
            raise ValueError('Duplicate destination')
        items[relative] = {'Data': data, 'Source': str(source), 'Method': method}

    skin_archive = SOURCE/'Data/Skinobject/skinobject.rcc'
    source_bytes(skin_archive)
    with zipfile.ZipFile(skin_archive) as z:
        names = [i.filename for i in z.infolist() if i.filename.startswith(STEM) and i.filename.endswith(('.vps','.vcf'))]
        if len(names) != 7:
            raise ValueError('Expected VCF and six VPS files')
        for name in names:
            raw, method = decode_asset(z.read(name), Path(name).suffix)
            checks[name] = verify_vcf(raw) if name.endswith('.vcf') else inspect(raw)
            add('Data/Skinobject/'+name, raw, str(skin_archive)+'::'+name, method)
    vcf = checks[STEM+'.vcf']
    if set(vcf['Pieces']) != set(n for n in names if n.endswith('.vps')):
        raise ValueError('VCF piece closure mismatch')
    encode, decode = mesh_cipher()
    skeleton_data = None
    mesh_textures = set()
    for folder, prefix in (('Skeleton','b_'), ('Skin','s_')):
        path = SOURCE/'Data'/folder/(prefix+STEM+'.mxf')
        data, header = decode_mesh(source_bytes(path), encode, decode)
        if folder == 'Skeleton':
            skeleton_data = data
        mesh_textures.update(s.decode('ascii') for s in re.findall(rb'[A-Za-z0-9_]{4,}\.dds',data))
        add('Data/'+folder+'/'+prefix+STEM+'.x', data, path, 'Ginza-MXF-native-X-roundtrip')
    anim_archive = SOURCE/'Data/Animation/animation.rcc'
    source_bytes(anim_archive)
    with zipfile.ZipFile(anim_archive) as z:
        for action in ('idle','run','walk'):
            basename = 'a_'+STEM+'_'+action
            name = basename+'.cfg'
            encrypted = z.read(name)
            native = encrypted.translate(OUTER_DECODE)
            if native[:128] != b'SANIMCONINFO\0'+bytes(115):
                raise ValueError('Invalid native CFG header')
            version = struct.unpack_from('<I',native,128)[0]
            if version not in (0x107,0x200):
                raise ValueError('Unsupported CFG version')
            plain = native[:132]+native[132:].translate(table('ARRAY_CFG_VAR1')) if version>=0x200 else native
            if plain[132:260].split(b'\0')[0].decode('ascii') != basename+'.x' or plain[260:388].split(b'\0')[0].decode('ascii') != vcf['Skeleton']:
                raise ValueError('CFG animation/skeleton mismatch')
            add('Data/Animation/'+name, native, str(anim_archive)+'::'+name, 'Ginza-outer-decoded-native-CFG')
            path = SOURCE/'Data/Animation'/(basename+'.bin')
            raw = source_bytes(path)
            checks[path.name] = verify_bin(raw, skeleton_data)
            add('Data/Animation/'+path.name, raw, path, 'native-BIN-loader-layout-verified')
    texture_names = set()
    for path in sorted((SOURCE/'Textures/update').glob(STEM+'*.mtf')):
        dds, method = decode_texture(source_bytes(path), '.mtf')
        load_pixels(dds)
        texture_names.add(path.with_suffix('.dds').name)
        add('Textures/update/'+path.with_suffix('.dds').name, dds, path, method)
    if len(texture_names) != 10 or not mesh_textures.issubset(texture_names):
        raise ValueError('Vehicle mesh texture closure failed')
    lobby = DEST/'Textures/Effect/LobbyCube.dds'
    if not lobby.is_file():
        lobby_source = SOURCE/'Textures/effect/lobbycube.dds'
        data, method = decode_texture(source_bytes(lobby_source), '.dds')
        add('Textures/Effect/LobbyCube.dds',data,lobby_source,method)
    missing = []
    if not any(SOURCE.joinpath('Textures').rglob('ajl_car_transparent_color_base.*')) and not any(DEST.joinpath('Textures').rglob('ajl_car_transparent_color_base.*')):
        missing.append('ajl_car_transparent_color_base.dds (window VPS base texture; absent in source and target)')
    for relative,item in items.items():
        out = ready/relative
        out.parent.mkdir(parents=True,exist_ok=True)
        out.write_bytes(item['Data'])
    validators = [
        [str(Path(r'D:\srcuf\_Decoded\GinzaMeshValidation-20261012\ValidateXFiles.exe')), str(SOURCE/'d3dx9_43.dll')]+[str(ready/n) for n in items if n.endswith('.x')],
        [str(Path(r'D:\srcuf\_Decoded\RanCustomValidation-20261012\ValidateTextureFiles.exe')), str(DEST/'d3dx9_35.dll')]+[str(ready/n) for n in items if n.endswith('.dds')]]
    logs = []
    for command in validators:
        check = subprocess.run(command,capture_output=True,text=True)
        logs.append(check.stdout+check.stderr)
        if check.returncode:
            raise ValueError('Native DirectX validation failed: '+logs[-1])
    (package/'validation.txt').write_text('\n'.join(logs),encoding='utf-8')
    # Include scoped RCC additions so the game's packed loader can find VCF/VPS/CFG.
    for scope, suffix, marker in (('Skinobject','.vps',b'default\0'),('Animation','.cfg',b'SANIMCONINFO\0')):
        relative='Data/'+scope+'/'+scope.lower()+'.rcc'
        path=DEST/relative
        original=path.read_bytes()
        buffer=io.BytesIO(original)
        with zipfile.ZipFile(buffer,'a') as z:
            encoder=archive_encoder(z,marker,suffix)
            additions={Path(n).name:v['Data'].translate(encoder) for n,v in items.items() if n.startswith('Data/'+scope+'/') and n.endswith(('.vcf','.vps','.cfg'))}
            if any(name in z.namelist() for name in additions):
                raise ValueError('An existing packed vehicle would be replaced; inspect first')
            stamp=datetime.now(timezone(timedelta(hours=7))).timetuple()[:6]
            for name,data in additions.items():
                info=zipfile.ZipInfo(name,stamp)
                info.compress_type=zipfile.ZIP_DEFLATED
                z.writestr(info,data)
        changed=buffer.getvalue()
        with zipfile.ZipFile(io.BytesIO(original)) as old, zipfile.ZipFile(io.BytesIO(changed)) as new:
            if new.testzip() is not None:
                raise ValueError('RCC CRC validation failed')
            old_infos,new_infos=old.infolist(),new.infolist()
            for i,info in enumerate(old_infos):
                end=old_infos[i+1].header_offset if i+1<len(old_infos) else old.start_dir
                if original[info.header_offset:end] != changed[info.header_offset:end]:
                    raise ValueError('Existing RCC local record changed: '+info.filename)
            if new.namelist() != old.namelist()+list(additions):
                raise ValueError('RCC order mismatch')
            for name,data in additions.items():
                if new.read(name)!=data:
                    raise ValueError('RCC inserted data mismatch')
        add(relative,changed,path,'append-only-vehicle-entries; all-prior-local-records-byte-identical')
        (ready/relative).write_bytes(changed)
    rows=[]
    for relative,item in items.items():
        target=DEST/relative
        old=target.read_bytes() if target.is_file() else None
        action='keep-identical' if old==item['Data'] else 'replace' if old is not None else 'create'
        row={'Relative':relative,'Source':item['Source'],'Method':item['Method'],'BeforeSHA256':sha256(old) if old is not None else None,
             'AfterSHA256':sha256(item['Data']),'Action':action,'Backup':None,'Status':'staged'}
        if action=='replace':
            backup=package/'Before'/relative
            backup.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(target,backup)
            if sha256(backup.read_bytes())!=row['BeforeSHA256']:
                raise ValueError('Backup mismatch')
            row['Backup']=str(backup)
        rows.append(row)
    report={'SourceRoot':str(SOURCE),'DestinationRoot':str(DEST),'Files':rows,'Checks':checks,
            'MissingSourceDependency':missing,'GameOrEditorRendered':False,'Status':'staged'}
    report_path=package/'report.json'
    report_path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    for source,expected in source_hashes.items():
        if sha256(Path(source).read_bytes())!=expected:
            raise ValueError('Original source changed')
    for row in rows:
        target=DEST/row['Relative']
        current=sha256(target.read_bytes()) if target.is_file() else None
        if current!=row['BeforeSHA256']:
            raise ValueError('Destination changed during preparation: '+str(target))
    # Only explicit related paths are written. Backups precede all replacements.
    for row in rows:
        target=DEST/row['Relative']
        if row['Action']!='keep-identical':
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(ready/row['Relative'],target)
        if sha256(target.read_bytes())!=row['AfterSHA256']:
            raise ValueError('Installed file hash mismatch: '+str(target))
        row['Status']='verified'
        report_path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    report['Status']='installed-verified'
    report['SourceHashes']=source_hashes
    report_path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps({'Package':str(package),'Installed':len(rows),'Created':sum(r['Action']=='create' for r in rows),
                      'ReplacedWithBackup':sum(r['Action']=='replace' for r in rows),'MissingSourceDependency':missing},ensure_ascii=False))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package',type=Path,required=True)
    run(parser.parse_args().package)

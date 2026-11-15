"""Build per-item, self-contained asset sets from proved native references."""
import csv
import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import zipfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path, PureWindowsPath

sys.dont_write_bytecode = True
from ConvertInterAssetUpdate import Job, SOURCE, CONTAINERS, safe, sha
from InspectInterNativeAssets import inspect, convert_for_refresh

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / 'INTER-ItemAssets-RefreshTools-20261030-02'
AUDIT = ROOT / 'test-results/InterItemSets-20261030-01'
OUTPUT = ROOT / 'INTER-ItemSets-RefreshTools-20261030-01'
TOOLS = ROOT / 'test-results/InterAssetUpdate-20261030-01/NativeTools'
DLL = Path(r'D:\Global Ran\Global Ran 195\D3DX9_35.dll')
IMAGES = {'.dds', '.png', '.jpg', '.jpeg', '.tga', '.bmp'}
STABLE_ROOT_REASONS = {'changed-in-rcc', 'added-in-rcc', 'new-loose-update-20261030'}


def normal(value):
    return value.replace('\\', '/').lower()


def leaf(value):
    return PureWindowsPath(value).name


def native_x(path):
    result = subprocess.run([str(TOOLS/'InspectXAssetReferences.exe'), str(DLL), str(path)], capture_output=True, text=True, timeout=60)
    if result.returncode:
        raise ValueError('DirectX X read failed: '+result.stderr[:300]+result.stdout[:300])
    rows = [json.loads(line) for line in result.stdout.splitlines()]
    if len(rows) != 1 or rows[0]['status'] != 'PASS':
        raise ValueError('Native X did not validate one file')
    return rows[0]


class Catalog:
    def __init__(self):
        self.report = json.loads((PACKAGE/'Conversion.json').read_text(encoding='utf-8'))
        self.old = {normal(r['originalRelativePath']): r for r in self.report['files']}
        self.decoder = Job()
        self.decoder.index()
        for folder in ('Data/Object', 'Sounds'):
            for path in (SOURCE/folder).rglob('*'):
                if path.is_file():
                    rel = path.relative_to(SOURCE).as_posix()
                    self.decoder.loose[normal(rel)] = path
                    if rel not in self.decoder.byname[path.name.lower()]:
                        self.decoder.byname[path.name.lower()].append(rel)
        self.nodes = {}
        self.x_rows = {}
        for line in (PACKAGE/'Validation/NativeX.jsonl').read_text(encoding='utf-8').splitlines():
            row = json.loads(line)
            path = Path(row['path'])
            parts = list(path.parts)
            at = next((i for i, p in enumerate(parts) if p in ('Data', 'Textures')), None)
            if at is not None:
                self.x_rows[normal('/'.join(parts[at:]))] = row
        self.cache = AUDIT/'AdditionalAssets'
        self.cache.mkdir(exist_ok=True)
        self.extra_sources = {}
        self.semantic_resolutions = []

    def canonical(self, relative):
        relative = relative.replace('\\', '/')
        if Path(relative).suffix.lower() == '.mxf':
            return str(Path(relative).with_suffix('.x')).replace('\\', '/')
        return relative

    def choices(self, kind, reference):
        name = reference.replace('\\', '/')
        basename = leaf(reference)
        if kind == 'animation':
            name = str(Path(name).with_suffix('.cfg')).replace('\\', '/')
            basename = leaf(name)
        prefix = {'skeleton': 'Data/Skeleton', 'skin': 'Data/skin', 'piece': 'Data/Skinobject',
                  'bone-data': 'Data/Skinobject', 'mask-piece': 'Data/Skinobject',
                  'hair-piece': 'Data/Skinobject', 'cape-piece': 'Data/Skinobject', 'waist-piece': 'Data/Skinobject',
                  'effect': 'Data/Effect', 'texture': 'Textures', 'animation': 'Data/Animation',
                  'animation-data': 'Data/Animation', 'object': 'Data/Object', 'sound': 'Sounds'}.get(kind)
        if kind == 'item-asset':
            suffix = Path(name).suffix.lower()
            prefix = 'Data/Skinobject' if suffix in CONTAINERS else 'Textures' if suffix in IMAGES else 'Data/Object' if suffix == '.x' else None
        exact = ([prefix+'/'+name] if prefix else [])+[name]
        choices = []
        for path in exact:
            key = normal(path)
            if key in self.old:
                return [self.old[key]['originalRelativePath']]
            if key in self.decoder.archive_data:
                return [self.decoder.archive_data[key][0]]
            if key in self.decoder.loose:
                return [self.decoder.loose[key].relative_to(SOURCE).as_posix()]
        choices.extend(self.decoder.byname.get(basename.lower(), []))
        if not choices and Path(name).suffix.lower() in ('.x', '.mxf'):
            alt = str(Path(name).with_suffix('.mxf' if Path(name).suffix.lower() == '.x' else '.x'))
            choices.extend(self.decoder.byname.get(leaf(alt).lower(), []))
        if not choices and (kind == 'texture' or Path(name).suffix.lower() in IMAGES):
            stem = Path(basename).stem.lower()
            choices = [p for group in self.decoder.byname.values() for p in group
                       if normal(p).startswith('textures/') and Path(p).stem.lower() == stem and Path(p).suffix.lower() in IMAGES]
        if prefix:
            preferred = [p for p in choices if normal(p).startswith(normal(prefix)+'/')]
            if preferred:
                choices = preferred
        return sorted(set(choices), key=normal)

    def payload(self, relative):
        key = normal(self.canonical(relative))
        if key in self.old:
            record = self.old[key]
            path = PACKAGE / record['path']
            if sha(path.read_bytes()) != record['outputSHA256']:
                raise ValueError('Converted input changed: '+str(path))
            return record['originalRelativePath'], path, record['outputSHA256'], record['source'], []
        name = relative.replace('\\', '/')
        if normal(name) not in self.decoder.loose and normal(name) not in self.decoder.archive_data and Path(name).suffix.lower() == '.x':
            alternative = str(Path(name).with_suffix('.mxf')).replace('\\', '/')
            if normal(alternative) in self.decoder.loose:
                name = alternative
        data, origin, digest, wrapped = self.decoder.read(name)
        output_name = self.canonical(name)
        if Path(name).suffix.lower() in ('.mxf', '.x') and not data.startswith(b'xof '):
            raise ValueError('Additional model has an unsupported nested cipher: '+name)
        if Path(name).suffix.lower() == '.mtf':
            raise ValueError('Additional MTF requires its own verified conversion: '+name)
        changed, mappings = convert_for_refresh(data, Path(name).suffix)
        data = changed
        path = self.cache / safe(output_name)
        path.parent.mkdir(parents=True, exist_ok=True)
        if path.exists():
            if path.read_bytes() != data:
                raise ValueError('Additional asset cache collision')
        else:
            with path.open('xb') as stream:
                stream.write(data)
        self.extra_sources[origin] = digest
        return output_name, path, sha(data), origin, mappings

    def link(self, node, kind, reference, evidence):
        candidates = self.choices(kind, reference)
        if not candidates:
            node['issues'].append({'kind': 'missing-reference', 'type': kind, 'reference': reference, 'evidence': evidence})
            return
        if reference.lower() == 'black.dds' and evidence == 'DxEffCharNeon::InitDeviceObjects hardcoded dependency':
            # Narrow exception: both original DDS files are proved solid
            # opaque black at every pixel, with one mip. The Neon fallback
            # samples colour and never reads dimensions. Do not extend this
            # rule to arbitrary duplicate textures or other references.
            from PIL import Image
            import struct
            proof = []
            for candidate in candidates:
                rel, path, digest, origin, mappings = self.payload(candidate)
                raw = path.read_bytes()
                if raw[:4] != b'DDS ' or struct.unpack_from('<I', raw, 28)[0] > 1:
                    raise ValueError('Neon black texture proof changed')
                with Image.open(path) as image:
                    image.load()
                    rgba = image.convert('RGBA')
                    if any(extrema != (value, value) for extrema, value in zip(rgba.getextrema(), (0, 0, 0, 255))):
                        raise ValueError('Neon black texture colour changed')
                    proof.append({'path': rel, 'sha256': digest, 'dimensions': list(rgba.size), 'rgba': [0,0,0,255], 'mips': 1})
            canonical = [c for c in candidates if normal(c) == 'textures/effect/black.dds']
            if len(canonical) == 1:
                self.semantic_resolutions.append({'parent': node['path'], 'reference': reference,
                                                   'evidence': evidence, 'chosen': canonical[0],
                                                   'comparison': 'solid-opaque-black-sampling-equivalence', 'candidates': proof})
                candidates = canonical
        available = []
        for candidate in candidates:
            try:
                rel, path, digest, origin, mappings = self.payload(candidate)
                available.append((rel, path, digest, origin, mappings))
            except ValueError as error:
                node['issues'].append({'kind': 'reference-conversion', 'reference': reference, 'detail': str(error)})
        if not available:
            return
        hashes = {entry[2] for entry in available}
        if len(hashes) > 1:
            node['issues'].append({'kind': 'ambiguous-reference', 'type': kind, 'reference': reference,
                                   'candidates': [entry[0] for entry in available]})
            # No guessed colour/model. These alternatives stay in the source;
            # an uncertain set contains only its proved assets and issue list.
            return
        rel, _, _, _, _ = available[0]
        node['references'].append({'kind': kind, 'reference': reference, 'resolved': rel, 'evidence': evidence})
        child = self.node(rel, kind)
        node['children'].add(child['key'])

    def node(self, relative, usage='asset'):
        canonical = self.canonical(relative)
        physical_key = normal(canonical)
        key = physical_key + ('::skeleton' if Path(canonical).suffix.lower() == '.x' and usage == 'skeleton' else '')
        if key in self.nodes:
            return self.nodes[key]
        rel, path, digest, origin, mappings = self.payload(relative)
        node = {'key': key, 'usage': usage, 'path': rel, 'file': str(path), 'sha256': digest, 'bytes': path.stat().st_size,
                'source': origin, 'references': [], 'issues': [], 'children': set(), 'formatMappings': mappings}
        self.nodes[key] = node
        suffix = path.suffix.lower()
        data = path.read_bytes()
        if suffix in CONTAINERS:
            try:
                metadata = inspect(data, suffix)
                node['metadataValidation'] = metadata['validation']
                for ref in metadata['references']:
                    self.link(node, ref['kind'], ref['path'], 'native-metadata-field')
                from InspectInterSetEffects import inspect_char_effects
                effects = inspect_char_effects(data, metadata)
                node['issues'].extend(effects.get('issues', []))
                for ref in effects['references']:
                    self.link(node, ref['kind'], ref['path'], ref.get('evidence', 'native-char-effect-field'))
            except ValueError as error:
                node['issues'].append({'kind': 'metadata', 'detail': str(error)})
        elif suffix == '.x':
            try:
                result = self.x_rows.get(physical_key) or native_x(path)
                self.x_rows[physical_key] = result
                node['nativeValidation'] = 'D3DX9_35-X-data-tree'
                if usage != 'skeleton':
                    for texture in result['textures']:
                        self.link(node, 'texture', texture, 'native-X-TextureFilename')
                else:
                    node['skeletonPolicy'] = 'DxSkeleton::LoadFile/LoadBoneTrans consume only Frame and FrameTransformMatrix; mesh materials are not loaded.'
            except ValueError as error:
                node['issues'].append({'kind': 'native-x', 'detail': str(error)})
        elif suffix == '.cfg':
            if not data.startswith(b'SANIMCONINFO\0'):
                node['issues'].append({'kind': 'animation-cfg-header', 'detail': 'unsupported source header'})
            else:
                self.link(node, 'animation-data', path.with_suffix('.bin').name, 'native-animation-basename')
        elif suffix == '.bin':
            if not data.startswith(b'AnimContainer\0'):
                node['issues'].append({'kind': 'animation-bin-header', 'detail': 'unsupported source header'})
        elif suffix == '.egp':
            from InspectInterSetEffects import inspect_egp
            try:
                effect = inspect_egp(data)
                node['issues'].extend(effect.get('issues', []))
                for ref in effect['references']:
                    self.link(node, ref['kind'], ref['path'], ref.get('evidence', 'native-EGP-property-field'))
            except ValueError as error:
                node['issues'].append({'kind': 'effect', 'detail': str(error)})
        return node

    def item_set(self, items):
        # This is a wearable-model asset export. Shared inventory atlases and
        # the generic ground-drop model belong to the existing base client;
        # pulling that entire mesh would also drag in unrelated sword/staff
        # materials. Retain those table references as metadata only.
        refs = sorted({a['path'] for item in items for a in item['assetRefs']
                       if Path(a['path']).suffix.lower() in CONTAINERS}, key=str.lower)
        base_refs = sorted({a['path'] for item in items for a in item['assetRefs']
                            if Path(a['path']).suffix.lower() not in CONTAINERS}, key=str.lower)
        temporary = {'path': '<item-table>', 'references': [], 'issues': [], 'children': set()}
        for reference in refs:
            self.link(temporary, 'item-asset', reference, 'native-item-basic-length-prefixed-string')
        roots = set(temporary['children'])
        closure = set()
        pending = list(roots)
        while pending:
            key = pending.pop()
            if key in closure:
                continue
            closure.add(key)
            pending.extend(self.nodes[key]['children'])
        issues = [{'parent': '<item-table>', **issue} for issue in temporary['issues']]
        for key in sorted(closure):
            issues.extend({'parent': self.nodes[key]['path'], **issue} for issue in self.nodes[key]['issues'])
        return {'items': items, 'roots': sorted(roots), 'closure': sorted(closure), 'issues': issues, 'baseClientReferences': base_refs,
                'status': 'NeedsReview' if issues else 'Ready',
                'bytes': sum(n['bytes'] for n in {normal(self.nodes[key]['path']): self.nodes[key] for key in closure}.values())}


def title(items):
    names = list(dict.fromkeys(item['name'] for item in items))
    common = os.path.commonprefix(names).rstrip(' ([{_-/')
    candidate = common if len(common) >= 5 else names[0]
    if candidate.count('(') > candidate.count(')') and any(name.startswith(candidate+')') for name in names):
        candidate += ')'
    stack = []
    for position, char in enumerate(candidate):
        if char in '([{':
            stack.append(position)
        elif char in ')]}' and stack:
            stack.pop()
    if stack:
        candidate = candidate[:stack[0]].rstrip()
    candidate = re.sub(r'[<>:"/\\|?*\x00-\x1f]', '_', candidate).strip(' .')
    return candidate[:65].rstrip(' .') or items[0]['nameKey']


def main():
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--plan-only', action='store_true')
    args = parser.parse_args()
    rows = json.loads((AUDIT/'linked-items.json').read_text(encoding='utf-8'))
    groups = defaultdict(list)
    for item in rows:
        primary = tuple(sorted({normal(a['path']) for a in item['assetRefs'] if Path(a['path']).suffix.lower() in CONTAINERS}))
        groups[primary].append(item)
    catalog = Catalog()
    sets = []
    for index, items in enumerate(sorted(groups.values(), key=lambda g: min((i['main'], i['sub']) for i in g)), 1):
        bundle = catalog.item_set(items)
        bundle['number'] = index
        bundle['title'] = title(items)
        bundle['directory'] = bundle['status']+'/'+f'{index:03d}.'+bundle['title']
        sets.append(bundle)
        if index % 20 == 0:
            print('PLANNED_SETS', index, 'UNIQUE_ASSETS', len(catalog.nodes), flush=True)
    # Images added from the original client were never in the prior native
    # validation set. Validate their actual bytes before final classification.
    image_nodes = [n for key, n in catalog.nodes.items() if Path(n['path']).suffix.lower() in IMAGES]
    image_lines = []
    for offset in range(0, len(image_nodes), 35):
        batch = image_nodes[offset:offset+35]
        result = subprocess.run([str(TOOLS/'ValidateTextureFiles.exe'), str(DLL), *(n['file'] for n in batch)],
                                capture_output=True, text=True, timeout=60)
        lines = result.stdout.splitlines()+result.stderr.splitlines()
        image_lines.extend(lines)
        if result.returncode or len(lines) != len(batch) or any(not line.startswith('PASS\t') for line in lines):
            raise ValueError('Set texture native validation failed: '+'\n'.join(lines))
    (AUDIT/'SetNativeTextures.txt').write_text('\n'.join(image_lines)+'\n', encoding='utf-8')
    # Every file in every set must be reachable from that item's own roots.
    for bundle in sets:
        pending, reached = list(bundle['roots']), set()
        while pending:
            key = pending.pop()
            if key in reached:
                continue
            reached.add(key)
            pending.extend(catalog.nodes[key]['children'])
        if reached != set(bundle['closure']):
            raise ValueError('Unrelated asset entered an item set')
    asset_rows = [{**node, 'children': sorted(node['children'])} for node in catalog.nodes.values()]
    index_audit = json.loads((AUDIT/'index-audit.json').read_text(encoding='utf-8'))
    fingerprints = dict(catalog.decoder.sources)
    fingerprints.update({p: digest for p, digest in index_audit['sourceHashes'].items() if '::' not in p})
    def check_input(item):
        relative, digest = item
        if sha((SOURCE/relative).read_bytes()) != digest:
            raise ValueError('Source changed during set planning: '+relative)
    with ThreadPoolExecutor(max_workers=16) as pool:
        list(pool.map(check_input, fingerprints.items()))
    source_roots = [r for r in catalog.report['files'] if Path(r['originalRelativePath']).suffix.lower() in CONTAINERS
                    and r['reason'] in STABLE_ROOT_REASONS]
    used_paths = {normal(catalog.nodes[key]['path']) for bundle in sets for key in bundle['closure']}
    unlinked = [{'path': r['originalRelativePath'], 'originalPackageFile': str(PACKAGE/r['path']),
                 'reason': 'No proved link to a registered item in the supplied item table'}
                for r in source_roots if normal(r['originalRelativePath']) not in used_paths]
    plan = {'sourcePackage': str(PACKAGE), 'itemIDs': len(rows), 'sets': sets, 'assets': asset_rows,
            'statusCounts': dict(Counter(s['status'] for s in sets)),
            'uniqueAssets': len(asset_rows), 'totalDuplicatedBytes': sum(s['bytes'] for s in sets),
            'newSourceAssetFingerprints': catalog.extra_sources,
            'nativeImagesPassed': len(image_nodes), 'nativeXPassed': len(catalog.x_rows),
            'semanticTextureResolutions': catalog.semantic_resolutions,
            'updatedPrimaryAssets': len(source_roots), 'unlinkedPrimaryAssets': unlinked,
            'sourceFingerprintsVerified': fingerprints,
            'sourceModified': False, 'guiEditorRendered': False}
    (AUDIT/'SetPlan.json').write_text(json.dumps(plan, ensure_ascii=False, indent=2), encoding='utf-8')
    print('SET_PLAN', len(sets), 'STATUS', plan['statusCounts'], 'BYTES', plan['totalDuplicatedBytes'], flush=True)
    if args.plan_only:
        return
    if OUTPUT.exists() or OUTPUT.with_suffix('.zip').exists():
        raise ValueError('Per-item output already exists')
    if shutil.disk_usage(ROOT).free < plan['totalDuplicatedBytes'] * 2 + 1024**3:
        raise ValueError('Insufficient free space for independent copies plus archive')
    OUTPUT.mkdir()
    now = datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=7))).replace(microsecond=0)
    stamp = now.timestamp()
    index_rows = []
    nodes = {n['key']: n for n in asset_rows}
    for bundle in sets:
        folder = OUTPUT / bundle['directory']
        folder.mkdir(parents=True)
        manifest_rows = []
        written_paths = set()
        for key in bundle['closure']:
            node = nodes[key]
            if normal(node['path']) in written_paths:
                continue
            written_paths.add(normal(node['path']))
            target = folder / safe(node['path'])
            target.parent.mkdir(parents=True, exist_ok=True)
            with Path(node['file']).open('rb') as source_stream, target.open('xb') as destination_stream:
                shutil.copyfileobj(source_stream, destination_stream)
            if sha(target.read_bytes()) != node['sha256']:
                raise ValueError('Per-item copy hash mismatch')
            os.utime(target, (stamp, stamp))
            manifest_rows.append({'path': node['path'], 'bytes': node['bytes'], 'sha256': node['sha256'], 'source': node['source']})
        local = {'name': bundle['title'], 'number': bundle['number'], 'status': bundle['status'],
                 'items': [{'main': item['main'], 'sub': item['sub'], 'name': item['name'], 'nameKey': item['nameKey']} for item in bundle['items']],
                 'rootAssets': [nodes[key]['path'] for key in bundle['roots']], 'issues': bundle['issues'],
                 'baseClientReferences': bundle['baseClientReferences'], 'files': manifest_rows, 'rendered': False}
        (folder/'Item.json').write_text(json.dumps(local, ensure_ascii=False, indent=2), encoding='utf-8')
        with (folder/'Files.csv').open('w', encoding='utf-8-sig', newline='') as stream:
            writer = csv.DictWriter(stream, fieldnames=['path', 'bytes', 'sha256', 'source'])
            writer.writeheader();writer.writerows(manifest_rows)
        variants = '\n'.join(f"- {i['main']}/{i['sub']}: {i['name']}" for i in bundle['items'])
        instructions = (f"{bundle['number']:03d}. {bundle['title']}\nสถานะ: {bundle['status']}\n\nไอเท็มที่ใช้โมเดลชุดนี้\n{variants}\n\n"
                        f"มีไฟล์ asset {len(manifest_rows)} ไฟล์ ตามการอ้างอิงของไอเท็มนี้\n"
                        'Data/Textures/Sounds คงโครงสร้างเดิมสำหรับ client สำเนาที่ใช้เปิดเครื่องมือ\n'
                        'ไฟล์ร่วมที่ไอเท็มต้องใช้ถูกคัดลอกมารวมในชุดนี้แล้ว\n'
                        'ขอบเขตคือโมเดลสวมใส่/ยานพาหนะและ texture/effect/animation ที่อ้างถึง ใช้ไอคอนและโมเดลของตกพื้นจาก client ฐานเดิม\n'
                        'ไม่ได้แก้ item.isf หรือฐานข้อมูล และยังไม่ได้ทดสอบเรนเดอร์ GUI ทุกไอเท็ม\n')
        if bundle['issues']:
            instructions += '\nชุดนี้ยังไม่ครบหรือมีปัญหา ดู issues ใน Item.json ก่อนใช้\n'
        (folder/'README-TH.txt').write_text(instructions, encoding='utf-8-sig')
        for item in bundle['items']:
            index_rows.append({'ลำดับ': bundle['number'], 'ชื่อชุด': bundle['title'], 'ชื่อไอเท็ม': item['name'],
                               'รหัสไอเท็ม': f"{item['main']}/{item['sub']}", 'สถานะ': bundle['status'],
                               'จำนวนไฟล์': len(manifest_rows), 'โฟลเดอร์': bundle['directory']})
    with (OUTPUT/'รายการไอเท็ม.csv').open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(index_rows[0]))
        writer.writeheader();writer.writerows(index_rows)
    with (OUTPUT/'รายการยังไม่พบชื่อไอเท็ม.csv').open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=['path', 'originalPackageFile', 'reason'])
        writer.writeheader();writer.writerows(unlinked)
    (OUTPUT/'Sets.json').write_text(json.dumps({'createdAtBangkok': now.isoformat(), **plan}, ensure_ascii=False, indent=2), encoding='utf-8')
    summary = (f'แยกไฟล์ตามไอเท็มจริงจากชุดอัปเดต INTER — {now:%d/%m/%Y %H:%M} ประเทศไทย\n\n'
               f'{len(sets)} ชุดโมเดล ครอบคลุมไอเท็ม {len(rows)} รหัส\n'
               f"Ready {plan['statusCounts'].get('Ready',0)} ชุด / NeedsReview {plan['statusCounts'].get('NeedsReview',0)} ชุด\n\n"
               'แต่ละโฟลเดอร์มีเฉพาะ asset ที่ตามการอ้างอิงจากไอเท็มในชุดนั้น พร้อม Files.csv/Item.json\n'
               'ไอเท็มหลายรหัสที่ใช้โมเดลเดียวกัน รวมในโฟลเดอร์เดียวและแสดงชื่อ/รหัสทั้งหมด\n'
               'ไฟล์ชาย/หญิงและไฟล์ร่วมที่จำเป็นถูกรวมในชุด ไม่ต้องหาโฟลเดอร์ Shared เพิ่ม\n'
               'ใช้ Data/Textures/Sounds ตามโครงสร้างเดิมใน client สำเนาสำหรับเครื่องมือ\n'
               'Ready หมายถึงตรวจโครงสร้าง/ไฟล์อ้างอิงที่รองรับ ไม่ใช่ผ่านเรนเดอร์ Editor/เกมจริงครบ\n'
               f'โมเดลหลักอัปเดตที่ยังเชื่อมเข้าชุดไอเท็มไม่ได้ {len(unlinked)} รายการ อยู่ในรายการยังไม่พบชื่อไอเท็ม.csv และแพ็กต้นฉบับ02\n'
               'ไม่มีการแก้ client ต้นทาง/ตารางไอเท็ม/ฐานข้อมูล/EXE\n')
    (OUTPUT/'README-TH.txt').write_text(summary, encoding='utf-8-sig')
    archive = OUTPUT.with_suffix('.zip')
    with zipfile.ZipFile(archive, 'x', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for path in sorted(OUTPUT.rglob('*')):
            if path.is_file():
                z.write(path, path.relative_to(OUTPUT).as_posix())
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:
            raise ValueError('Set archive CRC failed')
    verification = {'archive': str(archive), 'bytes': archive.stat().st_size, 'sha256': sha(archive.read_bytes()),
                    'sets': len(sets), 'itemIDs': len(rows), 'statusCounts': plan['statusCounts'],
                    'sourceFingerprintsVerified': len(fingerprints),
                    'allCopiedPayloadHashesMatch': True, 'allSetPayloadsReachableFromTheirOwnRoots': True,
                    'zipCRC': 'PASS', 'rendered': False}
    (ROOT/(OUTPUT.name+'-Verification.json')).write_text(json.dumps(verification, indent=2), encoding='utf-8')
    print('PACKAGE_COMPLETE', json.dumps(verification), flush=True)


if __name__ == '__main__':
    main()

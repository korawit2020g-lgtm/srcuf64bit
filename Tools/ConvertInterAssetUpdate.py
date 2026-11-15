"""Stage updated INTER model/image assets for Refresh, never modify originals."""
import argparse
import csv
import datetime
import hashlib
import io
import json
import re
import struct
import subprocess
import sys
import zipfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path, PurePosixPath

sys.dont_write_bytecode = True
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms
from InspectInterNativeAssets import inspect

ROOT = Path(__file__).resolve().parents[1]
SOURCE = Path(r'F:\RanOnline_INTEReSports')
OUTPUT = ROOT / 'INTER-ItemAssets-RefreshTools-20261030-01'
RESULTS = ROOT / 'test-results/InterAssetUpdate-20261030-01'
EXTENSIONS = {'.cpp', '.cps', '.aps', '.abl', '.abf', '.chf', '.vcf', '.vps', '.x', '.mxf',
              '.bin', '.cfg', '.egp', '.effskin', '.effskin_a', '.dds', '.png', '.jpg', '.jpeg', '.bmp', '.tga', '.mtf'}
CONTAINERS = {'.cpp', '.cps', '.aps', '.abl', '.abf', '.chf', '.vcf', '.vps'}
FOLDERS = ['Data/Skinobject', 'Data/Piece', 'Data/Skeleton', 'Data/skin', 'Data/Animation',
           'Data/Effect', 'Textures']
ARCHIVES = ['Data/Skinobject/skinobject.rcc', 'Data/Animation/animation.rcc',
            'Data/Effect/effect.rcc', 'Data/Effect/Char/effectchar.rcc']


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


def safe(name):
    name = name.replace('\\', '/')
    p = PurePosixPath(name)
    if p.is_absolute() or not p.parts or any(c in ('', '.', '..') for c in p.parts) or ':' in name:
        raise ValueError('Invalid archive/reference path')
    return Path(*p.parts)


class Job:
    def __init__(self):
        self.image = (SOURCE / 'MiniA.exe').read_bytes()
        self.sources = {'MiniA.exe': sha(self.image)}
        self.records, self.archive_data, self.loose = {}, {}, {}
        self.refs, self.issues, self.inspections, self.aliases = [], [], {}, []
        self.byname = defaultdict(list)
        self.wrapper_count = 0
        with zipfile.ZipFile(SOURCE / ARCHIVES[0]) as z:
            probe = next(z.read(i) for i in z.infolist() if Path(i.filename).suffix.lower() == '.aps')
        matches, start = [], 0
        while True:
            at = self.image.find(b'RXF2', start)
            if at < 0:
                break
            start = at+4
            key = self.image[at+4:at+36]
            if len(key) == 32 and Cipher(algorithms.ChaCha20(key, bytes(4)+probe[16:28]), mode=None).encryptor().update(bytes(64))[:4] == probe[28:32]:
                matches.append(key)
        if len(matches) != 1:
            raise ValueError('Source client wrapper profile is not uniquely authenticated')
        self.key = matches[0]

    def unwrap(self, raw):
        if raw[:4] != b'RXF2':
            return raw, False
        if len(raw) < 32 or struct.unpack_from('<H', raw, 4)[0] != 2 or raw[6] != 0 or raw[7] not in (0, 1) or struct.unpack_from('<I', raw, 8)[0] != len(raw)-32:
            raise ValueError('Unexpected RXF2 profile')
        nonce = raw[16:28]
        if Cipher(algorithms.ChaCha20(self.key, bytes(4)+nonce), mode=None).encryptor().update(bytes(64))[:4] != raw[28:32]:
            raise ValueError('Wrapper profile confirmation failed')
        plain = Cipher(algorithms.ChaCha20(self.key, struct.pack('<I', 1)+nonce), mode=None).decryptor().update(raw[32:])
        digest = hashlib.sha256(self.key+plain).digest()
        if digest[:12] != nonce or digest[12:16] != raw[12:16]:
            raise ValueError('Wrapper content authentication failed')
        self.wrapper_count += 1
        return plain, True

    def index(self):
        for folder in FOLDERS:
            for path in (SOURCE / folder).rglob('*'):
                if path.is_file() and path.suffix.lower() in EXTENSIONS:
                    rel = path.relative_to(SOURCE).as_posix()
                    self.loose[rel.lower()] = path
                    self.byname[path.name.lower()].append(rel)
        for name in ARCHIVES:
            path = SOURCE / name
            archive_bytes = path.read_bytes()
            self.sources[name] = sha(archive_bytes)
            with zipfile.ZipFile(io.BytesIO(archive_bytes)) as z:
                seen = set()
                for i in z.infolist():
                    if i.is_dir() or Path(i.filename).suffix.lower() not in EXTENSIONS:
                        continue
                    rel = (Path(name).parent / safe(i.filename)).as_posix()
                    key = rel.lower()
                    if key in seen:
                        raise ValueError('Case-insensitive duplicate archive asset')
                    seen.add(key)
                    raw = z.read(i)
                    plain, wrapped = self.unwrap(raw)
                    self.archive_data[key] = (rel, plain, name+'::'+i.filename, sha(raw), wrapped)
                    if rel not in self.byname[Path(rel).name.lower()]:
                        self.byname[Path(rel).name.lower()].append(rel)
            print('INDEXED', name, len(seen), flush=True)

    def compare(self, entry):
        key, (rel, plain, source, digest, wrapped) = entry
        old = self.loose.get(key)
        if old is None:
            return rel, 'added-in-rcc'
        if old.stat().st_size != len(plain):
            return rel, 'changed-in-rcc'
        return (rel, 'changed-in-rcc') if old.read_bytes() != plain else None

    def read(self, rel):
        key = rel.lower()
        if key in self.archive_data:
            name, plain, source, digest, wrapped = self.archive_data[key]
            return plain, source, digest, wrapped
        path = self.loose[key]
        raw = path.read_bytes()
        plain, wrapped = self.unwrap(raw)
        self.sources[path.relative_to(SOURCE).as_posix()] = sha(raw)
        return plain, str(path), sha(raw), wrapped

    def add(self, relative, reason):
        rel = safe(relative).as_posix()
        suffix = Path(rel).suffix.lower()
        destination = str(Path(rel).with_suffix('.x')).replace('\\', '/') if suffix == '.mxf' else rel
        if destination.lower() in self.records:
            return
        plain, origin, digest, wrapped = self.read(rel)
        if suffix == '.mxf' and not plain.startswith(b'xof '):
            raise ValueError('Unsupported old mesh dependency '+rel)
        if suffix == '.mtf':
            raise ValueError('MTF dependency needs explicit verified conversion '+rel)
        path = OUTPUT / destination
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open('xb') as f:
            f.write(plain)
        row = {'path': destination, 'source': origin, 'sourceSHA256': digest,
               'outputSHA256': sha(plain), 'bytes': len(plain), 'reason': reason,
               'method': 'authenticated-RXF2-removed-native-payload-preserved' if wrapped else 'native-bytes-preserved'}
        self.records[destination.lower()] = row
        if suffix == '.mxf':
            self.aliases.append({'source': rel, 'output': destination, 'kind': 'mesh-extension'})
        if suffix in CONTAINERS:
            try:
                metadata = inspect(plain, suffix)
                self.inspections[destination] = metadata
                for ref in metadata['references']:
                    self.refs.append((destination, ref['kind'], ref['path']))
                for ref in metadata.get('suggestedReferences', []):
                    self.refs.append((destination, 'suggested', ref['path']))
            except ValueError as error:
                self.issues.append({'path': destination, 'kind': 'metadata', 'detail': str(error)})
        elif suffix == '.cfg' and plain.startswith(b'SANIMCONINFO\0'):
            self.inspections[destination] = {'validation': 'native-animation-info-header-preserved', 'version': struct.unpack_from('<I', plain, 128)[0]}
            self.refs.append((destination, 'animation-data', Path(destination).with_suffix('.bin').name))
        elif suffix == '.bin':
            if not plain.startswith(b'AnimContainer\0'):
                self.issues.append({'path': destination, 'kind': 'animation-header', 'detail': repr(plain[:16])})
        elif suffix in ('.egp', '.effskin', '.effskin_a'):
            self.inspections[destination] = {'validation': 'native-payload-preserved-effect-semantics-not-rendered'}

    def resolve(self, parent, kind, name):
        if not name:
            return None
        name = name.replace('\\', '/')
        if kind == 'animation' and name.lower().endswith('.x'):
            name = str(Path(name).with_suffix('.cfg')).replace('\\', '/')
        prefixes = {'skeleton': 'Data/Skeleton', 'skin': 'Data/skin', 'texture': 'Textures',
                    'animation': 'Data/Animation', 'animation-data': 'Data/Animation',
                    'effect': 'Data/Effect', 'piece': 'Data/Skinobject', 'attachment': 'Data/Skinobject'}
        prefix = prefixes.get(kind)
        checks = [name, str(Path(parent).parent / name).replace('\\', '/')]
        if prefix:
            checks.insert(0, prefix+'/'+name)
        for check in checks:
            if check.lower() in self.archive_data:
                return self.archive_data[check.lower()][0]
            if check.lower() in self.loose:
                return self.loose[check.lower()].relative_to(SOURCE).as_posix()
            if kind == 'skin' and Path(check).suffix.lower() == '.x':
                alt = str(Path(check).with_suffix('.mxf')).replace('\\', '/')
                if alt.lower() in self.loose:
                    return self.loose[alt.lower()].relative_to(SOURCE).as_posix()
        candidates = list(self.byname.get(Path(name).name.lower(), []))
        if prefix:
            preferred = [p for p in candidates if p.lower().startswith(prefix.lower()+'/')]
            candidates = preferred or candidates
        if len(candidates) == 1:
            return candidates[0]
        if not candidates and Path(name).suffix.lower() == '.x' and kind == 'skin':
            return self.resolve(parent, kind, str(Path(name).with_suffix('.mxf')))
        return None

    def dependencies(self):
        handled = set()
        outcomes = []
        cursor = 0
        while cursor < len(self.refs):
            parent, kind, name = self.refs[cursor]
            cursor += 1
            signature = (parent.lower(), kind, name.lower())
            if signature in handled:
                continue
            handled.add(signature)
            resolved = self.resolve(parent, kind, name)
            if resolved:
                try:
                    self.add(resolved, 'dependency-of:'+parent)
                except ValueError as error:
                    self.issues.append({'path': parent, 'kind': 'dependency-conversion', 'reference': name, 'detail': str(error)})
                status = 'resolved'
            else:
                status = 'unresolved'
            outcomes.append({'parent': parent, 'kind': kind, 'reference': name, 'resolved': resolved, 'status': status})
        return outcomes

    def stage(self):
        OUTPUT.mkdir(exist_ok=False)
        self.index()
        with ThreadPoolExecutor(max_workers=24) as pool:
            changes = [x for x in pool.map(self.compare, self.archive_data.items()) if x]
        print('RCC_DELTA', len(changes), flush=True)
        for rel, reason in changes:
            self.add(rel, reason)
        # The supplied update was copied on 30 October; retain every new loose
        # model/image/animation from this transfer, plus its resolved dependencies.
        cutoff = datetime.datetime(2026, 10, 30).timestamp()
        for rel, path in self.loose.items():
            if rel in self.archive_data or path.stat().st_mtime < cutoff:
                continue
            self.add(path.relative_to(SOURCE).as_posix(), 'new-loose-update-20261030')
        dependencies = self.dependencies()
        (OUTPUT / 'Validation').mkdir(exist_ok=True)
        (OUTPUT / 'Validation/Metadata.json').write_text(json.dumps(self.inspections, indent=2), encoding='utf-8')
        (OUTPUT / 'Validation/Dependencies.json').write_text(json.dumps(dependencies, indent=2), encoding='utf-8')
        report = {'source': str(SOURCE), 'output': str(OUTPUT), 'sourceHashes': self.sources,
                  'selection': 'RCC semantic bytes differ from supplied older loose baseline, plus loose assets copied on 2026-10-30 and dependencies',
                  'files': list(self.records.values()), 'extensions': dict(Counter(Path(r['path']).suffix.lower() for r in self.records.values())),
                  'rccDelta': len(changes), 'wrapperAuthenticationChecks': self.wrapper_count,
                  'aliases': self.aliases, 'issues': self.issues,
                  'unresolved': [r for r in dependencies if r['status'] == 'unresolved'],
                  'sourceModified': False, 'itemTablesModified': False, 'editorRendered': False}
        (OUTPUT / 'Conversion.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
        print(json.dumps({k: report[k] for k in ('extensions', 'rccDelta')}), flush=True)
        print('FILES', len(self.records), 'ISSUES', len(self.issues), 'UNRESOLVED', len(report['unresolved']), flush=True)


if __name__ == '__main__':
    Job().stage()

"""Resolve native metadata/material dependencies in our separate asset stage."""
import hashlib
import json
import re
import struct
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
from ConvertInterAssetUpdate import Job, ROOT, OUTPUT, SOURCE, CONTAINERS, safe, sha
from InspectInterNativeAssets import inspect, convert_for_refresh, native_table


class Finish(Job):
    def __init__(self):
        super().__init__()
        self.report = json.loads((OUTPUT / 'Conversion.json').read_text(encoding='utf-8'))
        self.sources.update(self.report['sourceHashes'])
        self.records = {r['path'].lower(): r for r in self.report['files']}
        self.aliases = self.report['aliases']
        self.ambiguities = []
        self.index()

    def resolve(self, parent, kind, name):
        name = name.replace('\\', '/')
        if kind in ('bone-data', 'mask-piece', 'hair-piece', 'cape-piece', 'waist-piece'):
            kind = 'piece'
        result = super().resolve(parent, kind, name)
        if result:
            return result
        suffix = Path(name).suffix.lower()
        if suffix in ('.mxf', '.x') and kind in ('skin', 'skeleton'):
            alt = str(Path(name).with_suffix('.x' if suffix == '.mxf' else '.mxf')).replace('\\', '/')
            checks = [('Data/skin' if kind == 'skin' else 'Data/Skeleton')+'/'+alt]
            checks += self.byname.get(Path(alt).name.lower(), [])
            for check in checks:
                if check.lower() in self.loose:
                    return self.loose[check.lower()].relative_to(SOURCE).as_posix()
        candidates = self.byname.get(Path(name).name.lower(), [])
        if kind == 'texture':
            candidates = [c for c in candidates if c.lower().startswith('textures/')]
            if not candidates:
                # Refresh's final texture lookup also accepts a matching stem
                # with a different image extension. Keep its original path.
                stem = Path(name).stem.lower()
                candidates = [c for group in self.byname.values() for c in group
                              if c.lower().startswith('textures/') and Path(c).stem.lower() == stem
                              and Path(c).suffix.lower() in ('.dds', '.png', '.jpg', '.jpeg', '.bmp', '.tga')]
                if len(candidates) == 1:
                    return candidates[0]
        if len(candidates) > 1:
            # Preserve original relative paths. Do not silently pick one of
            # differently coloured textures merely because basenames match.
            for candidate in candidates:
                self.add(candidate, 'ambiguous-basename-dependency-of:'+parent)
            self.ambiguities.append({'parent': parent, 'reference': name, 'candidates': candidates,
                                     'sameContent': len({self.records[c.lower()]['outputSHA256'] for c in candidates}) == 1})
            return candidates[0]
        if kind == 'suggested':
            # Effect properties contain fixed buffers mixed with binary data.
            # Keep only unique known filename suffixes; no invented filenames.
            matches = [key for key in self.byname if name.lower().endswith(key) and len(key) > 4]
            if len(matches) == 1:
                options = self.byname[matches[0]]
                for candidate in options:
                    self.add(candidate, 'effect-property-reference-of:'+parent)
                return options[0]
        return None

    def add(self, relative, reason):
        # Resolve old encrypted-extension references to an available original
        # plain counterpart before considering wrapper conversion.
        if Path(relative).suffix.lower() == '.mxf':
            plain_relative = str(Path(relative).with_suffix('.x')).replace('\\', '/')
            if plain_relative.lower() in self.loose:
                relative = self.loose[plain_relative.lower()].relative_to(SOURCE).as_posix()
        return super().add(relative, reason)

    def metadata(self, path, row):
        raw = path.read_bytes()
        if sha(raw) != row['outputSHA256']:
            raise ValueError('Staged payload changed unexpectedly: '+row['path'])
        converted, changes = convert_for_refresh(raw, path.suffix)
        if changes:
            backup = OUTPUT / 'Validation/BeforeFormatConversion' / row['path']
            backup.parent.mkdir(parents=True, exist_ok=True)
            with backup.open('xb') as f:
                f.write(raw)
            path.write_bytes(converted)
            row['beforeFormatSHA256'] = sha(raw)
            row['formatChanges'] = changes
            row['outputSHA256'], row['bytes'] = sha(converted), len(converted)
            raw = converted
        metadata = inspect(raw, path.suffix)
        self.inspections[row['path']] = metadata
        for ref in metadata['references']:
            self.refs.append((row['path'], ref['kind'], ref['path']))
        for ref in metadata.get('suggestedReferences', []):
            self.refs.append((row['path'], 'suggested', ref['path']))

    def run(self):
        for row in list(self.records.values()):
            path = OUTPUT / row['path']
            if path.suffix.lower() in CONTAINERS:
                try:
                    self.metadata(path, row)
                except ValueError as error:
                    self.issues.append({'path': row['path'], 'kind': 'metadata', 'detail': str(error)})
            elif path.suffix.lower() == '.cfg':
                self.refs.append((row['path'], 'animation-data', path.with_suffix('.bin').name))
            elif path.suffix.lower() == '.egp':
                raw = path.read_bytes()
                if raw.startswith(b'EFF_PROPGROUP\0') and len(raw) >= 136:
                    version = struct.unpack_from('<I', raw, 132)[0]
                    body = raw[136:].translate(native_table('ARRAY_EGP_VAR1')) if version >= 0x200 else raw[136:]
                    for token in re.findall(rb'[A-Za-z0-9_ .\\/()\-]+\.(?:dds|png|jpg|tga|bmp|x|egp)\x00', body, re.I):
                        self.refs.append((row['path'], 'suggested', token[:-1].decode('ascii').strip()))
        native = OUTPUT / 'Validation/NativeX.jsonl'
        if native.exists():
            for line in native.read_text(encoding='utf-8').splitlines():
                row = json.loads(line)
                if row['status'] != 'PASS':
                    raise ValueError('Invalid model in native validation')
                parent = Path(row['path']).relative_to(OUTPUT).as_posix()
                for name in row['textures']:
                    self.refs.append((parent, 'texture', name))
        dependencies = self.dependencies()
        unresolved = [r for r in dependencies if r['status'] == 'unresolved' and r['kind'] != 'suggested']
        advisory = [r for r in dependencies if r['status'] == 'unresolved' and r['kind'] == 'suggested']
        self.report.update({'files': list(self.records.values()), 'sourceHashes': self.sources,
                            'aliases': self.aliases, 'issues': self.issues, 'unresolved': unresolved,
                            'effectReferenceAdvisories': advisory, 'duplicateTextureNames': self.ambiguities,
                            'extensions': dict(Counter(Path(r['path']).suffix.lower() for r in self.records.values()))})
        (OUTPUT / 'Validation/Metadata.json').write_text(json.dumps(self.inspections, indent=2), encoding='utf-8')
        (OUTPUT / 'Validation/Dependencies.json').write_text(json.dumps(dependencies, indent=2), encoding='utf-8')
        (OUTPUT / 'Conversion.json').write_text(json.dumps(self.report, indent=2), encoding='utf-8')
        print('FILES', len(self.records), 'METADATA_ISSUES', len(self.issues), 'MISSING', len(unresolved),
              'EFFECT_ADVISORY', len(advisory), 'DUPLICATE_NAMES', len(self.ambiguities), flush=True)


if __name__ == '__main__':
    Finish().run()

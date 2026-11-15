"""Read-only native DirectX checks of a staged INTER asset package."""
import argparse
import hashlib
import json
import subprocess
from collections import defaultdict
from pathlib import Path, PureWindowsPath

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / 'test-results/InterAssetUpdate-20261030-01/NativeTools'
DLL = Path(r'D:\Global Ran\Global Ran 195\D3DX9_35.dll')
IMAGE_EXTENSIONS = {'.dds', '.png', '.jpg', '.jpeg', '.tga', '.bmp', '.tif', '.tiff', '.dib', '.hdr', '.pfm', '.ppm'}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def run_batches(exe, files):
    all_lines = []
    codes = []
    for at in range(0, len(files), 40):
        batch = files[at:at+40]
        result = subprocess.run([str(TOOLS/exe), str(DLL), *(str(p) for p in batch)],
                                capture_output=True, text=True, timeout=60)
        codes.append(result.returncode)
        all_lines.extend(result.stdout.splitlines())
        all_lines.extend(result.stderr.splitlines())
    return all_lines, codes


def validate(package):
    package = package.resolve(strict=True)
    payloads = sorted(p for folder in ('Data', 'Textures') for p in (package/folder).rglob('*') if p.is_file())
    before = {str(p.relative_to(package)): sha(p) for p in payloads}
    models = [p for p in payloads if p.suffix.lower() == '.x']
    images = [p for p in payloads if p.suffix.lower() in IMAGE_EXTENSIONS]
    native_x, x_codes = run_batches('InspectXAssetReferences.exe', models)
    rows = [json.loads(line) for line in native_x]
    if len(rows) != len(models):
        raise ValueError('Native X validator did not report every model')
    texture_lines, texture_codes = run_batches('ValidateTextureFiles.exe', images)
    if len(texture_lines) != len(images):
        raise ValueError('Native image validator did not report every texture')
    failures = [r for r in rows if r['status'] != 'PASS']
    texture_failures = [line for line in texture_lines if not line.startswith('PASS\t')]
    by_name = defaultdict(list)
    by_stem = defaultdict(list)
    by_relative = {}
    for p in images:
        by_name[p.name.lower()].append(p)
        by_stem[p.stem.lower()].append(p)
        by_relative[p.relative_to(package/'Textures').as_posix().lower()] = p
    refs = []
    for r in rows:
        for name in r['textures']:
            normalized = str(PureWindowsPath(name)).replace('\\', '/').lower()
            if normalized.startswith('textures/'):
                normalized = normalized[len('textures/'):]
            choices = [by_relative[normalized]] if normalized in by_relative else by_name[PureWindowsPath(name).name.lower()]
            extension_fallback = not choices and bool(by_stem[PureWindowsPath(name).stem.lower()])
            if extension_fallback:
                choices = by_stem[PureWindowsPath(name).stem.lower()]
            same_content = len(choices)>1 and len({before[str(p.relative_to(package))] for p in choices})==1
            refs.append({'model': str(Path(r['path']).relative_to(package)), 'reference': name,
                         'status': 'present-exact' if normalized in by_relative else 'present-native-extension-fallback' if extension_fallback and (len(choices)==1 or same_content) else 'present-unique-basename' if len(choices)==1 else 'present-equivalent-basename' if same_content else 'ambiguous-basename' if choices else 'absent',
                         'candidates': [str(p.relative_to(package)) for p in choices]})
    converted = json.loads((package/'Conversion.json').read_text(encoding='utf-8'))
    mapping = {r['path'].lower():r for r in converted['files']}
    source_failures = []
    for line in texture_failures:
        parts = line.split('\t')
        if len(parts) < 2:
            continue
        relative = Path(parts[1]).relative_to(package).as_posix()
        entry = mapping.get(relative.lower(), {})
        source_failures.append({'path': relative, 'diagnostic': line,
                                'source': entry.get('source'),
                                'sourceSHA256': entry.get('sourceSHA256'),
                                'outputSHA256': before[relative],
                                'byteIdenticalToSource': before[relative] == entry.get('sourceSHA256')})
    for relative, digest in before.items():
        if sha(package/relative) != digest:
            raise ValueError('Native validator changed payload: '+relative)
    summary = {'payloadFilesCheckedUnchanged': len(before), 'models': len(models),
               'modelPass': len(rows)-len(failures), 'modelFailures': failures,
               'meshNodes': sum(r['meshes'] for r in rows),
               'textures': len(images), 'texturePass': len(images)-len(texture_failures),
               'textureFailures': source_failures,
               'textureReferenceCount': len(refs), 'absentReferences': [r for r in refs if r['status']=='absent'],
               'ambiguousBasenameReferences': [r for r in refs if r['status']=='ambiguous-basename'],
               'dll': str(DLL), 'dllSHA256': sha(DLL),
               'modelBatchExitCodes': x_codes, 'textureBatchExitCodes': texture_codes,
               'rendered': False, 'liveGameTested': False,
               'textureValidation': 'D3DXGetImageInfoFromFileA; not a device texture upload or full pixel read'}
    validation = package/'Validation'
    validation.mkdir(exist_ok=True)
    (validation/'NativeX.jsonl').write_text('\n'.join(native_x)+'\n',encoding='utf-8')
    (validation/'NativeTextures.txt').write_text('\n'.join(texture_lines)+'\n',encoding='utf-8')
    (validation/'NativeXTextureReferences.json').write_text(json.dumps(refs,ensure_ascii=False,indent=2),encoding='utf-8')
    (validation/'NativeSummary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps({k:v for k,v in summary.items() if k not in ('absentReferences','ambiguousBasenameReferences')},ensure_ascii=False,indent=2))
    print('ABSENT',len(summary['absentReferences']),'AMBIGUOUS',len(summary['ambiguousBasenameReferences']))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package',type=Path)
    validate(parser.parse_args().package)

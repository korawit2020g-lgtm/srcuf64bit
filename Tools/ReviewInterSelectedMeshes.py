"""Bounded native selected-mesh audit of the original46 NeedsReview sets."""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True
from InspectInterNativeAssets import inspect
from InspectInterPieceMaterials import active_materials

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'test-results/InterItemSets-Repair-20261030-02'
PLAN = ROOT/'test-results/InterItemSets-20261030-01/SetPlan.json'
TOOLS = OUT/'NativeTools'
DLL = r'D:\Global Ran\Global Ran 195\D3DX9_35.dll'


def main():
    plan = json.loads(PLAN.read_text(encoding='utf-8'))
    by_key = {n['key']: n for n in plan['assets']}
    by_path = {n['path'].lower(): n for n in plan['assets']}
    pieces = {}
    for bundle in plan['sets']:
        if bundle['status'] != 'NeedsReview':
            continue
        for key in bundle['closure']:
            node = by_key[key]
            if Path(node['path']).suffix.lower() in ('.cps', '.aps', '.vps', '.cpp'):
                pieces.setdefault(node['path'], []).append(bundle['number'])
    inventories = {}
    rows = []
    for relative, set_numbers in pieces.items():
        node = by_path[relative.lower()]
        raw = Path(node['file']).read_bytes()
        row = {'piece': relative, 'sets': set_numbers, 'pieceSHA256': hashlib.sha256(raw).hexdigest().upper()}
        try:
            metadata = inspect(raw, Path(relative).suffix)
            skin = next(r['path'] for r in metadata['references'] if r['kind'] == 'skin')
            key = ('Data/skin/'+skin).replace('\\', '/').lower()
            if key.endswith('.mxf'):
                key = key[:-4]+'.x'
            if key not in by_path:
                raise ValueError('Required skin is absent from original set plan: '+skin)
            skin_node = by_path[key]
            if key not in inventories:
                process = subprocess.run([str(TOOLS/'InspectInterSelectedMeshes.exe'), DLL, skin_node['file']], capture_output=True, check=True)
                inventories[key] = json.loads(process.stdout)
            row['skin'] = skin_node['path']
            row['skinSHA256'] = skin_node['sha256']
            row['selectedMaterials'] = active_materials(inventories[key], raw, metadata)
            row['status'] = 'PASS'
        except (ValueError, StopIteration, subprocess.CalledProcessError) as error:
            row['status'], row['detail'] = 'NEEDS_REPAIR', str(error)
        rows.append(row)
    (OUT/'review-selected-materials.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
    (OUT/'review-native-inventories.json').write_text(json.dumps(inventories, indent=2), encoding='utf-8')
    files = [by_path[key]['file'] for key in inventories]
    hierarchy_rows = []
    for offset in range(0, len(files), 6):
        process = subprocess.run([str(TOOLS/'ProbeInterMeshHierarchy.exe'), DLL, *files[offset:offset+6]], capture_output=True, check=True, timeout=60)
        hierarchy_rows.extend(json.loads(line) for line in process.stdout.splitlines())
    (OUT/'review-hierarchy-NULLREF.json').write_text(json.dumps(hierarchy_rows, indent=2), encoding='utf-8')
    for key, inventory in inventories.items():
        expected = sorted((m['nativeName'], m['materialCount']) for m in inventory['meshes'] if m.get('runtimeMesh', True))
        actual = next(r for r in hierarchy_rows if r['path'] == by_path[key]['file'])
        if actual['status'] != 'PASS' or sorted((m['name'], m['materialCount']) for m in actual['meshes']) != expected:
            raise ValueError('Actual D3D9 hierarchy name/material proof differs: '+key)
    foot_paths = [Path(r'F:\RanOnline_INTEReSports\Textures\Char\m2_bs_foot.dds'),
                  Path(r'F:\RanOnline_INTEReSports\Textures\natoy\m2_bs_foot.dds'),
                  Path(r'F:\Ran Refresh\Refresh Ran 150\Textures\Char\m2_bs_foot.dds')]
    foot = [{'path': str(p), 'sha256': hashlib.sha256(p.read_bytes()).hexdigest().upper()} for p in foot_paths]
    foot_proof = {'sources': foot, 'targetRefreshEqualsSourceNatoy': foot[1]['sha256'] == foot[2]['sha256'],
                  'sourceCharDiffers': foot[0]['sha256'] != foot[2]['sha256'],
                  'scope': 'Existing Refresh canonical male body foot texture; no texture generation, recolouring or payload substitution.',
                  'originalsModified': False}
    (OUT/'male-foot-target-baseline-proof.json').write_text(json.dumps(foot_proof, indent=2), encoding='utf-8')
    print(json.dumps({'originalSets': 46, 'pieces': len(rows), 'selectedMeshPass': sum(r['status']=='PASS' for r in rows),
                      'needsRepair': [r for r in rows if r['status']!='PASS'],
                      'nativeD3D9HierarchyLoads': len(hierarchy_rows), 'nativeHierarchyNameAndMaterialCountsMatch': True,
                      'targetFootTextureFingerprintProved': foot_proof['targetRefreshEqualsSourceNatoy'],
                      'rendered': False, 'originalsModified': False}, ensure_ascii=True), flush=True)


if __name__ == '__main__':
    main()

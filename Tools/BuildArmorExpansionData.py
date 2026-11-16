"""Build an isolated armor data patch using actual foreign stats and native I/O.

Never installs files, changes old item records, or adds synthetic build variants.
"""
import argparse
import collections
import copy
import csv
import hashlib
import io
import json
from pathlib import Path, PureWindowsPath
import re
import subprocess
import sys
import zipfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
from PrepareGlobal260Progression import Cipher, byte_table, outer
from PrepareGlobal260Content import item_records
from PrepareArmorExpansionBridge import read_native


def sha(data):
    return hashlib.sha256(data).hexdigest()


def write_new(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('xb') as f:
        f.write(value)


def json_new(path, value):
    write_new(path, json.dumps(value, ensure_ascii=False, indent=2).encode('utf-8'))


def native_rows(path):
    return [r for r in map(json.loads, path.read_text(encoding='ascii').splitlines()) if r['type'] == 'item']


def ref(value):
    return str(value).replace('\\', '/').lower()


def signature(row):
    # All exported common native fields except identities and their text keys.
    # Generation enablement controls existing drop catalogs, not wearing
    # values. Keep GenerateID in the signature because it can select a local
    # four-piece set bonus. Reusing an already-present item does not add drops.
    skip = {'type', 'index', 'main', 'sub', 'nameKey', 'commentKey', 'generateEnabled'}
    result = {k: v for k, v in row.items() if k not in skip}
    # MSVC alignment bytes are not item values. Keep all named fields,
    # including reserved fields, while ignoring only proven structure padding.
    suit = bytes.fromhex(result['suit112Hex'])
    if len(suit) != 124 or len(bytes.fromhex(result['drug102Hex'])) != 32:
        raise ValueError('Unexpected native suit/drug layout')
    result['suit112Hex'] = (suit[:110] + suit[112:118] + suit[120:124]).hex()
    result['drug102Hex'] = result['drug102Hex'][:56]
    for k in ('iconTexture', 'fieldModel', 'petWearing'):
        result[k] = ref(result[k])
    for k in ('effects', 'wearingRight', 'wearingLeft'):
        result[k] = [ref(v) for v in result[k]]
    return json.dumps(result, sort_keys=True, separators=(',', ':'))


def basic_path_map(asset, staged, native):
    result = dict(staged['modelMap'])
    namespaces = asset['namespaceMaps'][staged['source']]
    by_basename = {PureWindowsPath(old).name.lower(): PureWindowsPath(new).name
                   for old, new in namespaces.items()}
    values = [native['fieldModel'], native['petWearing'], *native['effects'],
              *native['wearingRight'], *native['wearingLeft']]
    for value in values:
        if value and PureWindowsPath(value).name.lower() in by_basename:
            result[value] = by_basename[PureWindowsPath(value).name.lower()]
    return result


def target_level(source):
    actual = source['levelMin']
    if actual >= 200:
        if actual > 260:
            raise ValueError('Review source gear above the current level cap')
        return actual, 'Actual source level within our 200-260 tiers'
    if actual >= 190:
        return 200, 'Lower-level pieces of the level200 families use our entry tier200'
    name = source['name']
    if re.search(r'Dark\s+Lunar|วิญญาณมืด', name, re.I):
        return 215, 'Dark Lunar family corresponds to our existing level215 set'
    if re.search(r'มังกรขาว.*วิญญาณ|White.?Dragon.*Spirit', name, re.I):
        return 230, 'White Dragon Spirit uses the requested level230 tier'
    raise ValueError('No reviewed level mapping: ' + source['source'] + ':' + source['sourceID'])


def family(name):
    patterns = [('มังกรขาววิญญาณ', r'มังกรขาว.*วิญญาณ|White.?Dragon.*Spirit'),
                ('มังกรขาว', r'มังกรขาว|White.?Dragon'), ('Dark Lunar / วิญญาณมืด', r'Dark\s+Lunar|วิญญาณมืด'),
                ('Enthralled Lunar', r'Enthralled\s+Lunar'), ('Celestial', r'Celestial'),
                ('Deistic', r'Deistic'), ('หินแม่เหล็ก', r'หินแม่เหล็ก'),
                ('วิญญาณระดับกลาง', r'วิญญาณระดับกลาง'), ('รบสายฟ้า', r'รบสายฟ้า'),
                ('เพชรฆาต / เกราะพื้นฐานขั้นสูง', r'เพชรฆาต|เสริมใยเหล็ก|ไฟเบอร์|เกราะคริสตัล|ใยไหม'),
                ('Global260 ขั้นพัฒนา/ขั้นสมบูรณ์', r'Global260|ขั้นพัฒนา|ขั้นสมบูรณ์')]
    return next((label for label, pattern in patterns if re.search(pattern, name, re.I)), name)


CLASS_MASKS = [('หมัด', 65), ('ดาบ', 130), ('ธนู', 260), ('เวทย์', 520), ('ปืน', 3072)]
SLOTS = ['หมวก/หน้ากาก', 'เสื้อ', 'กางเกง', 'ถุงมือ', 'รองเท้า']


def classes(mask):
    return '/'.join(label for label, bits in CLASS_MASKS if mask & bits)


def branch(name):
    found = re.search(r'(?<![A-Za-z])(POW|DEX|INT\(SPI\)|SPI|INT)(?![A-Za-z])', name, re.I)
    return found[1].upper() if found else 'ทั่วไป (ต้นทางไม่ได้แยกสาย)'


def duration_text(seconds):
    if seconds % 86400 == 0:
        return '%d วัน' % (seconds // 86400)
    if seconds % 3600 == 0:
        return '%d ชั่วโมง' % (seconds // 3600)
    return '%d วินาที' % seconds


def display_name(source, level):
    name = re.sub(r'[\t\r\n]+', ' ', source['name']).strip()
    seconds = source['timeLimitSeconds'] if source['isTimed'] else 0
    if seconds == 162000:
        name = re.sub(r'7\s*วัน|7\s*days?', '45 ชั่วโมง', name, flags=re.I)
    return '[Lv%d] %s' % (level, name)


def build(bridge_dir, assets_dir, output, tool, cipher_library, game):
    output = output.resolve()
    if output.exists() or not output.is_relative_to(ROOT / 'build-logs'):
        raise ValueError('Use a new data staging directory below build-logs')
    asset = json.loads((assets_dir/'Asset-Staging-Manifest.json').read_text(encoding='utf-8'))
    if asset['status'] != 'STAGED' or asset['gameModified'] or asset['featuresStripped']:
        raise ValueError('Require a complete, non-destructive asset staging manifest')
    proof = json.loads((bridge_dir/'Bridge-Verification.json').read_text())
    for path, expected in proof['currentInputs'].items():
        if sha(Path(path).read_bytes()) != expected:
            raise ValueError('Game data changed during preparation: ' + path)
    source_rows = json.loads((bridge_dir/'Source-Armor-Records.json').read_text(encoding='utf-8'))
    source_native = native_rows(bridge_dir/'Foreign-Armor-Native-Full-Generation.jsonl')
    existing = native_rows(bridge_dir/'Current-Global-Native-Full-Generation.jsonl')
    by_source = {(r['source'], r['sourceID']): r for r in source_rows}
    current_ids = {(r['main'], r['sub']) for r in existing}
    unique = {}
    for row in existing:
        if row['itemType'] == 0 and row['slot'] in range(5):
            unique.setdefault(signature(row), {'kind': 'existing', 'id': [row['main'], row['sub']]})
    selected, aliases, path_maps = [], [], []
    for staged in asset['selected']:
        source = by_source[(staged['source'], staged['id'])]
        level, reason = target_level(source)
        native = copy.deepcopy(source_native[source['bridgeIndex']])
        # Foreign generation categories must not activate unrelated local set
        # bonuses or add these imported definitions to existing drop groups.
        native['generateID'], native['generateEnabled'] = 0, False
        native['levelMin'] = level
        native['iconTexture'] = staged['inventoryFile']
        native['iconXY'] = staged['icon']
        full_map = basic_path_map(asset, staged, native)
        maps = {ref(k): v for k, v in full_map.items()}
        for key in ('fieldModel', 'petWearing'):
            native[key] = maps.get(ref(native[key]), native[key])
        for key in ('wearingRight', 'wearingLeft', 'effects'):
            native[key] = [maps.get(ref(v), v) for v in native[key]]
        sig = signature(native)
        item = dict(source=source['source'], sourceID=source['sourceID'], bridgeIndex=source['bridgeIndex'],
                    sourceName=source['name'], sourceLevel=source['levelMin'], level=level,
                    levelMapping=reason, family=family(source['name']), className=classes(source['classMask']),
                    branch=branch(source['name']), slot=source['slot'], slotName=SLOTS[source['slot']],
                    iconTexture=staged['inventoryFile'], iconXY=staged['icon'], modelMap=full_map,
                    expectedNative=native, originalSuitHex=source['rawSuit112Hex'],
                    originalDrugHex=source['normalizedDrug102Hex'], name=display_name(source, level))
        if sig in unique:
            aliases.append(dict(source=item['source'], sourceID=item['sourceID'], sourceName=item['sourceName'],
                                destination=unique[sig], reason='Exact common-native-field/visual duplicate'))
        else:
            unique[sig] = {'kind': 'new-index', 'index': len(selected)}
            selected.append(item)
    selected.sort(key=lambda r: (r['level'], r['family'], r['className'], r['slot'], r['sourceName'], r['source']))
    levels = sorted({r['level'] for r in selected})
    available = [mid for mid in range(2700, 2780) if not any(i[0] == mid for i in current_ids)]
    counts = collections.Counter()
    banks = {}
    for level in levels:
        if not available:
            raise ValueError('Not enough reserved free item banks')
        banks[level] = [available.pop(0)]
    index_to_target = {}
    for row in selected:
        level = row['level']
        if counts[level] >= 1024:
            if not available:
                raise ValueError('Item bank overflow')
            banks[level].append(available.pop(0)); counts[level] = 0
        row['main'], row['sub'] = banks[level][-1], counts[level]
        counts[level] += 1
        if (row['main'], row['sub']) in current_ids or row['main'] >= 3072:
            raise ValueError('Planned native ID collision/range error')
        row['itemID'] = '%d/%d' % (row['main'], row['sub'])
        row['nameKey'] = 'IN_%03d_%03d' % (row['main'], row['sub'])
        row['commentKey'] = 'ID_%03d_%03d' % (row['main'], row['sub'])
        index_to_target[row['bridgeIndex']] = [row['main'], row['sub']]
    # Resolve aliases by semantic signature after sorting/assigning stable IDs.
    signature_targets = {signature(r['expectedNative']): [r['main'], r['sub']] for r in selected}
    for alias in aliases:
        if alias['destination']['kind'] == 'new-index':
            s = by_source[(alias['source'], alias['sourceID'])]
            staged = next(r for r in asset['selected'] if r['source'] == alias['source'] and r['id'] == alias['sourceID'])
            n = copy.deepcopy(source_native[s['bridgeIndex']]); n['levelMin'] = target_level(s)[0]
            n['generateID'], n['generateEnabled'] = 0, False
            n['iconTexture'], n['iconXY'] = staged['inventoryFile'], staged['icon']
            m = {ref(k): v for k, v in basic_path_map(asset, staged, n).items()}
            for key in ('fieldModel', 'petWearing'): n[key] = m.get(ref(n[key]), n[key])
            for key in ('wearingRight', 'wearingLeft', 'effects'): n[key] = [m.get(ref(v), v) for v in n[key]]
            alias['destination'] = {'kind': 'new', 'id': signature_targets[signature(n)]}
    output.mkdir(parents=True)
    lines, mappings = [], []
    for row in selected:
        source = by_source[(row['source'], row['sourceID'])]
        lines.append('\t'.join(map(str, [row['bridgeIndex'], row['main'], row['sub'], row['level'],
                                        row['iconTexture'], *row['iconXY'], row['source']])))
        mappings.extend('%d\t%s\t%s' % (row['bridgeIndex'], old, new) for old, new in row['modelMap'].items())
    write_new(output/'Author-Plan.tsv', ('\n'.join(lines)+'\n').encode('ascii'))
    write_new(output/'Author-Path-Map.tsv', ('\n'.join(mappings)+'\n').encode('ascii'))
    new_only = output/'New-Armor-Native.isf'
    run = subprocess.run([str(tool), 'author', str(game/'Data/Glogic/item.isf'),
                          str(bridge_dir/'Foreign-Armor-Bridge.isf'), str(output/'Author-Plan.tsv'),
                          str(output/'Author-Path-Map.tsv'), str(new_only)], capture_output=True, timeout=120)
    write_new(output/'Native-Author.log', run.stdout+run.stderr)
    if run.returncode:
        raise ValueError('Native author failed: ' + (run.stdout+run.stderr).decode('cp874', errors='replace'))
    checked = read_native(tool, new_only, output/'New-Armor-Native.jsonl')
    if len(checked) != len(selected): raise ValueError('New native record count changed')
    for row, actual in zip(selected, checked):
        expected = row['expectedNative']
        for key, value in expected.items():
            if key in ('index', 'main', 'sub', 'nameKey', 'commentKey'): continue
            if actual[key] != value: raise ValueError('Authored field differs: '+row['itemID']+':'+key)
        if actual['suit112Hex'] != row['originalSuitHex'] or actual['drug102Hex'] != row['originalDrugHex']:
            raise ValueError('Foreign stats/duration bytes changed')
    original = (game/'Data/Glogic/item.isf').read_bytes()
    before, decoder, old_records = item_records(original)
    added, _, new_records = item_records(new_only.read_bytes())
    if old_records.keys() & new_records.keys(): raise ValueError('Native ID collision after authoring')
    plain = before[:132] + (len(old_records)+len(new_records)).to_bytes(4, 'little') + before[136:] + added[136:]
    encoder = bytes(decoder.index(i) for i in range(256))
    encoded = plain[:132]+plain[132:].translate(encoder)
    verified, _, final_records = item_records(encoded)
    if verified[136:len(before)] != before[136:] or len(final_records) != len(old_records)+len(new_records):
        raise ValueError('An original item record changed')
    ready = output/'Ready/Data/Glogic'
    write_new(ready/'item.isf', encoded)
    cipher = Cipher(cipher_library)
    original_strings = (game/'Data/Glogic/ItemStrTable.txt').read_bytes()
    text = cipher.text(original_strings)
    old_names = {m[1].decode('ascii'): m[2].decode('cp874', errors='replace') for m in re.finditer(rb'(?m)^((?:IN|ID)_\d+_\d+)[ \t]+([^\r\n]*)', text)}
    appended, required = [], []
    for row in selected:
        source = by_source[(row['source'], row['sourceID'])]
        if row['nameKey'] in old_names or row['commentKey'] in old_names: raise ValueError('Existing item label collision')
        age = ('อายุใช้งาน '+duration_text(source['timeLimitSeconds'])) if source['isTimed'] and source['timeLimitSeconds'] else 'ไม่จำกัดอายุใช้งาน'
        desc = 'ชุด%s ระดับ%d; %s; %s; %s' % (row['family'], row['level'], row['className'], row['slotName'], age)
        appended.extend([(row['nameKey'], row['name']), (row['commentKey'], desc)])
        required.extend([row['nameKey'], row['commentKey']])
    extra = ''.join('%s\t%s\r\n' % pair for pair in appended).encode('cp874')
    new_text = text + (b'' if text.endswith(b'\n') else b'\r\n') + extra
    if not new_text.startswith(text): raise ValueError('Original item labels changed')
    strings = cipher.encode(original_strings, new_text)
    if cipher.text(strings) != new_text: raise ValueError('Item text cipher verification failed')
    write_new(ready/'ItemStrTable.txt', strings)
    write_new(output/'Required-New-Labels.txt', ('\n'.join(required)+'\n').encode('ascii'))
    replacements = {'item.isf': encoded, 'ItemStrTable.txt': strings}
    with zipfile.ZipFile(game/'Data/Glogic/glogic.rcc') as original_zip:
        with zipfile.ZipFile(ready/'glogic.rcc', 'x') as changed:
            changed.comment = original_zip.comment
            for info in original_zip.infolist():
                name = next((n for n in replacements if n.lower() == info.filename.lower()), None)
                changed.writestr(copy.copy(info), outer(replacements[name], True) if name else original_zip.read(info.filename))
        with zipfile.ZipFile(ready/'glogic.rcc') as changed:
            if changed.testzip() is not None or changed.namelist() != original_zip.namelist(): raise ValueError('RCC member identity/order changed')
            for info in original_zip.infolist():
                name = next((n for n in replacements if n.lower() == info.filename.lower()), None)
                value = changed.read(info.filename)
                if (outer(value) != replacements[name]) if name else (value != original_zip.read(info.filename)):
                    raise ValueError('Unexpected RCC payload change: '+info.filename)
    final_native = read_native(tool, ready/'item.isf', output/'Final-Native-Loose.jsonl')
    summary = dict(status='PREPARED', gameModified=False, originalItemCount=len(old_records),
                   newItems=len(selected), finalItemCount=len(final_native), sourceDuplicates=len(aliases),
                   banks=banks, originalsPreservedByteForByte=True, originalLabelsPreserved=True,
                   foreignCombatAndDurationPreserved=True, artificialBuildVariants=0,
                   levelPolicy='Actual source stats; our level200-260 progression', currentInputs=proof['currentInputs'])
    json_new(output/'Item-Plan.json', selected)
    json_new(output/'Source-Aliases.json', aliases)
    json_new(output/'Preparation.json', summary)
    return summary


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bridge', type=Path, required=True)
    parser.add_argument('--assets', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--tool', type=Path, required=True)
    parser.add_argument('--cipher-library', type=Path, default=Path(r'D:\srcuf\_Build\GlobalRan195Data\GlobalRanCrypto.dll'))
    parser.add_argument('--game', type=Path, default=Path(r'D:\Global Ran\Global Ran 195'))
    args = parser.parse_args()
    print(json.dumps(build(args.bridge, args.assets, args.output, args.tool, args.cipher_library, args.game), indent=2))

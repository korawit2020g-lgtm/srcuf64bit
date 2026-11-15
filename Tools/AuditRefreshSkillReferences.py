"""Read-only Refresh item-to-skill reference audit for a fresh client/server."""
import collections
import hashlib
import json
import struct
import sys
from pathlib import Path

sys.dont_write_bytecode = True
from InspectItemAssetLinks import table

root = Path(__file__).resolve().parents[1]
out = root / 'test-results/SkillCompatibility-INTEReSports-20261026-01'
source = Path(r'F:\Ran Refresh\Refresh Ran 150\Data\Glogic\item.isf')
raw = source.read_bytes()
if not raw.startswith(b'GLITEM\0') or struct.unpack_from('<I', raw, 128)[0] != 0x301:
    raise ValueError('Unexpected item header/version')
data = raw[:132] + raw[132:].translate(table('ARRAY_ITEM_VER301'))

def u32(pos):
    if pos < 0 or pos + 4 > len(data):
        raise ValueError('Out-of-range item read')
    return struct.unpack_from('<I', data, pos)[0]

def skills(name):
    return {(row['main'], row['sub']) for line in (out / name).read_text(encoding='utf-8-sig').splitlines()
            if (row := json.loads(line))['type'] == 'skill'}

inter = skills('inter-skills.jsonl')
refresh = skills('refresh-skills.jsonl')
count, pos = u32(132), 136
if not 0 < count < 100000:
    raise ValueError('Invalid item count')
references = []
block_versions = collections.Counter()
for index in range(count):
    record_version = u32(pos)
    if record_version > 0x104:
        raise ValueError('Unsupported item record')
    pos += 4
    blocks = {}
    while True:
        kind = u32(pos)
        pos += 4
        if kind == 0xedededed:
            break
        version, size = u32(pos), u32(pos + 4)
        pos += 8
        if kind > 100 or size > len(data) - pos or kind in blocks:
            raise ValueError('Invalid/duplicate item block')
        blocks[kind] = version, data[pos:pos + size]
        pos += size
    basic_ver, basic = blocks[1]
    if len(basic) < 20:
        raise ValueError('Short basic block')
    item = struct.unpack_from('<HH', basic)
    item_type = struct.unpack_from('<I', basic, 12)[0]
    if item_type not in (3, 58):  # GLItemDef.h: ITEM_SKILL / ITEM_FOOD.
        continue
    version, book = blocks[4]
    block_versions[hex(version)] += 1
    if version not in (0x100, 0x101, 0x102) or len(book) < 4:
        raise ValueError('Unsupported skillbook block')
    sid = struct.unpack_from('<HH', book)
    if sid == (65535, 65535):
        continue
    references.append({'item': '%d/%d' % item,
                       'type': 'skillbook' if item_type == 3 else 'food',
                       'skill': '%d/%d' % sid,
                       'existsInRefresh': sid in refresh,
                       'existsInInter': sid in inter})
if pos != len(data):
    raise ValueError('Item parse did not reach exact EOF')
missing = [r for r in references if r['existsInRefresh'] and not r['existsInInter']]
report = {
    'scope': 'Fresh new server using Refresh client Data as baseline; loose item.isf only',
    'source': str(source), 'sha256': hashlib.sha256(raw).hexdigest().upper(),
    'itemsParsed': count, 'position': pos, 'size': len(data), 'exactEOF': True,
    'skillbookBlockVersions': dict(block_versions), 'relevantReferences': len(references),
    'missingAfterSourceOnlyImport': len(missing),
    'missingDistinctSkillIDs': sorted(set(r['skill'] for r in missing)),
    'missing': missing, 'references': references,
    'limitations': ['Definition references, not proof these items are sold/dropped in the new server.',
                    'No native item object or gameplay execution; byte layouts checked against GLItem.cpp and GLItemSkillBook.h.',
                    'No NPC/mob skill, quest, character animation or runtime verification in this reference pass.']}
(out / 'RefreshItemSkillReferences.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print(json.dumps({k: v for k, v in report.items() if k not in ('missing', 'references')}, ensure_ascii=False, indent=2))

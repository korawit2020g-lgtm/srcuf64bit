"""Author the first five native items and isolated dungeon profiles for Global260.

Only writes to a new ContentDraft directory, never to the running game's data.
Quest/account/rebirth integration must be completed before publishing this draft.
"""
import argparse
import json
from pathlib import Path
import re
import struct
from PrepareGlobal260Progression import Cipher, byte_table, sha, write_new

ITEMS = [
    {'id': [950, 260], 'name': 'เศษโลหะ Global', 'tradeable': True,
     'description': 'วัตถุดิบจากแมพฟาร์ม ใช้พัฒนาอุปกรณ์และส่งภารกิจรายวัน'},
    {'id': [950, 261], 'name': 'แกนน้ำแข็ง', 'tradeable': True,
     'description': 'รางวัลผ่านเมืองหิมะ ใช้พัฒนาอุปกรณ์'},
    {'id': [950, 262], 'name': 'ผลึกเวฟ', 'tradeable': True,
     'description': 'รางวัลผ่านดันเวฟ ใช้พัฒนาอุปกรณ์'},
    {'id': [950, 263], 'name': 'เหรียญภารกิจ', 'tradeable': False,
     'description': 'รางวัลภารกิจ ใช้แลกของสนับสนุน ห้ามซื้อขาย'},
    {'id': [950, 264], 'name': 'ตราจุติ', 'tradeable': False,
     'description': 'ใช้จุติที่เลเวล260ครั้งละหนึ่งตรา พร้อมเงิน1000000'},
]


def item_records(raw):
    if not raw.startswith(b'GLITEM\0') or struct.unpack_from('<I', raw, 128)[0] != 0x301:
        raise ValueError('Unsupported native item table')
    table = byte_table('ARRAY_ITEM_VER301')
    data = raw[:132] + raw[132:].translate(table)
    count = struct.unpack_from('<I', data, 132)[0]
    if not 0 < count < 100000:
        raise ValueError('Invalid item count')
    pos = 136
    records = {}
    for _ in range(count):
        start = pos
        record_version = struct.unpack_from('<I', data, pos)[0]
        if not 0x100 <= record_version <= 0x104:
            raise ValueError('Unsupported item record')
        pos += 4
        blocks = {}
        while True:
            kind = struct.unpack_from('<I', data, pos)[0]
            pos += 4
            if kind == 0xedededed:
                break
            version, length = struct.unpack_from('<II', data, pos)
            pos += 8
            if not 0 < kind <= 100 or kind in blocks or length > len(data)-pos:
                raise ValueError('Invalid item block')
            blocks[kind] = (version, pos, length)
            pos += length
        basic = blocks[1][1]
        item_id = struct.unpack_from('<HH', data, basic)
        if item_id in records:
            raise ValueError('Duplicate item ID')
        records[item_id] = (start, pos, blocks)
    if pos != len(data):
        raise ValueError('Item table trailing bytes')
    return data, table, records


def material_items(raw):
    data, table, records = item_records(raw)
    template_id = (18, 1)
    start, end, blocks = records[template_id]
    version, basic, _ = blocks[1]
    if version not in (0x205, 0x206):
        raise ValueError('Review material basic block layout')
    if struct.unpack_from('<I', data, basic+12)[0] != 55:
        raise ValueError('Template is not ITEM_MATERIALS')
    length = struct.unpack_from('<I', data, basic+16)[0]
    name_end = basic+20+length
    flags_offset = name_end+8
    template = data[start:end]
    extra = []
    for item in ITEMS:
        mid, sid = item['id']
        if (mid, sid) in records:
            raise ValueError('Preserve existing item ID: '+str(item['id']))
        record = bytearray(template)
        struct.pack_into('<HH', record, basic-start, mid, sid)
        flags = 128 | (6 if item['tradeable'] else 0)
        struct.pack_into('<III', record, flags_offset-start, flags, 0, 0)
        for prefix in ('IN', 'ID'):
            before = ('%s_%03d_%03d' % (prefix, *template_id)).encode('ascii')
            after = ('%s_%03d_%03d' % (prefix, mid, sid)).encode('ascii')
            if len(before) != len(after) or record.count(before) != 1:
                raise ValueError('Ambiguous native name/comment key')
            record = record.replace(before, after)
        extra.append(bytes(record))
    output = data[:132] + struct.pack('<I', len(records)+len(extra)) + data[136:] + b''.join(extra)
    inverse = bytes(table.index(i) for i in range(256))
    encoded = output[:132] + output[132:].translate(inverse)
    checked, _, after_records = item_records(encoded)
    if len(after_records) != len(records)+5 or checked[136:len(data)] != data[136:]:
        raise ValueError('Original item records changed')
    return encoded, {'template': list(template_id), 'beforeRecords': len(records),
                     'afterRecords': len(after_records), 'originalRecordsPreserved': True}


def event_value(text, key, value):
    sections = list(re.finditer(r'(?m)^\[([^\]\r\n]+)\]\s*\r?$', text))
    found = [i for i, match in enumerate(sections) if match.group(1) == 'EVENT']
    if len(found) != 1:
        raise ValueError('Expected one EVENT section')
    index = found[0]
    start = sections[index].end()
    end = sections[index+1].start() if index+1 < len(sections) else len(text)
    body = text[start:end]
    body, count = re.subn(r'(?m)^('+re.escape(key)+r'\s*=\s*)[^\r\n;]+',
                          lambda match: match.group(1)+str(value), body)
    if count != 1:
        raise ValueError('Expected one EVENT key: '+key)
    return text[:start]+body+text[end:]


def dungeon_profiles(game, config_base=None):
    source = config_base or game/'Data/glogicserver'
    snow = (source/'mh1.ini').read_text(encoding='utf-8-sig')
    wave = (source/'AbyssInvasion.ini').read_text(encoding='utf-8-sig')
    for key, value in [('DAILY_ENTRY_LIMIT', 2), ('RESET_UNLIMITED', 0),
                        ('DAILY_RESET_LIMIT', 0), ('DURATION_BATTLE', 1500)]:
        snow = event_value(snow, key, value)
        wave = event_value(wave, key, value)
    matches = list(re.finditer(r'(?m)^\[WAVE_(\d+)\]\s*\r?$', wave))
    sections = {}
    for i, match in enumerate(matches):
        end = matches[i+1].start() if i+1 < len(matches) else len(wave)
        sections[int(match.group(1))] = wave[match.end():end]
    if not all(index in sections for index in (1, 2, 3, 4, 10)):
        raise ValueError('Expected original ten-wave profile')
    selected = []
    for new_index, old_index in enumerate((1, 2, 3, 4, 10), 1):
        body = sections[old_index]
        body = re.sub(r'(?m)^START_AFTER\s*=.*$', 'START_AFTER = 0', body)
        body = re.sub(r'(?m)^TIME_LIMIT\s*=.*$', 'TIME_LIMIT = 300', body)
        body = re.sub(r'(?:\n;[^\n]*)+\s*\Z', '\n', body)
        selected.append('[WAVE_%d]\n%s' % (new_index, body.strip()))
    # Preserve any BUFFS/config sections preceding the original wave list.
    wave = wave[:matches[0].start()]+'\n'.join(selected)+'\n'
    wave = re.sub(r'(?m)^;[^\n]*(?:18600|10 เวฟ|เวฟละ 30|เวฟละ 1800|บอสเวฟ 9)[^\n]*$',
                  '; Global260 trial: five waves, total1500s, per-wave timeout300s.', wave)
    note = '; Global260 isolated trial: 25-minute cap, 2 entries/account/day, reset cards disabled.\n'
    return {'mh1.ini': (note+snow).encode('utf-8'), 'AbyssInvasion.ini': (note+wave).encode('utf-8')}


def prepare(game, package, library, config_base=None):
    game = game.resolve(strict=True)
    draft = package.resolve()/'ContentDraft'
    if game == draft or game in draft.parents or draft.exists():
        raise ValueError('Use a new draft outside the game tree')
    cipher = Cipher(library)
    base = game/'Data/Glogic'
    config_base = config_base.resolve(strict=True) if config_base else game/'Data/glogicserver'
    protected = [base/'item.isf', base/'ItemStrTable.txt', config_base/'mh1.ini', config_base/'AbyssInvasion.ini']
    hashes = {str(p): sha(p.read_bytes()) for p in protected}
    item_data, report = material_items((base/'item.isf').read_bytes())
    original = (base/'ItemStrTable.txt').read_bytes()
    text = cipher.text(original)
    additions = []
    for item in ITEMS:
        mid, sid = item['id']
        for prefix, value in [('IN', item['name']), ('ID', item['description'])]:
            key = '%s_%03d_%03d' % (prefix, mid, sid)
            if re.search(rb'(?m)^'+key.encode('ascii')+rb'\s', text):
                raise ValueError('Existing item string key: '+key)
            additions.append((key+'\t'+value+'\r\n').encode('cp874'))
    strings = cipher.encode(original, text.rstrip(b'\r\n')+b'\r\n'+b''.join(additions))
    write_new(draft/'Shared/Data/Glogic/item.isf', item_data)
    write_new(draft/'Shared/Data/Glogic/ItemStrTable.txt', strings)
    for name, data in dungeon_profiles(game, config_base).items():
        write_new(draft/'Server/Data/glogicserver'/name, data)
    catalog = {'status': 'DRAFT_NOT_FOR_DEPLOYMENT', 'items': ITEMS,
               'characterBindingRequiresServerStorageGuard': [[950, 263], [950, 264]],
               'dungeonRewardsRequireServerCompletionIntegration': True,
               'rebirthExistingPaidModePreserved': True}
    write_new(draft/'Content.json', json.dumps(catalog, ensure_ascii=False, indent=2).encode('utf-8'))
    report.update({'status': catalog['status'], 'dungeonConfigBase': str(config_base), 'originalSHA256': hashes,
                   'files': {str(p.relative_to(draft)): sha(p.read_bytes()) for p in draft.rglob('*') if p.is_file()}})
    for path, digest in hashes.items():
        if sha(Path(path).read_bytes()) != digest:
            raise ValueError('Original data changed')
    write_new(package/'QA/ContentDraft.json', json.dumps(report, ensure_ascii=False, indent=2).encode('utf-8'))
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--cipher-library', type=Path, required=True)
    parser.add_argument('--dungeon-config-base', type=Path)
    args = parser.parse_args()
    report = prepare(args.game, args.output, args.cipher_library, args.dungeon_config_base)
    print(json.dumps(report, ensure_ascii=True, indent=2))

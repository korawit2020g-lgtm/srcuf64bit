"""Read-only native item metadata/hash evidence for the two basic ammo SKUs."""
import hashlib
from pathlib import Path
import struct
import sys
import zipfile
sys.dont_write_bytecode = True
from InspectItemAssetLinks import table

source = Path(r'F:\Ran Refresh\Refresh Ran 150\Data\Glogic')
raw = (source / 'item.isf').read_bytes()
archive = source / 'glogic.rcc'
with zipfile.ZipFile(archive) as package:
    entries = [name for name in package.namelist() if Path(name).name.lower() == 'item.isf']
    if len(entries) != 1:
        raise ValueError('Expected exactly one native item entry')
    packed = package.read(entries[0])
normalized = packed
if normalized != raw:
    candidates = [bytes((((value - (548848 ^ 659865)) & 255) ^ (548848 & 255)) for value in packed),
                  bytes((((value - 175) & 255) ^ 85) for value in packed)]
    normalized = next((value for value in candidates if value == raw), packed)
data = raw[:132] + raw[132:].translate(table('ARRAY_ITEM_VER301'))
if struct.unpack_from('<I', raw, 128)[0] != 0x301:
    raise ValueError('Unexpected item format; do not guess offsets')
position = 136
rows = []
for _ in range(struct.unpack_from('<I', data, 132)[0]):
    position += 4
    blocks = {}
    while True:
        kind = struct.unpack_from('<I', data, position)[0]
        position += 4
        if kind == 0xedededed:
            break
        version, size = struct.unpack_from('<II', data, position)
        position += 8
        blocks[kind] = (version, data[position:position + size])
        position += size
    version, basic = blocks[1]
    native_id = struct.unpack_from('<HH', basic)
    if native_id not in ((13, 0), (74, 1)):
        continue
    if version != 0x206 or blocks[3][0] != 0x102:
        raise ValueError('Unexpected basic/drug layout')
    cursor = 20 + struct.unpack_from('<I', basic, 16)[0]
    drug = blocks[3][1]
    rows.append((native_id, {
        'type': struct.unpack_from('<I', basic, 12)[0],
        'price': struct.unpack_from('<I', basic, cursor + 12)[0],
        'class_mask': hex(struct.unpack_from('<I', basic, cursor + 30)[0]),
        'school_mask': hex(struct.unpack_from('<I', basic, cursor + 34)[0]),
        'stats': struct.unpack_from('<6H', basic, cursor + 38),
        'level_min_max': struct.unpack_from('<HH', basic, cursor + 50),
        'PA_SA': struct.unpack_from('<HH', basic, cursor + 54),
        'bright': struct.unpack_from('<I', basic, cursor + 58)[0],
        'suit_handbits_hand': struct.unpack_from('<III', blocks[2][1]),
        'instance': struct.unpack_from('<I', drug, 4)[0],
        'pile_pack': struct.unpack_from('<HH', drug, 20),
        'skillbook': hex(struct.unpack_from('<I', blocks[4][1])[0])}))
if len(rows) != 2:
    raise ValueError('Missing/duplicated requested basic ammo')
print('READ-ONLY NATIVE BASIC AMMO AUDIT')
for name, payload in (('item.isf', raw), ('glogic.rcc', archive.read_bytes()), ('RCC item entry before outer decode', packed)):
    print(name, 'SHA256', hashlib.sha256(payload).hexdigest().upper())
print('RCC item entry:', entries[0])
print('Decoded RCC item entry equals loose item.isf:', normalized == raw)
for native_id, values in rows:
    print(native_id, values)
print('Native references: GLItemBasic.cpp SITEMBASIC::LOAD (serialized offsets); GLItemDrug.h SDRUG0x102;')
print('GLItem.cpp707 GETAPPLYNUM arrow/charm/bullet=wCureVolume; GLCharInvenMsg.cpp4225 MsgReqBuyFromNpc;')
print('wBuyNum=1 is one pack; ValidPileInsrt then InsertPileItem delivers directly to inventory, not HOLD.')
print('GLogixExPC.cpp3106 CHECKSLOT_ITEM;3314 ACCEPT_ITEM; GLCharInvenMsg2.cpp172 MsgReqInvenToWear.')
print('These hashes prove local native data only. Current live server NPC offerings, funds, free cells and runtime bindings were not inspected.')

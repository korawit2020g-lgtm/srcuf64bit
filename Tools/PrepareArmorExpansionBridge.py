"""Prepare and verify native armor inputs; never writes to the game directory."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
from PrepareGlobal260Progression import byte_table


def sha(data):
    return hashlib.sha256(data).hexdigest()


def write_new(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('xb') as stream:
        stream.write(data)


def read_native(tool, input_path, output, past=False):
    result = subprocess.run([str(tool), 'inspect', str(input_path), str(output),
                             'past' if past else 'current'],
                            capture_output=True, timeout=120)
    if result.returncode:
        raise ValueError('Native reader failed: ' + result.stdout.decode('cp874', errors='replace')
                         + result.stderr.decode('cp874', errors='replace'))
    rows = [json.loads(line) for line in output.read_text(encoding='ascii').splitlines()]
    if rows[0]['type'] != 'header' or rows[-1]['type'] != 'end':
        raise ValueError('Native report is incomplete')
    items = [row for row in rows if row['type'] == 'item']
    if len(items) != rows[0]['count'] or len(items) != rows[-1]['parsed']:
        raise ValueError('Native item count mismatch')
    return items


def build(schema, output, tool, game):
    output = output.resolve()
    if not output.is_relative_to(ROOT / 'build-logs') or output.exists():
        raise ValueError('Use a new build-logs folder for bridge verification')
    data = json.loads(schema.read_text(encoding='utf-8'))
    sources = []
    for source in ('CHAMPION', 'CUSTOM'):
        for original in data[source]['items']:
            row = dict(original, bridgeIndex=len(sources))
            if row['normalizationRequiresReview'] or not row['knownEnumRanges']:
                raise ValueError('Unproved source fields: ' + row['source'] + ':' + row['sourceID'])
            sources.append(row)
    output.mkdir(parents=True)
    records = []
    for row in sources:
        basic = bytes.fromhex(row['normalizedBasic205Hex'])
        suit = bytes.fromhex(row['rawSuit112Hex'])
        drug = bytes.fromhex(row['normalizedDrug102Hex'])
        if len(suit) != 124 or len(drug) != 32:
            raise ValueError('Unsupported normalized native component size')
        record = struct.pack('<I', 0x104)
        for kind, version, block in ((1, 0x205, basic), (2, 0x112, suit), (3, 0x102, drug)):
            record += struct.pack('<III', kind, version, len(block)) + block
        records.append(record + struct.pack('<I', 0xedededed))
    plain = b'GLITEM\0' + bytes(121) + struct.pack('<II', 0x301, len(records)) + b''.join(records)
    decoder = byte_table('ARRAY_ITEM_VER301')
    encoder = bytes(decoder.index(i) for i in range(256))
    encoded = plain[:132] + plain[132:].translate(encoder)
    if encoded[132:].translate(decoder) != plain[132:]:
        raise ValueError('Bridge cipher roundtrip failed')
    bridge = output / 'Foreign-Armor-Bridge.isf'
    write_new(bridge, encoded)
    native = read_native(tool, bridge, output / 'Foreign-Armor-Native.jsonl', past=True)
    comparisons = 0
    for expected, actual in zip(sources, native):
        fields = ('main', 'sub', 'itemType', 'grade', 'classMask', 'schoolMask', 'levelMin', 'levelMax',
                  'requiredPA', 'requiredSA', 'requiredBright', 'requiredActivityPoint',
                  'requiredContributionPoint', 'requiredUserNum', 'flags', 'buyPrice', 'sellPrice',
                  'enabled', 'inventorySize', 'iconXY', 'iconTexture', 'nameKey', 'groupID', 'subID',
                  'fieldModel', 'wearingRight', 'wearingLeft', 'slot', 'defense', 'attackLow',
                  'attackHigh', 'hit', 'avoid', 'timeLimitSeconds')
        for field in fields:
            if expected[field] != actual[field]:
                raise ValueError('Native field changed: %s %s %s' % (expected['source'], expected['sourceID'], field))
            comparisons += 1
        if actual['requiredStats'] != [expected['requiredStats'][s] for s in ('POW', 'STR', 'SPI', 'DEX', 'INT', 'STA')]:
            raise ValueError('Native stat requirements changed')
        if actual['suit112Hex'] != expected['rawSuit112Hex'] or actual['drug102Hex'] != expected['normalizedDrug102Hex']:
            raise ValueError('Native combat/duration component bytes changed')
        if actual['effects'] != [expected['targetBodyEffect'], expected['targetEffect'], '', expected['selfBodyEffect']]:
            raise ValueError('Native basic effect mapping changed')
        comparisons += 4
    current = game / 'Data/Glogic/item.isf'
    current_native = read_native(tool, current, output / 'Current-Global-Items-Native.jsonl')
    fingerprints = {str(path): sha(path.read_bytes()) for path in
                    (current, game/'Data/Glogic/ItemStrTable.txt', game/'Data/Glogic/glogic.rcc')}
    write_new(output / 'Source-Armor-Records.json', json.dumps(sources, ensure_ascii=False, indent=2).encode('utf-8'))
    summary = dict(status='PASS', sourceItems=len(sources), currentItems=len(current_native),
                   nativeFieldComparisons=comparisons, combatAndDurationBytesPreserved=True,
                   noInventedBranchVariants=True, gameModified=False,
                   bridge=str(bridge), bridgeSHA256=sha(encoded), currentInputs=fingerprints,
                   schemaSource=str(schema), schemaSHA256=sha(schema.read_bytes()))
    write_new(output / 'Bridge-Verification.json', json.dumps(summary, indent=2).encode('utf-8'))
    return summary


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--schema', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--tool', type=Path, required=True)
    parser.add_argument('--game', type=Path, default=Path(r'D:\Global Ran\Global Ran 195'))
    args = parser.parse_args()
    print(json.dumps(build(args.schema, args.output, args.tool, args.game), indent=2))

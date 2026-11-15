"""Convert only the two audited INTER skill files into a separate Refresh-editor set."""
import hashlib
import json
import re
import struct
import subprocess
import sys
from pathlib import Path
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

sys.dont_write_bytecode = True
root = Path(__file__).resolve().parents[1]
source = Path(r'F:\RanOnline_INTEReSports')
audit = root / 'test-results/SkillCompatibility-INTEReSports-20261026-01'
build = root / 'build-temp/InterSkillConversion-20261026-01'
output = root / 'INTER-Skills-RefreshTools-20261026-01'
expected = {
    'skill.ssf': '75B3008E9E75DD0E820C21A77E50704D90492617ED8074B603160437D5038648',
    'SkillStrTable.txt': 'E1FA56DD7C82F1A5D5557474AF96848ED577D93D15BACAAAFAFCA968ACC34A9D'}

def sha(data):
    return hashlib.sha256(data).hexdigest().upper()

client = (source / 'MiniA.exe').read_bytes()
anchor = 0x5e0418
if client[anchor:anchor+4] != b'RXF2':
    raise ValueError('Audited client key location changed; re-audit required')
key = client[anchor+4:anchor+36]

def unwrap(name):
    raw = (source / 'Data/Glogic' / name).read_bytes()
    if sha(raw) != expected[name]:
        raise ValueError('Source changed since audit: ' + name)
    version, slot, domain, size = struct.unpack_from('<HBBI', raw, 4)
    if raw[:4] != b'RXF2' or (version, slot, domain, size) != (2, 0, 1, len(raw)-32):
        raise ValueError('Unsupported source wrapper')
    nonce = raw[16:28]
    confirmation = Cipher(algorithms.ChaCha20(key, bytes(4)+nonce), mode=None).encryptor().update(bytes(64))[:4]
    if confirmation != raw[28:32]:
        raise ValueError('Source key confirmation failed')
    plain = Cipher(algorithms.ChaCha20(key, struct.pack('<I', 1)+nonce), mode=None).decryptor().update(raw[32:])
    signature = hashlib.sha256(key+plain).digest()
    if (signature[:12], signature[12:16]) != (nonce, raw[12:16]):
        raise ValueError('Source authentication failed')
    return plain

def encode_table(symbol):
    for filename in ('ByteCryptDef.h', 'ByteCryptDefVer1.h', 'ByteCryptDefVer2.h'):
        text = (root / 'Lib_Engine/Common' / filename).read_text(encoding='latin1')
        match = re.search(r'\b'+symbol+r'\s*\[256\]\s*=\s*\{([^}]+)\}', text, re.S)
        if match:
            table = bytes(int(v, 16) for v in re.findall(r'0x[0-9a-fA-F]{2}\b', match[1]))
            if len(table) != 256 or len(set(table)) != 256:
                raise ValueError('Invalid native cipher table')
            return table
    raise ValueError('Native cipher table not found')

ssf = unwrap('skill.ssf')
if ssf[:8] != b'GLSKILL\0' or struct.unpack_from('<I', ssf, 128)[0] != 0x200:
    raise ValueError('Unexpected skill header')
old_table = encode_table('ARRAY_SKILL_VER2')
old_inverse = bytes(old_table.index(i) for i in range(256))
new_table = encode_table('ARRAY_SKILL_VER3')
new_inverse = bytes(new_table.index(i) for i in range(256))
plain_body = ssf[132:].translate(old_inverse)
if struct.unpack_from('<I', plain_body)[0] != 853:
    raise ValueError('Unexpected source skill count')
prior = (audit / 'inter-native-candidate-1.ssf').read_bytes()
if prior[:128] != ssf[:128] or prior[132:] != plain_body:
    raise ValueError('Source semantic bytes differ from native-audited payload')
converted_ssf = ssf[:132] + plain_body.translate(new_table)
if converted_ssf[132:].translate(new_inverse) != plain_body:
    raise ValueError('Skill conversion roundtrip failed')

strings = unwrap('SkillStrTable.txt')
if struct.unpack_from('<I', strings)[0] != 6 or (len(strings)-4) % 16:
    raise ValueError('Unexpected source string format')
material = client[0x5d9fb4:0x5d9fb4+32]
aes_key = bytes(((v ^ 0x21)+0x31) & 255 for v in material)
decoded = Cipher(algorithms.AES(aes_key), modes.ECB()).decryptor().update(strings[4:]).rstrip(b'\0')
if decoded != (audit / 'inter-strings-plain.bin').read_bytes():
    raise ValueError('Source strings differ from verified audit')

glogic = output / 'Data/Glogic'
output.mkdir(exist_ok=False)
glogic.mkdir(parents=True)
(glogic / 'skill.ssf').write_bytes(converted_ssf)
plain_strings = build / 'source-strings.bin'
plain_strings.write_bytes(decoded)
subprocess.run([str(build / 'EncodeStrings.exe'), str(plain_strings), str(glogic / 'SkillStrTable.txt')], check=True)
validation = output / 'Validation'
validation.mkdir()
for mode, filename, reference in (
        ('skills', 'skill.ssf', 'inter-skills.jsonl'),
        ('strings', 'SkillStrTable.txt', None)):
    process = subprocess.run([str(audit / 'Inspect.exe'), mode, str(glogic / filename)], capture_output=True, check=True)
    (validation / (mode+'.jsonl')).write_bytes(process.stdout)
    if process.stderr:
        raise ValueError('Unexpected native diagnostics: '+process.stderr.decode(errors='replace'))
    rows = [json.loads(line) for line in process.stdout.splitlines()]
    if reference:
        originals = [json.loads(line) for line in (audit / reference).read_bytes().splitlines()]
        if rows[0]['version'] != 0x200 or rows[0]['count'] != 853:
            raise ValueError('Invalid converted native header')
        if rows[1:] != originals[1:]:
            raise ValueError('Native skill semantics/block bounds differ after conversion')
        if rows[-1]['position'] != rows[-1]['size']:
            raise ValueError('Native skill reader did not reach exact EOF')
    else:
        restored = [r['line'].encode('latin1') for r in rows if r['type'] == 'string']
        actual_keys = {}
        for line in restored:
            parts = line.split(b'/', 1)[0].strip().split(b'\t')
            if re.fullmatch(rb'S[ND]_\d{3}_\d{3}', parts[0]):
                if parts[0] in actual_keys:
                    raise ValueError('Duplicate source string key')
                actual_keys[parts[0]] = parts[1] if len(parts) > 1 else b''
        if len([k for k in actual_keys if k.startswith(b'SN_')]) != 818:
            raise ValueError('Native name table content mismatch')

for name, digest in expected.items():
    if sha((source / 'Data/Glogic' / name).read_bytes()) != digest:
        raise ValueError('Original file changed')
manifest = {
    'purpose': 'Open the original INTER skill content in Refresh tools; no skill balancing/content merge.',
    'sourceHashes': expected, 'skills': 853, 'nameRows': 818,
    'outputSkillVersion': '0x200', 'outputStringVersion': 9,
    'skillSemanticBytesPreserved': True, 'nativeSkillReadAndExactEOF': True,
    'nativeStringLinesMatchSource': True, 'originalFilesUnchanged': True,
    'guiEditorTested': False, 'gameplayTested': False,
    'files': [{'path': str(p.relative_to(output)), 'size': p.stat().st_size, 'sha256': sha(p.read_bytes())}
              for p in sorted(glogic.iterdir())]}
(output / 'Conversion.json').write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding='utf-8')
print(json.dumps(manifest, ensure_ascii=False, indent=2))

"""Read-only identity/cipher discovery for the two user-selected skill assets."""
import hashlib, json, re, struct, sys, zipfile
from pathlib import Path
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms
sys.dont_write_bytecode = True
root = Path(r'F:\srcuf64bit')
source = Path(r'F:\RanOnline_INTEReSports\Data\Glogic')
stage = Path(r'C:\Users\admin\AppData\Local\Temp\ran-inter-decrypt-444f83bc8d56402da7a8afbef289e6ec\stage')
out = root / 'test-results/SkillCompatibility-INTEReSports-20261026-01'
payload = (stage / '012721.payload').read_bytes()
expected = {'skill.ssf': ('012721.payload', '90a9e917281257f3b15e237d3037825cfd8aa65e195ba92d9af7434035f18031'),
            'SkillStrTable.txt': ('012722.payload', 'e04b5ca5270121f084f8dcabba8a05fc8ed7fc578764454b5e95605f6182c118')}
exe = (source.parents[1] / 'MiniA.exe').read_bytes()
probe=(source/'skill.ssf').read_bytes();keys=[]
for filename in ('MiniA.exe','minia.TMP','minia1.TMP'):
    image=(source.parents[1]/filename).read_bytes();start=0
    while True:
        magic=image.find(b'RXF2',start)
        if magic<0: break
        start=magic+4;candidate=image[magic+4:magic+36]
        if len(candidate)==32:
            confirmation=Cipher(algorithms.ChaCha20(candidate,bytes(4)+probe[16:28]),mode=None).encryptor().update(bytes(64))[:4]
            if confirmation==probe[28:32]:keys.append(candidate);print('AUTHENTICATED_KEY_LOCATION',filename,hex(magic),'key-not-exported')
if not keys or len(set(keys))!=1:raise ValueError('No unique authenticated RXF2 key in supplied client images')
key=keys[0]
for name, (cache, digest) in expected.items():
    raw = (source / name).read_bytes()
    version, slot, domain, size = struct.unpack_from('<HBBI', raw, 4)
    if raw[:4] != b'RXF2' or version != 2 or slot != 0 or size != len(raw)-32:
        raise ValueError('Unsupported wrapper')
    nonce=raw[16:28]
    tag=Cipher(algorithms.ChaCha20(key,bytes(4)+nonce),mode=None).encryptor().update(bytes(64))[:4]
    if tag != raw[28:32]: raise ValueError('RXF2 key confirmation failed')
    plain=Cipher(algorithms.ChaCha20(key,struct.pack('<I',1)+nonce),mode=None).decryptor().update(raw[32:])
    authenticated=hashlib.sha256(key+plain).digest()
    if authenticated[:12]!=nonce or authenticated[12:16]!=raw[12:16]: raise ValueError('RXF2 content authentication failed')
    if plain != (stage/cache).read_bytes() or hashlib.sha256(plain).hexdigest()!=digest:
        raise ValueError('Historical decode differs from the current supplied file')
    (out / ('inter-unwrapped-'+name)).write_bytes(plain)
    print('VERIFIED_WRAPPER_DECODE', name, len(raw), len(plain), digest, 'authenticated=True')

def eligible(table):
    if len(table) != 256 or len(set(table)) != 256: return None
    if table[0]!=payload[141] or table[1]!=payload[140]: return None
    inverse = bytes(table.index(i) for i in range(256))
    first = payload[132:152].translate(inverse)
    count, version, kind, basic, size = struct.unpack('<5I', first)
    if 0 < count <= 10000 and version == 0x100 and kind == 1 and 0x100 <= basic <= 0x120 and 40 <= size <= 256:
        return inverse, (count, version, kind, basic, size)
    return None

matches = []
for filename in ('ByteCryptDef.h', 'ByteCryptDefVer1.h', 'ByteCryptDefVer2.h'):
    text = (root / 'Lib_Engine/Common' / filename).read_text(encoding='latin1')
    for m in re.finditer(r'\b(ARRAY_\w+)\s*\[256\]\s*=\s*\{([^}]+)\}', text, re.S):
        table = bytes(int(v, 16) for v in re.findall(r'0x[0-9a-fA-F]{2}\b', m[2]))
        result = eligible(table)
        if result: matches.append((filename+':'+m[1], table, result))
if not matches:
    # Inspect only the user-selected client's on-disk lookup tables, without
    # executing it. A full native parse and byte roundtrip must still confirm.
    exe = (source.parents[1] / 'MiniA.exe').read_bytes()
    counts = [0]*256; distinct = 0
    for i, v in enumerate(exe):
        if counts[v] == 0: distinct += 1
        counts[v] += 1
        if i >= 256:
            old = exe[i-256]; counts[old] -= 1
            if counts[old] == 0: distinct -= 1
        if i >= 255 and distinct == 256:
            table = exe[i-255:i+1]; result = eligible(table)
            if result: matches.append(('MiniA.exe file offset '+hex(i-255), table, result))
for location, table, (inverse, details) in matches:
    print('CIPHER_CANDIDATE', location, details)
    decoded = payload[:132]+payload[132:].translate(inverse)
    if decoded[132:].translate(table) != payload[132:]: raise ValueError('Roundtrip mismatch')
    target = out / ('inter-native-candidate-'+str(matches.index((location,table,(inverse,details))))+'.ssf')
    # Native outer VERSION0x100 uses no byte encryption. Preserve semantic
    # records verbatim; this is a staged inspection candidate, not deployment.
    decoded = decoded[:128]+struct.pack('<I', 0x100)+decoded[132:]
    target.write_bytes(decoded)
    print('STAGED_NATIVE_PARSE_CANDIDATE', target)
print('CANDIDATES',len(matches))

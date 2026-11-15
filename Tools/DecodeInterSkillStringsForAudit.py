"""Stage only the supplied skill-name table using verified client AES material."""
import hashlib, re, struct, sys
from pathlib import Path
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
root=Path(r'F:\srcuf64bit');out=root/'test-results/SkillCompatibility-INTEReSports-20261026-01'
client=Path(r'F:\RanOnline_INTEReSports\MiniA.exe').read_bytes()
data=(out/'inter-unwrapped-SkillStrTable.txt').read_bytes()
if struct.unpack_from('<I',data)[0]!=6 or (len(data)-4)%16:raise ValueError('Unexpected string encryption')
delta=client.find(b'RXF2')-0x5FD958
matches=[];seen=set();candidates=[(at,client[at:at+32]) for at in (6255852,6255852+delta)]
# Native version-key material is stored in client literals. Inspect only
# printable on-disk literals; validate against hundreds of structured IDs.
anchor=client.find(b'RXF2');begin=max(0,anchor-0x10000);end=min(len(client),anchor+0x10000)
for m in re.finditer(rb'[\x20-\x7e]{16,64}\x00',client[begin:end]):
    at=begin+m.start()
    candidates.append((at,client[at:at+32]))
    candidates.append((at,m[0][:-1][:32].ljust(32,b'\x00')))
if len(candidates)>20000:raise ValueError('Static literal budget exceeded')
for at,material in candidates:
    if len(material)!=32:continue
    key=bytes(((v^0x21)+0x31)&255 for v in material)
    if key in seen:continue
    seen.add(key)
    first=Cipher(algorithms.AES(key),modes.ECB()).decryptor().update(data[4:2052])
    if len(re.findall(rb'SN_\d{3}_\d{3}',first))<3:continue
    decoded=Cipher(algorithms.AES(key),modes.ECB()).decryptor().update(data[4:]).rstrip(b'\x00')
    rows=re.findall(rb'(?m)^\s*SN_\d{3}_\d{3}\s+[^\r\n]+',decoded)
    if len(rows)>100:matches.append((at,decoded,len(rows)))
if len(matches)!=1:raise ValueError('No unique verified source AES material; table remains unresolved')
at,plain,count=matches[0]
(out/'inter-strings-plain.bin').write_bytes(plain)
print('VERIFIED_AES_SKILL_STRINGS', 'material-file-offset='+hex(at),'name-rows='+str(count),'sha256='+hashlib.sha256(plain).hexdigest(),'key-not-exported')

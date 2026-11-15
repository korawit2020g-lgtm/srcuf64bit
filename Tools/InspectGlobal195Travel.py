"""Read only the Global195 maps, transit definitions and level conditions."""
import hashlib
import importlib.util
import json
import struct
import subprocess
import sys
import zipfile
from pathlib import Path
sys.dont_write_bytecode = True
root = Path(r'D:\Global Ran\Global Ran 195')
workspace = Path(__file__).resolve().parents[1]
stage = workspace / 'test-results/Global195-20261028-01'
stage.mkdir(parents=True, exist_ok=True)
spec = importlib.util.spec_from_file_location('global195_native_layout', r'D:\srcuf\Tools\InspectGlobalRan195.py')
native = importlib.util.module_from_spec(spec)
spec.loader.exec_module(native)
from InspectItemAssetLinks import table

def native_text(path):
    process = subprocess.run([str(workspace/'test-results/SkillCompatibility-INTEReSports-20261026-01/Inspect.exe'),
                              'strings', str(path)], capture_output=True, check=True)
    if process.stderr: raise ValueError('Native text diagnostics')
    lines = [json.loads(s)['line'].encode('latin1') for s in process.stdout.splitlines()]
    return b'\r\n'.join(lines).rstrip(b'\0')

def outer(raw, magic):
    if raw.startswith(magic): return raw, None
    for en, en2 in ((4561237,12656634),(548848,659865)):
        xor, add = en & 255, (en ^ en2) & 255
        decoded = bytes((((b-add)&255)^xor) for b in raw)
        if decoded.startswith(magic):
            assert bytes((((b^xor)+add)&255) for b in decoded) == raw
            return decoded, (xor, add)
    raise ValueError('Unknown archive entry outer encoding')

def level(raw):
    encoded, crypt = outer(raw, b'glmap\0')
    version = struct.unpack_from('<I', encoded, 128)[0]
    symbols={0x103:'ARRAY_OLD',0x104:'ARRAY_OLD',0x105:'ARRAY_OLD',
             0x200:'ARRAY_LEVEL_VAR1',0x201:'ARRAY_LEVEL_VER3',0x301:'ARRAY_LEVEL_VER301',0x401:'ARRAY_LEVEL_VER401'}
    if version not in symbols: raise ValueError('Level version '+hex(version))
    symbol=symbols[version]
    decoded = encoded[:132] + encoded[132:].translate(table(symbol))
    head_version, head_size = struct.unpack_from('<II', decoded, 132)
    if head_version not in (0x101,0x102) or not 0 < head_size < 65536:
        raise ValueError('Level head bounds')
    requirement = 140 + head_size
    req_version, req_size = struct.unpack_from('<II', decoded, requirement)
    layouts={0x101:(39,19,15),0x102:(41,21,17),0x103:(41,8,12),0x200:(57,8,12)}
    if req_version not in layouts or layouts[req_version][0]!=req_size: raise ValueError('Level requirement layout')
    _,act_offset,com_offset=layouts[req_version]
    act_pos,com_pos=requirement+8+act_offset,requirement+8+com_offset
    act,complete=struct.unpack_from('<I',decoded,act_pos)[0],struct.unpack_from('<I',decoded,com_pos)[0]
    gate_block=gate_size=None
    if version>=0x200:
        schedule = requirement + 8 + req_size
        schedule_size = struct.unpack_from('<I', decoded, schedule)[0]
        gate_block = schedule + 4 + schedule_size
        gate_size = struct.unpack_from('<I', decoded, gate_block)[0]
        if not 0 <= gate_size <= len(decoded)-gate_block-4: raise ValueError('Gate block bounds')
    return {'decoded':decoded, 'outer':crypt, 'requirement':requirement,'symbol':symbol,
            'activePos':act_pos,'completedPos':com_pos,
            'activeQuest':act,'completedQuest':complete,'gateBlock':gate_block,'gateSize':gate_size}

def main():
    _, _, maps = native.maps((root/'Data/Glogic/mapslist.mst').read_bytes())
    selected = [m for m in maps if m['id'] in ([27,0],[28,0],[29,0],[46,0])]
    for m in selected: print('TARGET_MAP', json.dumps({k:m[k] for k in ('id','name','file','used')}, ensure_ascii=False))
    for name in ('busstation.ini','Busmain.ini'):
        value = native_text(root/'Data/Glogic'/name)
        if b'STATION' not in value: raise ValueError('Transit text decode failed')
        (stage/(name+'.plain')).write_bytes(value)
        print('TRANSIT',name,'decoded-bytes',len(value))
    levels = []
    missing = []
    with zipfile.ZipFile(root/'Data/Glogic/Level/Level.rcc') as archive:
        lookup={Path(n.replace('\\','/')).name.lower():n for n in archive.namelist()}
        for filename in sorted(set(m['file'] for m in maps)):
            if filename.lower() not in lookup:
                loose=root/'Data/Glogic/Level'/filename
                if not loose.exists():
                    if any(m['used'] and m['file'].lower()==filename.lower() for m in maps):
                        raise ValueError('Enabled level absent: '+filename)
                    missing.append(filename)
                    continue
                entry=filename
                raw=loose.read_bytes()
            else:
                entry=lookup[filename.lower()]
                raw=archive.read(entry)
            try: data=level(raw)
            except Exception as exc: raise ValueError('Configured archive level failed: '+filename) from exc
            levels.append({k:v for k,v in data.items() if k!='decoded'}|{'file':entry})
            if any(m['file'].lower()==filename.lower() for m in selected):
                at=data['gateBlock']+4
                print('TARGET_GATE_BLOCK',filename,'size',data['gateSize'],'prefix',data['decoded'][at:at+16].hex())
    print('LEVELS',len(levels),'QUEST_RESTRICTED',sum(r['activeQuest']!=0xffffffff or r['completedQuest']!=0xffffffff for r in levels))
    (stage/'travel-audit.json').write_text(json.dumps({'targetMaps':selected,'levels':levels,'missingDisabledMaps':missing},ensure_ascii=False,indent=2),encoding='utf-8')
if __name__=='__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()

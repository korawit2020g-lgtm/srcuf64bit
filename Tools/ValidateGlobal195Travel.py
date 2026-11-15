"""Validate staged level restrictions and existing bus arrival gates."""
import json
import math
import re
import struct
import sys
import zipfile
from pathlib import Path
sys.dont_write_bytecode=True
import InspectGlobal195Travel as n
root=n.root
package=n.workspace/'Global195-Update-20261028-01'
manifest=json.loads((package/'DataChanges.json').read_text(encoding='utf-8'))
maps=n.native.maps((root/'Data/Glogic/mapslist.mst').read_bytes())[2]
archive_path=package/'Data/Glogic/Level/level.rcc'

def gates(record):
    raw=record['decoded'];p=record['gateBlock']+4;end=p+record['gateSize'];rows={}
    while True:
        if p+4>end:raise ValueError('Gate list bounds')
        exists=struct.unpack_from('<I',raw,p)[0];p+=4
        if exists==0:break
        if exists!=1:raise ValueError('Invalid gate-list marker')
        version,size=struct.unpack_from('<II',raw,p);p+=8
        base={0x101:120,0x102:736}.get(version)
        if base is None:raise ValueError('Gate version needs review: '+hex(version))
        gate,flags,count=struct.unpack_from('<III',raw,p+68)
        actual=base+count*12
        if actual!=size-4 or actual>end-p:raise ValueError('Gate native layout mismatch')
        positions=[struct.unpack_from('<fff',raw,p+base+i*12) for i in range(count)]
        if any(not all(math.isfinite(v) and abs(v)<100000 for v in xyz) for xyz in positions):
            raise ValueError('Invalid gate arrival point')
        if gate in rows:raise ValueError('Duplicate gate ID')
        rows[gate]={'flags':flags,'arrivals':count}
        p+=actual
    if p!=end:raise ValueError('Gate list did not consume its whole block')
    return rows

station_text=n.native_text(root/'Data/Glogic/busstation.ini')
registered={}
for line in station_text.splitlines():
    if not re.match(rb'\s*STATION\s*=',line,re.I):continue
    fields=re.findall(rb'\[([^]]*)\]',line)
    if len(fields)!=6 or int(fields[0])!=1:continue
    registered[int(fields[1])]={'map':[int(s) for s in fields[2].split(b',')], 'gate':int(fields[3])}
bus_text=n.native_text(package/'Data/Glogic/Busmain.ini')
assert all(any(re.match(rb'\s*Statin_Info\s*=',line,re.I) and
               int(line.split(b'=',1)[1].split(b',')[3])==row['link']
               for line in bus_text.splitlines()) for row in manifest['details']['busStops'])
checked=[]
for row in manifest['details']['busStops']:
    station=registered[row['link']]
    if station['map']!=row['map']:raise ValueError('Bus link maps disagree')
    map_row=next(m for m in maps if m['id']==row['map'])
    if not map_row['used']:raise ValueError('Bus destination disabled')
    level_path=root/'Data/Glogic/Level'/map_row['file']
    staged=package/'Data/Glogic/Level'/map_row['file']
    record=n.level((staged if staged.exists() else level_path).read_bytes())
    arrival=gates(record).get(station['gate'])
    if not arrival or not arrival['flags']&1 or not arrival['arrivals']:
        raise ValueError('Bus destination has no inbound arrival gate')
    checked.append({'map':row['map'],'link':row['link'],'gate':station['gate'],**arrival})

with zipfile.ZipFile(archive_path) as archive:
    lookup={Path(s.replace('\\','/')).name.lower():s for s in archive.namelist()}
    archive_count=loose_count=0
    for name in sorted(set(m['file'].lower() for m in maps)):
        if name in lookup:
            record=n.level(archive.read(lookup[name]))
            if record['activeQuest']!=0xffffffff or record['completedQuest']!=0xffffffff:
                raise ValueError('Archive quest restriction remains: '+name)
            archive_count+=1
        loose=root/'Data/Glogic/Level'/name
        staged=package/'Data/Glogic/Level'/name
        if loose.exists():
            record=n.level((staged if staged.exists() else loose).read_bytes())
            if record['activeQuest']!=0xffffffff or record['completedQuest']!=0xffffffff:
                raise ValueError('Loose quest restriction remains: '+name)
            loose_count+=1
result={'busArrivalGates':checked,'configuredArchiveLevelsChecked':archive_count,
        'configuredLooseLevelsChecked':loose_count,'remainingQuestRestrictions':0,
        'questOnlyByteChanges':manifest['allNonQuestLevelBytesPreserved'],
        'gameplayTested':False}
(package/'TravelValidation.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(result,ensure_ascii=False,indent=2))

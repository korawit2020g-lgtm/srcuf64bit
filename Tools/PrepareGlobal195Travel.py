"""Stage exact bus-list and quest-only level changes, never write live game data."""
import hashlib
import json
import re
import struct
import subprocess
import sys
import zipfile
from pathlib import Path
sys.dont_write_bytecode=True
import InspectGlobal195Travel as native
root=native.root
workspace=native.workspace
package=workspace/'Global195-Update-20261028-01'
package.mkdir(exist_ok=True)
inputs={}
files=[]
details={'busStops':[],'looseQuestChanges':[],'archiveQuestChanges':[]}

def sha(data): return hashlib.sha256(data).hexdigest().upper()
def original(path):
    data=path.read_bytes()
    inputs[str(path.relative_to(root))]=sha(data)
    return data
def stage(relative,data):
    path=package/relative
    if path.exists() and path.read_bytes()!=data: raise ValueError('Staged output differs: '+str(path))
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(data)
    files.append({'path':str(relative),'bytes':len(data),'sha256':sha(data)})
def encode(data,symbol):
    inverse=native.table(symbol)
    forward=bytes(inverse.index(i) for i in range(256))
    return data[:132]+data[132:].translate(forward)
def pack_outer(data,crypt):
    if crypt is None:return data
    xor,add=crypt
    return data.translate(bytes((((i^xor)+add)&255) for i in range(256)))

class OriginalNameInfo(zipfile.ZipInfo):
    def _encodeFilenameFlags(self):
        return self.originalRawName,self.flag_bits|self.originalNameFlag

def original_info(info,raw_name):
    result=OriginalNameInfo(info.filename,info.date_time)
    for attribute in zipfile.ZipInfo.__slots__:
        if hasattr(info,attribute):setattr(result,attribute,getattr(info,attribute))
    result.originalNameFlag=info.flag_bits&0x800
    result.originalRawName=raw_name
    return result

def local_name(stream,info):
    stream.seek(info.header_offset)
    header=stream.read(30)
    if header[:4]!=b'PK\x03\x04':raise ValueError('Invalid local ZIP header')
    length=struct.unpack_from('<H',header,26)[0]
    return stream.read(length)

def clear_quests(raw,label):
    record=native.level(raw)
    if record['activeQuest']==record['completedQuest']==0xffffffff:return raw,None
    before=record['decoded']
    changed=bytearray(before)
    for at in (record['activePos'],record['completedPos']):struct.pack_into('<I',changed,at,0xffffffff)
    allowed=set(range(record['activePos'],record['activePos']+4))|set(range(record['completedPos'],record['completedPos']+4))
    differences=[i for i,(a,b) in enumerate(zip(before,changed)) if a!=b]
    if not differences or not set(differences)<=allowed:raise ValueError('Non-quest bytes changed')
    output=pack_outer(encode(bytes(changed),record['symbol']),record['outer'])
    checked=native.level(output)
    if checked['decoded']!=bytes(changed) or checked['activeQuest']!=0xffffffff or checked['completedQuest']!=0xffffffff:
        raise ValueError('Native-layout quest verification failed')
    if len(output)!=len(raw) or any(raw[i]!=output[i] for i in range(len(raw)) if i not in allowed):
        raise ValueError('Transport changed bytes outside quest fields')
    return output,{'file':label,'activeBefore':record['activeQuest'],'completedBefore':record['completedQuest'],
                   'changedByteOffsets':differences,'allOtherBytesPreserved':True}

def rewrite_archive(relative,replacements):
    path=root/relative
    source=original(path)
    destination=package/relative
    destination.parent.mkdir(parents=True,exist_ok=True)
    if destination.exists():raise ValueError('Archive output already exists')
    with zipfile.ZipFile(path) as source_zip,zipfile.ZipFile(destination,'x') as target_zip:
        names=source_zip.namelist()
        if len(names)!=len(set(names)):raise ValueError('Duplicate archive entries')
        if not set(replacements)<=set(names):raise ValueError('Replacement entry absent')
        target_zip.comment=source_zip.comment
        for info in source_zip.infolist():
            payload=replacements.get(info.filename,source_zip.read(info))
            raw_name=local_name(source_zip.fp,info)
            target_zip.writestr(original_info(info,raw_name),payload)
    with zipfile.ZipFile(path) as old,zipfile.ZipFile(destination) as new:
        if old.namelist()!=new.namelist() or new.testzip() is not None:raise ValueError('Archive structure validation failed')
        for name in old.namelist():
            if new.read(name)!=replacements.get(name,old.read(name)):raise ValueError('Unexpected archive payload change')
        with path.open('rb') as a,destination.open('rb') as b:
            if any(local_name(a,i)!=local_name(b,j) for i,j in zip(old.infolist(),new.infolist())):
                raise ValueError('Raw archive filename bytes changed')
    files.append({'path':str(relative),'bytes':destination.stat().st_size,'sha256':sha(destination.read_bytes())})

maps_raw=original(root/'Data/Glogic/mapslist.mst')
maps=native.native.maps(maps_raw)[2]
level_names={m['file'].lower() for m in maps}
for filename in sorted(level_names):
    path=root/'Data/Glogic/Level'/filename
    if not path.exists():continue
    before=original(path)
    after,change=clear_quests(before,filename)
    if change:
        stage(Path('Data/Glogic/Level')/path.name,after)
        details['looseQuestChanges'].append(change)
level_archive=root/'Data/Glogic/Level/level.rcc'
level_replacements={}
with zipfile.ZipFile(level_archive) as archive:
    for name in archive.namelist():
        if Path(name.replace('\\','/')).name.lower() not in level_names:continue
        after,change=clear_quests(archive.read(name),name)
        if change:
            level_replacements[name]=after
            details['archiveQuestChanges'].append(change)
if level_replacements:rewrite_archive(Path('Data/Glogic/Level/level.rcc'),level_replacements)

bus_path=root/'Data/Glogic/Busmain.ini'
original(bus_path)
plain=native.native_text(bus_path)
wanted={19,38,39,40,41}
lines=plain.splitlines()
for i,line in enumerate(lines):
    match=re.match(rb'(\s*)//(Statin_Info\s*=\s*)(.*)',line,re.I)
    if not match:continue
    fields=[v.strip() for v in match[3].split(b',')]
    if len(fields)!=6:raise ValueError('Invalid commented bus row')
    if int(fields[3]) not in wanted:continue
    lines[i]=match[1]+match[2]+match[3]
    details['busStops'].append({'map':[int(fields[0]),int(fields[1])],'link':int(fields[3]),
                                'name':fields[4].decode('cp874'),'stop':fields[5].decode('cp874')})
if {r['link'] for r in details['busStops']}!=wanted:raise ValueError('Expected original bus destinations not found')
bus_plain=workspace/'test-results/Global195-20261028-01/Busmain-enabled.plain'
bus_plain.write_bytes(b'\r\n'.join(lines)+b'\r\n')
bus_output=package/'Data/Glogic/Busmain.ini'
bus_output.parent.mkdir(parents=True,exist_ok=True)
subprocess.run([str(workspace/'build-temp/InterSkillConversion-20261026-01/EncodeStrings.exe'),str(bus_plain),str(bus_output)],check=True)
checked=native.native_text(bus_output)
for row in details['busStops']:
    if not any(re.match(rb'\s*Statin_Info\s*=',s,re.I) and int(s.split(b'=',1)[1].split(b',')[3])==row['link'] for s in checked.splitlines()):
        raise ValueError('Enabled bus destination absent after native decoding')
files.append({'path':str(bus_output.relative_to(package)),'bytes':bus_output.stat().st_size,'sha256':sha(bus_output.read_bytes())})
with zipfile.ZipFile(root/'Data/Glogic/glogic.rcc') as archive:
    entries=[n for n in archive.namelist() if Path(n.replace('\\','/')).name.lower()=='busmain.ini']
    if len(entries)!=1:raise ValueError('Bus main archive entry ambiguous')
    _,crypt=native.outer(archive.read(entries[0]),struct.pack('<I',9))
    bus_replacement={entries[0]:pack_outer(bus_output.read_bytes(),crypt)}
rewrite_archive(Path('Data/Glogic/glogic.rcc'),bus_replacement)

for relative,digest in inputs.items():
    if sha((root/relative).read_bytes())!=digest:raise ValueError('Input changed while staging')
manifest={'target':str(root),'inputs':inputs,'files':files,'details':details,
          'originalGameFilesModified':False,'allNonQuestLevelBytesPreserved':True,
          'busUsesExistingRegisteredStops':True,'gameplayTested':False}
(package/'DataChanges.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps({'stage':str(package),'looseQuestMapsChanged':len(details['looseQuestChanges']),
                 'archiveQuestMapsChanged':len(details['archiveQuestChanges']),'busStops':details['busStops'],
                 'stagedFiles':len(files)},ensure_ascii=False,indent=2))

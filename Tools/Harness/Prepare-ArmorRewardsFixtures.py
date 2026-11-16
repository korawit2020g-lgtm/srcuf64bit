"""Extract small, portable native fixtures from a reviewed armor-reward snapshot.

This authoring command is optional. The main test harness reads the committed
fixtures directly and does not invoke Python, a game installation, or SQL.
"""
import argparse
import collections
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import struct
import sys
import zipfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'Tools'))
from PrepareGlobal260Progression import byte_table, outer
from PrepareGlobal260Content import item_records
from PrepareGlobal260ItemsMix import mix_records

FIXTURE = ROOT/'Tests/Fixtures/ArmorRewards'
QUEST_NAMES = ('global260-9011.qst', 'global260-9012.qst')
CROW_IDS = {(65,30),(48,13),(48,15),(48,16),(48,22),(48,23)}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def relative(value):
    name = str(value).replace('\\', '/')
    path = PurePosixPath(name)
    require(bool(name) and not path.is_absolute() and
            all(x not in ('.','..') and ':' not in x for x in path.parts), 'Unsafe fixture relative path')
    return path.as_posix()


def read_regular(path):
    require(path.is_file() and not path.is_symlink(), 'Expected ordinary source file: '+path.name)
    return path.read_bytes()


def encode(plain, table):
    inverse = bytes(table.index(i) for i in range(256))
    return plain[:132]+plain[132:].translate(inverse)


def archive(payloads):
    target = io.BytesIO()
    with zipfile.ZipFile(target, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, raw in sorted(payloads.items()):
            entry = zipfile.ZipInfo(relative(name), (2026,11,16,0,0,0))
            entry.compress_type = zipfile.ZIP_DEFLATED
            entry.create_system = 0
            entry.external_attr = 0x20
            z.writestr(entry, raw)
    raw = target.getvalue()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        require(z.testzip() is None and set(z.namelist())==set(payloads), 'Fixture archive integrity')
        require(all(z.read(name)==value for name,value in payloads.items()), 'Fixture archive member bytes')
    return raw


def parse_crow(body):
    """Crow301 records, including the variable GEN200 serialized strings.

    GEN's advertised length is sizeof(SCROWGEN), not its serialized length.
    No component or per-record byte is rewritten when extracting fixtures.
    """
    def u32(pos):
        require(pos+4<=len(body), 'Crow integer outside input')
        return struct.unpack_from('<I', body, pos)[0]
    def string(pos):
        size = u32(pos)
        require(0<size<65536 and pos+4+size<=len(body), 'Crow string outside input')
        value=body[pos+4:pos+4+size]
        require(value[-1:]==b'\0' and b'\0' not in value[:-1], 'Crow native string terminator')
        return value[:-1],pos+4+size
    require(len(body)>=8, 'Crow prefix missing')
    version,count=struct.unpack_from('<II',body)
    require(version==0x301, 'Unsupported Crow stream version')
    pos=8; records={}
    for _ in range(count):
        start=pos
        require(u32(pos)==0x101, 'Unsupported Crow record version')
        pos+=4; identity=None; files=None; seen=[]
        while True:
            tag=u32(pos);pos+=4
            if tag==0xedededed:
                break
            require(tag in (1,2,3,4) and tag not in seen, 'Unexpected Crow component')
            seen.append(tag)
            component,size=struct.unpack_from('<II',body,pos);pos+=8
            if tag==1:
                identity=struct.unpack_from('<HH',body,pos);pos+=size
            elif tag==3:
                require(component==0x200, 'Unsupported Crow generation component')
                pos+=12
                _,pos=string(pos)
                files,pos=string(pos)
                pos+=6
            else:
                pos+=size
            require(pos<=len(body), 'Crow component exceeds stream')
        require(seen==[1,2,3,4] and identity is not None and files is not None,
                'Incomplete Crow record')
        require(identity not in records, 'Duplicate Crow identity')
        records[identity]=(start,pos,files)
    require(pos==len(body) and len(records)==count, 'Crow record count/EOF mismatch')
    return records


def generate(snapshot, contracts, quest_archive, label):
    snapshot,contracts=snapshot.resolve(),contracts.resolve()
    source_paths={
        'Data/Glogic/item.isf':snapshot/'Data/Glogic/item.isf',
        'Data/Glogic/crow.mnsf':snapshot/'Data/Glogic/crow.mnsf',
        'Data/Glogic/ItemMix.ims':snapshot/'Data/Glogic/ItemMix.ims',
        'Data/Glogic/glogic.rcc':snapshot/'Data/Glogic/glogic.rcc',
        'Data/glogicserver/glogicserver.rcc':snapshot/'Data/glogicserver/glogicserver.rcc',
        'Data/Glogic/Quest/Quest.rcc':quest_archive.resolve(),
        'Contracts/CrowBindings.tsv':contracts/'CrowBindings.tsv',
        'Contracts/GenPools.tsv':contracts/'GenPools.tsv',
    }
    sources={name:read_regular(path) for name,path in source_paths.items()}
    source_hashes={name:sha(value) for name,value in sources.items()}
    bindings={}
    for line in sources['Contracts/CrowBindings.tsv'].decode('ascii').splitlines():
        main,sub,names=line.split('\t')
        identity=(int(main),int(sub))
        require(identity not in bindings and names.endswith(';'), 'Crow contract uniqueness/terminator')
        members=names.split(';')[:-1]
        require(0<len(members)<=10 and len(set(members))==len(members), 'Crow native generation list bounds')
        require(all(relative(n)==n and '/' not in n and not any(c.isspace() for c in n) for n in members),
                'Native generation filenames must be unambiguous basenames')
        bindings[identity]=(names,members)
    require(set(bindings)==CROW_IDS, 'Expected the reviewed six Crow bindings')
    direct_ids=set(); pools=set()
    for line in sources['Contracts/GenPools.tsv'].decode('ascii').splitlines():
        name,rate,count,kind,main,sub,weight=line.split('\t')
        require(kind=='item' and int(count)==1 and float(weight)==5.0, 'Expected reviewed direct armor pools')
        require(0<float(rate)<=100, 'Generation percent outside native bounds')
        direct_ids.add((int(main),int(sub)));pools.add(name)
    require(len(pools)==7 and len(direct_ids)==120, 'Reviewed seven pools/six unique equipment stages')
    plain,table,recipes=mix_records(sources['Data/Glogic/ItemMix.ims'])
    expected_keys=set(range(8))|set(range(370,686))
    require(set(recipes)==expected_keys, 'Expected all eight legacy and316 managed recipes')
    required={(950,260),(950,261),(950,262),(950,264)}|direct_ids
    signatures=[]
    for key,(record,signature) in recipes.items():
        signatures.append(signature)
        main,sub,quantity=struct.unpack_from('<HHB',record,53)
        require(quantity>0, 'Recipe output must have positive quantity')
        required.add((main,sub))
        for i in range(5):
            main,sub,quantity=struct.unpack_from('<HHB',record,8+i*9)
            if quantity:
                require((main,sub)!=(65535,65535), 'Nonempty false recipe input')
                required.add((main,sub))
    aliases=len(signatures)-len(set(signatures))
    require(aliases==7, 'Only the reviewed seven legacy ingredient aliases are retained')
    item_plain,item_table,item_map=item_records(sources['Data/Glogic/item.isf'])
    require(required<=set(item_map), 'Required native item definition is missing')
    chosen=[]; item_proof=[]
    for identity,(start,end,blocks) in item_map.items():
        if identity not in required:
            continue
        chosen.append(item_plain[start:end])
        item_proof.append(dict(id=list(identity),recordSHA256=sha(item_plain[start:end])))
    reduced_items=encode(item_plain[:132]+struct.pack('<I',len(chosen))+b''.join(chosen),item_table)
    reduced_plain,_,reduced_map=item_records(reduced_items)
    require(set(reduced_map)==required, 'Reduced native item identities changed')
    for identity,(start,end,_) in reduced_map.items():
        original_start,original_end,_=item_map[identity]
        require(reduced_plain[start:end]==item_plain[original_start:original_end], 'Item record bytes changed')
        require(reduced_items[start:end]==sources['Data/Glogic/item.isf'][original_start:original_end],
                'Encoded item record bytes changed')
    for sub,spec in ((260,9001),(261,9002),(262,9003)):
        _,_,blocks=item_map[950,sub]
        version,pos,size=blocks[6]
        require(version==0x200 and size==16, 'Unexpected material generation layout')
        actual,_,_,enabled=struct.unpack_from('<IIII',item_plain,pos)
        require(actual==spec and enabled==1, 'Material native generation group is not enabled')
    crow_raw=sources['Data/Glogic/crow.mnsf']
    require(crow_raw.startswith(b'GLCROW\0') and struct.unpack_from('<I',crow_raw,128)[0]==0x301,
            'Unexpected Crow header')
    crow_table=byte_table('ARRAY_CROW_VER301')
    crow_plain=crow_raw[132:].translate(crow_table)
    crow_map=parse_crow(crow_plain); chosen=[];crow_proof=[]
    for identity,(start,end,names) in crow_map.items():
        if identity not in bindings:
            continue
        require(names.decode('ascii')==bindings[identity][0], 'Crow generation binding differs from contract')
        chosen.append(crow_plain[start:end])
        crow_proof.append(dict(id=list(identity),recordSHA256=sha(crow_plain[start:end])))
    require(len(chosen)==6, 'Missing reviewed Crow definition')
    reduced_crow=encode(crow_raw[:132]+struct.pack('<II',0x301,6)+b''.join(chosen),crow_table)
    require(set(parse_crow(reduced_crow[132:].translate(crow_table)))==CROW_IDS,
            'Reduced Crow table failed native-layout extraction')
    data={
        'Data/Glogic/item.isf':reduced_items,
        'Data/Glogic/crow.mnsf':reduced_crow,
        'Data/Glogic/ItemMix.ims':sources['Data/Glogic/ItemMix.ims'],
        'Contracts/CrowBindings.tsv':sources['Contracts/CrowBindings.tsv'],
        'Contracts/GenPools.tsv':sources['Contracts/GenPools.tsv'],
    }
    # Input native data are compared with their real packed counterparts before
    # constructing reduced RCCs. No native data codec is replaced in the tests.
    with zipfile.ZipFile(io.BytesIO(sources['Data/Glogic/glogic.rcc'])) as z:
        names={n.lower():n for n in z.namelist()}
        for name in ('item.isf','crow.mnsf','ItemMix.ims'):
            require(outer(z.read(names[name.lower()]))==sources['Data/Glogic/'+name], 'Reviewed loose/RCC mismatch')
    gen_names={name for _,members in bindings.values() for name in members}
    require(len(gen_names)==17, 'Expected all seventeen bound generation files')
    gen_encoded={};gen_proof=[]
    with zipfile.ZipFile(io.BytesIO(sources['Data/glogicserver/glogicserver.rcc'])) as z:
        names={n.lower():n for n in z.namelist()}
        require(len(names)==len(z.namelist()), 'Ambiguous source server RCC member')
        for name in sorted(gen_names):
            encoded=z.read(names[name.lower()]);native=outer(encoded)
            require(outer(native,True)==encoded, 'Generation RCC codec did not round-trip')
            data['Data/glogicserver/'+name]=native;gen_encoded[name]=encoded
            gen_proof.append(dict(name=name,encodedSHA256=sha(encoded),nativeSHA256=sha(native)))
    data['Data/glogicserver/glogicserver.rcc']=archive(gen_encoded)
    glogic={name:outer(data['Data/Glogic/'+name],True) for name in ('item.isf','crow.mnsf','ItemMix.ims')}
    data['Data/Glogic/glogic.rcc']=archive(glogic)
    quest_encoded={};quest_proof=[]
    with zipfile.ZipFile(io.BytesIO(sources['Data/Glogic/Quest/Quest.rcc'])) as z:
        names={n.lower():n for n in z.namelist()}
        for name in QUEST_NAMES:
            value=z.read(names[name.lower()]);quest_encoded[name]=value
            quest_proof.append(dict(name=name,encodedSHA256=sha(value)))
    data['Data/Glogic/Quest/Quest.rcc']=archive(quest_encoded)
    readme='''# Armor reward native regression fixture

Test data only; do not install this reduced table into a game.

These small records were extracted unchanged from the user-provided, reviewed
2026-11-16 armor reward snapshot. They retain the original native encryption and
serialization. Item/Crow tables contain only test-required definitions; their
headers have reduced counts. ItemMix retains all 324 recipes byte-for-byte.

Both loose and RCC readers are exercised. The 17 bound generation files retain
their original bytes. Quest.rcc contains two native production quest definitions
(9011/9012), sufficient for six success/failure quest-proof adapter cases.

The fixture includes no NPCs, textures, models, executable, live connection or SQL.
The main PowerShell harness consumes these committed files without Python or a
game installation. Python is needed only to regenerate/check this fixture via
Tools/Harness/Prepare-ArmorRewardsFixtures.py with explicit source arguments.

Source data are user-supplied project data retained for internal regression
testing; their original ownership and licensing remain unchanged.
'''
    data['README.md']=readme.encode('utf-8')
    require(all(sha(read_regular(source_paths[n]))==value for n,value in source_hashes.items()),
            'Source snapshot changed during fixture extraction')
    files=[dict(relative=name,sha256=sha(value),bytes=len(value)) for name,value in sorted(data.items())]
    count=dict(items=len(required),crows=6,recipes=len(recipes),managed=316,legacyIngredientAliases=aliases,
               legacyRecipes=8,generationFiles=17,reviewedPools=7,questDefinitions=2,questProofCases=6)
    manifest=dict(schemaVersion=1,fixtureLabel=label,
       paths=dict(dataRoot='.',contractsRoot='Contracts',questFolder='Data/Glogic/Quest'),counts=count,
       files=files,sourceDataUsage='user-provided project-internal regression data',
       provenance=dict(sourceSHA256=source_hashes,itemRecords=item_proof,crowRecords=crow_proof,
                       generationMembers=gen_proof,questMembers=quest_proof,
                       itemRecordsByteIdentical=True,crowRecordsByteIdentical=True,
                       allRecipeBytesIdentical=True,generationAndQuestMembersByteIdentical=True),
       runtime=dict(requiresPython=False,requiresGameInstallation=False,usesSQL=False,liveServer=False))
    data['Fixture-Manifest.json']=(json.dumps(manifest,ensure_ascii=True,indent=2)+'\n').encode('utf-8')
    require(sum(len(value) for value in data.values())<2*1024*1024, 'Fixture exceeded the two-MiB target')
    return data,manifest


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--snapshot',type=Path,required=True,help='Reviewed root containing Data/Glogic and Data/glogicserver')
    p.add_argument('--contracts',type=Path,required=True,help='Reviewed CrowBindings.tsv and GenPools.tsv directory')
    p.add_argument('--quest-archive',type=Path,required=True)
    p.add_argument('--label',default='reviewed-armor-rewards-2026-11-16')
    p.add_argument('--check',action='store_true',help='Compare without writing the committed fixture')
    args=p.parse_args()
    data,manifest=generate(args.snapshot,args.contracts,args.quest_archive,args.label)
    if args.check:
        actual={x.relative_to(FIXTURE).as_posix() for x in FIXTURE.rglob('*') if x.is_file()}
        require(actual==set(data), 'Committed fixture file set differs from regeneration')
        for name,value in data.items():
            require(read_regular(FIXTURE/name)==value, 'Committed fixture differs: '+name)
    else:
        require(not FIXTURE.exists(), 'Fixture already exists; use --check or explicitly review regeneration')
        FIXTURE.mkdir(parents=True)
        for name,value in data.items():
            target=FIXTURE/relative(name);target.parent.mkdir(parents=True,exist_ok=True)
            with target.open('xb') as f:f.write(value)
    print(json.dumps(dict(status='VERIFIED' if args.check else 'PREPARED',
        fixture='Tests/Fixtures/ArmorRewards',files=len(data),bytes=sum(len(v) for v in data.values()),
        counts=manifest['counts'],gameModified=False,pythonRequiredAtTestRuntime=False),indent=2))


if __name__=='__main__':
    main()

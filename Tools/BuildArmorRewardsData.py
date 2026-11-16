"""Stage curated armor drops and recipes from a protected current-data snapshot."""
import argparse
import collections
import copy
import csv
import importlib.util
import json
from pathlib import Path
import re
import shutil
import struct
import sys
import zipfile

from PrepareGlobal260Progression import Cipher, byte_table, outer
from PrepareGlobal260ItemsMix import mix_records
from BuildArmorExpansionData import sha, write_new, json_new, native_rows

ROOT = Path(__file__).resolve().parents[1]
GAME = Path(r'D:\Global Ran\Global Ran 195')


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def encode(plain, table):
    inverse = bytes(table.index(i) for i in range(256))
    return plain[:132] + plain[132:].translate(inverse)


def signature(record):
    return tuple(sorted(struct.unpack_from('<HHB', record, 8+i*9) for i in range(5)))


def recipe_bytes(row):
    record = bytearray(101)
    struct.pack_into('<II', record, 0, 0x201, row['key'])
    ingredients = [(row['inputID'], 1, row['keep'])]
    ingredients += [(list(map(int, k.split('/'))), n, False)
                    for k, n in row['materials'].items() if n]
    if len(ingredients) > 5: raise ValueError('Native ingredient slot overflow')
    for i in range(5):
        identity, count, keep = ingredients[i] if i < len(ingredients) else ([65535,65535],0,False)
        if count > 255: raise ValueError('Native ingredient count overflow')
        struct.pack_into('<HHBI', record, 8+i*9, *identity, count, int(keep))
    struct.pack_into('<HHBII', record, 53, *row['resultID'], 1, row['rate'], row['gold'])
    struct.pack_into('<f', record, 66, 1.0)
    struct.pack_into('<H', record, 80, row['level'])
    struct.pack_into('<H', record, 82, row['category'])
    return bytes(record)


def archive_patch(source, destination, replacements):
    destination.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(source) as before:
        names = {i.filename.lower(): i.filename for i in before.infolist()}
        if len(names) != len(before.infolist()): raise ValueError('Ambiguous RCC member names')
        by_lower = {k.lower(): v for k, v in replacements.items()}
        with zipfile.ZipFile(destination, 'x') as after:
            after.comment = before.comment
            for info in before.infolist():
                value = by_lower.get(info.filename.lower())
                after.writestr(copy.copy(info), outer(value, True) if value is not None else before.read(info))
            for name, value in replacements.items():
                if name.lower() not in names:
                    info = zipfile.ZipInfo(name, (2026,11,16,0,0,0))
                    info.compress_type = zipfile.ZIP_DEFLATED
                    after.writestr(info, outer(value, True))
        with zipfile.ZipFile(destination) as after:
            if after.testzip() is not None or before.comment != after.comment: raise ValueError('RCC integrity failed')
            for info in before.infolist():
                changed = by_lower.get(info.filename.lower())
                if changed is None:
                    if before.read(info) != after.read(info.filename): raise ValueError('Unrelated RCC data changed')
                elif outer(after.read(info.filename)) != changed: raise ValueError('RCC payload mismatch')
            for name, value in replacements.items():
                actual = names.get(name.lower(), name)
                if outer(after.read(actual)) != value: raise ValueError('New RCC member mismatch')
    return dict(originalMembers=len(names), newMembers=sum(k.lower() not in names for k in replacements),
                replacements=list(replacements), originalsOtherwisePreserved=True, sha256=sha(destination.read_bytes()))


def build(work, output):
    work, output = work.resolve(), output.resolve()
    if output.exists() or not output.is_relative_to(work): raise ValueError('Use new stage below the work directory')
    inp = work/'Inputs'
    for row in read_json(work/'Inputs.json'):
        path = inp/row['relative']
        if sha(path.read_bytes()) != row['sha256']: raise ValueError('Protected input snapshot changed')
        if sha((GAME/row['relative']).read_bytes()) != row['sha256']: raise ValueError('Current user files changed; rebase before authoring')
    selected = read_json(work/'Selection/Selected-Routes.json')['items']
    native = {(r['main'],r['sub']):r for r in native_rows(work/'Current-Items.jsonl')}
    for row in selected:
        actual = native[row['main'],row['sub']]
        if actual['itemType'] != 0 or actual['slot'] != row['slot'] or actual['levelMin'] != row['stage'] or actual['isTimed']:
            raise ValueError('Selected route no longer matches latest user data')
    plan = read_json(work/'Selection/Reward-Craft-Plan.json')['recipes']
    old_raw = (inp/'Data/Glogic/ItemMix.ims').read_bytes()
    plain, table, existing = mix_records(old_raw)
    records, revised = [], []
    old_signatures = set()
    for key, (original, _) in existing.items():
        record = bytearray(original)
        result = struct.unpack_from('<HH', original, 53)
        if result[0] == 2800:
            rate, keep = (60, True) if result[1] % 2 else (70, False)
            struct.pack_into('<I', record, 58, rate)
            for i in range(5):
                mid, sub, num = struct.unpack_from('<HHB', original, 8+i*9)
                is_gear = num and native.get((mid,sub), {}).get('itemType') == 0
                struct.pack_into('<I', record, 13+i*9, int(bool(is_gear and keep)))
            # Existing recipes may change rate and failure protection only.
            masked_old, masked_new = bytearray(original), bytearray(record)
            for pos in [58]+[13+i*9 for i in range(5)]:
                masked_old[pos:pos+4]=masked_new[pos:pos+4]=bytes(4)
            if masked_old != masked_new: raise ValueError('Old recipe inputs/output/cost changed')
            revised.append(dict(key=key,resultID=list(result),rate=rate,keep=keep))
        elif bytes(record) != original: raise ValueError('Legacy recipe changed')
        old_signatures.add(signature(record)); records.append(bytes(record))
    new_signatures = set()
    for row in plan:
        if row['key'] in existing or not 526 <= row['key'] <= 999: raise ValueError('New recipe key collision')
        for identity in [row['inputID'],row['resultID']]:
            if tuple(identity) not in native: raise ValueError('New recipe references absent item')
        rec = recipe_bytes(row); sig = signature(rec)
        if sig in old_signatures or sig in new_signatures: raise ValueError('Ambiguous client ingredient signature')
        new_signatures.add(sig); records.append(rec)
    encoded = encode(plain[:132]+struct.pack('<I',len(records))+b''.join(records),table)
    _,_,check=mix_records(encoded)
    if len(check)!=len(existing)+len(plan): raise ValueError('Recipe count mismatch')
    output.mkdir(); ready=output/'Ready'; docs=output/'Docs';docs.mkdir()
    write_new(ready/'Data/Glogic/ItemMix.ims',encoded)
    # Preserve the user's latest item definitions and text bytes exactly.
    replacements={'ItemMix.ims':encoded}
    for name in ('item.isf','ItemStrTable.txt'):
        value=(inp/'Data/Glogic'/name).read_bytes();replacements[name]=value
        write_new(ready/'Data/Glogic'/name,value)

    # Only append native ITEMID drop tables. No generation groups, item stats,
    # dungeon timing, old drops, or source bonus definitions are rewritten.
    drop_specs=[('ar_snow_200.genitem',(65,30),200,2.0),
                ('ar_snow_205.genitem',(65,30),205,0.5),
                ('ar_wave1_205.genitem',(48,13),205,5.0),
                ('ar_wave2_210.genitem',(48,15),210,1.0),
                ('ar_wave3_215.genitem',(48,16),215,1.0),
                ('ar_miya_225.genitem',(48,22),225,20.0),
                ('ar_lucian_230.genitem',(48,23),230,10.0)]
    cipher=Cipher(Path(r'D:\srcuf\_Build\GlobalRan195Data\GlobalRanCrypto.dll'))
    server_replacements={}; drop_rows=[]; add_bindings=collections.defaultdict(list)
    with zipfile.ZipFile(inp/'Data/glogicserver/glogicserver.rcc') as z:
        names={n.lower() for n in z.namelist()}
        template=outer(z.read(next(n for n in z.namelist() if n.lower()=='g260_snow_metal.genitem')))
        for filename,crow,stage,rate in drop_specs:
            if filename.lower() in names or (GAME/'Data/glogicserver'/filename).exists(): raise ValueError('Drop filename collision')
            pool=[r for r in selected if r['stage']==stage]
            if len(pool)!=20: raise ValueError('Drop pool must include five classes/four slots')
            text=('// Curated permanent CHAMPION armor. One random piece per successful roll.\r\n'
                  'VERSION\t1\r\nGENRATE\t%.6f\r\nGENNUM\t1\t100.0\r\n'%rate)
            text+=''.join('ITEMID\t%d\t%d\t5.0\r\n'%(r['main'],r['sub']) for r in pool)
            value=cipher.encode(template,text.encode('ascii'))
            if cipher.text(value)!=text.encode('ascii'):raise ValueError('Drop cipher mismatch')
            server_replacements[filename]=value;add_bindings[crow].append(filename)
            write_new(ready/'Data/glogicserver'/filename,value)
            drop_rows.append(dict(file=filename,crowID=list(crow),stage=stage,rate=rate,count=1,
                                  items=[r['nativeID'] for r in pool]))
    spec=importlib.util.spec_from_file_location('armor_rewards_crow_parser',ROOT/'Global260-MaterialDrops-20261114-27/Authoring/CrowPatch.py')
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    old_crow=(inp/'Data/Glogic/crow.mnsf').read_bytes();ct=byte_table('ARRAY_CROW_VER301')
    old_body=old_crow[132:].translate(ct);_,count,before=module.parse(old_body)
    edits=[];bindings=[]
    for identity,files in add_bindings.items():
        gen=before[identity]['gen'];prior=gen['genFileBytes'].decode('ascii')
        old_files=[s for s in prior.split(';') if s]
        if len(old_files+files)>10:raise ValueError('Crow multi-drop file limit exceeded')
        after=';'.join(old_files+files)+';';value=after.encode('ascii')+b'\0'
        edits.append((gen['fieldStart'],gen['fieldEnd'],struct.pack('<I',len(value))+value))
        bindings.append(dict(crowID=list(identity),before=prior,after=after,newFiles=files))
    body=old_body
    for start,end,value in sorted(edits,reverse=True):body=body[:start]+value+body[end:]
    _,after_count,after=module.parse(body)
    if count!=after_count or before.keys()!=after.keys():raise ValueError('Crow set changed')
    for identity,a in before.items():
        b=after[identity];ar=old_body[a['start']:a['end']];br=body[b['start']:b['end']]
        if identity in add_bindings:
            ag,bg=a['gen'],b['gen']
            ar=ar[:ag['fieldStart']-a['start']]+ar[ag['fieldEnd']-a['start']:]
            br=br[:bg['fieldStart']-b['start']]+br[bg['fieldEnd']-b['start']:]
        if ar!=br:raise ValueError('User Crow edits outside drop filenames changed')
    crow=encode(old_crow[:132]+body,ct);replacements['crow.mnsf']=crow
    write_new(ready/'Data/Glogic/crow.mnsf',crow)
    # Separate reference table, if present, receives only the same old recipe
    # rate/Keep edits. It never replaces the active combined ItemMix table.
    reference=GAME/'Data/Glogic/global260-recipes.ims'
    if reference.exists():
        original=reference.read_bytes();rp,rt,rr=mix_records(original)
        updated=[]
        for key,(rec,_) in rr.items():
            if key not in check:raise ValueError('Unknown reference recipe; preserve and review')
            updated.append(check[key][0])
        reference_new=encode(rp[:132]+struct.pack('<I',len(updated))+b''.join(updated),rt)
        write_new(ready/'Data/Glogic/global260-recipes.ims',reference_new)
        replacements['global260-recipes.ims']=reference_new
        json_new(output/'Reference-Input.json',dict(path=str(reference),sha256=sha(original)))
    rcc=archive_patch(inp/'Data/Glogic/glogic.rcc',ready/'Data/Glogic/glogic.rcc',replacements)
    srcc=archive_patch(inp/'Data/glogicserver/glogicserver.rcc',ready/'Data/glogicserver/glogicserver.rcc',server_replacements)
    with (docs/'Craft-Recipes.csv').open('x',encoding='utf-8-sig',newline='') as f:
        rows=[dict(key=r['key'],stage=r['stage'],className=r['className'],branch=r.get('branch',''),
                   inputID='/'.join(map(str,r['inputID'])),resultID='/'.join(map(str,r['resultID'])),
                   rate=r['rate'],keep=r['keep'],gold=r['gold'],level=r['level'],**r['materials']) for r in plan]
        writer=csv.DictWriter(f,['key','stage','className','branch','inputID','resultID','rate','keep','gold','level','950/260','950/261','950/262'],restval=0)
        writer.writeheader();writer.writerows(rows)
    json_new(docs/'Drop-Plan.json',drop_rows);json_new(docs/'Crow-Bindings.json',bindings)
    json_new(docs/'Old-Recipes-Rate-Keep-Changes.json',revised)
    shutil.copy2(work/'Selection/Held-Out-Imports.json',docs/'Held-Out-Imports.json')
    write_new(output/'CrowBindings.tsv',''.join('%d\t%d\t%s\n'%(*r['crowID'],r['after']) for r in bindings).encode('ascii'))
    write_new(output/'GenPools.tsv',''.join('%s\t%s\t1\titem\t%d\t%d\t5\n'%(r['file'],r['rate'],*identity) for r in drop_rows for identity in r['items']).encode('ascii'))
    summary=dict(status='STAGED',gameModified=False,source='Latest user saved loose files',
                 oldRecipes=len(existing),oldGlobal260RateKeepUpdated=len(revised),legacy8Preserved=True,
                 newRecipes=len(plan),totalRecipes=len(check),newDropFiles=len(drop_rows),crowBindings=len(bindings),
                 sourceStatsAndNamesByteIdentical=True,oldCrowAllOtherBytesIdentical=True,oldDropTablesUnchanged=True,
                 sqlUsed=False,glogicArchive=rcc,serverArchive=srcc)
    json_new(output/'Preparation.json',summary)
    return summary


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--work',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    args=p.parse_args();print(json.dumps(build(args.work,args.output),ensure_ascii=False,indent=2))

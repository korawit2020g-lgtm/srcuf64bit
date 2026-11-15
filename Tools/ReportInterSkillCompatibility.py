"""Generate a read-only compatibility report from actual native loader output."""
import collections, hashlib, json, re, struct, sys, zipfile
from pathlib import Path
sys.dont_write_bytecode=True
root=Path(r'F:\srcuf64bit');out=root/'test-results/SkillCompatibility-INTEReSports-20261026-01'
target=Path(r'F:\Ran Refresh\Refresh Ran 150');source=Path(r'F:\RanOnline_INTEReSports')
def records(name):return [json.loads(s) for s in (out/name).read_text(encoding='utf-8-sig').splitlines() if s]
def skills(name):return {(s['main'],s['sub']):s for s in records(name) if s['type']=='skill'}
inter=skills('inter-skills.jsonl');refresh=skills('refresh-skills.jsonl')
for name in ('inter-skills.jsonl','refresh-skills.jsonl'):
    r=records(name);end=r[-1]
    if end['type']!='end' or end['position']!=end['size']:raise ValueError('Incomplete native parse')
def decode_text(b):
    try:return b.decode('utf-8-sig')
    except UnicodeDecodeError:return b.decode('cp874',errors='replace')
def parse_table(text):
    result={};duplicates=[]
    for line in text.splitlines():
        line=line.split('/',1)[0].strip()
        fields=line.split('\t')
        if len(fields)<2:continue
        key=fields[0].strip();value=fields[1].strip()
        if re.fullmatch(r'S[ND]_\d{3}_\d{3}',key):
            if key in result:duplicates.append(key)
            else:result[key]=value
    return result,duplicates
source_names,source_dups=parse_table(decode_text((out/'inter-strings-plain.bin').read_bytes()))
target_lines=[r['line'].encode('latin1') for r in records('refresh-strings.jsonl') if r['type']=='string']
target_names,target_dups=parse_table(decode_text(b'\n'.join(target_lines)))
(out/'inter-strings-readable.txt').write_text(decode_text((out/'inter-strings-plain.bin').read_bytes()),encoding='utf-8')
(out/'refresh-strings-readable.txt').write_text(decode_text(b'\n'.join(target_lines)),encoding='utf-8')
def idtext(key):return '%d/%d'%key
common=set(inter)&set(refresh);added=set(inter)-set(refresh);removed=set(refresh)-set(inter)
fields=['level','maxRank','grade','role','action','apply','side','target','realm','left','right','pow','dex','spi','prerequisite','extraSkill','animation','basicEffect','element','special','costLast','assets','allRanksApplyHash','allRanksLearnHash']
changes=[]
for key in sorted(common):
    a,b=inter[key],refresh[key];different=[f for f in fields if a[f]!=b[f]]
    sn=source_names.get(a['nameKey']);tn=target_names.get(b['nameKey'])
    if different or (sn is not None and tn is not None and sn!=tn):
        changes.append({'id':idtext(key),'sourceName':sn,'refreshName':tn,'changedFields':different,'sourceLevel':a['level'],'refreshLevel':b['level']})
def catalogue(base):
    names=set();archives=[]
    for relative in ('Data/Effect','Textures/Gui'):
        directory=base/relative
        if not directory.exists():continue
        for path in directory.rglob('*'):
            if not path.is_file():continue
            names.add(path.name.casefold())
            if path.suffix.casefold()=='.rcc' and zipfile.is_zipfile(path):
                with zipfile.ZipFile(path) as z:
                    names.update(Path(n.replace('\\','/')).name.casefold() for n in z.namelist())
                archives.append(str(path))
    return names,archives
target_assets,asset_archives=catalogue(target)
source_assets,source_archives=catalogue(source)
references={Path(s.replace('\\','/')).name.casefold() for row in inter.values() for s in row['assets'] if s}
missing_assets=sorted(references-target_assets)
baseline_references={Path(s.replace('\\','/')).name.casefold() for row in refresh.values() for s in row['assets'] if s}
new_missing=sorted(set(missing_assets)-baseline_references)
missing_owners=collections.defaultdict(list)
for key,row in inter.items():
    for name in row['assets']:
        n=Path(name.replace('\\','/')).name.casefold()
        if n in missing_assets:missing_owners[n].append(idtext(key))
missing_names=[idtext(key) for key,row in sorted(inter.items()) if row['nameKey'] not in source_names]
missing_desc=[idtext(key) for key,row in sorted(inter.items()) if row['descKey'] not in source_names]
missing_prereq=[];missing_extra=[]
for key,row in inter.items():
    for field,items in (('prerequisite',missing_prereq),('extraSkill',missing_extra)):
        sid=row[field]
        if sid!=0xffffffff and (sid&65535,sid>>16) not in inter:items.append({'skill':idtext(key),'reference':idtext((sid&65535,sid>>16))})
groups=[('Brawler',range(0,4)),('Swordsman',range(4,8)),('Archer',range(8,12)),('Shaman',range(12,16)),('Extreme',range(30,34)),('Gunner',range(36,40)),('Assassin',range(43,47)),('Tricker',range(56,60))]
class_rows=[]
for title,mains in groups:
    rows=[r for r in inter.values() if r['main'] in mains];old=[r for r in refresh.values() if r['main'] in mains]
    class_rows.append({'class':title,'sourceSkills':len(rows),'refreshSkills':len(old),'sourceAbove135':sum(r['level']>135 for r in rows),'sourceMaxLevel':max((r['level'] for r in rows),default=0)})
item_refs=json.loads((out/'RefreshItemSkillReferences.json').read_text(encoding='utf-8'))
report={'status':'FRESH_CLIENT_CONVERSION_POSSIBLE_DEPENDENCIES_AND_MATCHING_SERVER_DATA_REQUIRED','scope':'Two INTEReSports skill files for a new player client built from Refresh Data; no existing server replacement or SQL migration.',
 'itemReferences':{k:v for k,v in item_refs.items() if k!='references'},
 'inputs':[{'path':str(p),'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest().upper()} for p in [source/'Data/Glogic/skill.ssf',source/'Data/Glogic/SkillStrTable.txt',target/'Data/Glogic/skill.ssf',target/'Data/Glogic/SkillStrTable.txt']],
 'nativeRead':{'refreshSkills':len(refresh),'convertedSourceSkills':len(inter),'fullyParsed':True,'ranks':9,'sourceCipher':'RXF2 + ARRAY_SKILL_VER2','refreshCipher':'ARRAY_SKILL_VER3','sourceStringVersion':6,'refreshStringVersion':9,'sourceNamesDecoded':True,'nativeSourceStringKeyCompatible':False},
 'ids':{'common':len(common),'added':len(added),'removed':len(removed),'changed':len(changes),'addedIDs':[idtext(k) for k in sorted(added)],'removedIDs':[idtext(k) for k in sorted(removed)]},
 'classes':class_rows,'missingSourceNameKeys':missing_names,'missingSourceDescriptionKeys':missing_desc,'sourceDuplicateStringKeys':source_dups,'refreshDuplicateStringKeys':target_dups,'danglingSourcePrerequisites':missing_prereq,'danglingSourceExtraSkills':missing_extra,
 'assets':{'scope':'Data/Effect and Textures/Gui loose files and ZIP-readable RCC entry basenames; not a rendering/path/animation validation','uniqueReferenced':len(references),'missingInRefreshCatalogue':len(missing_assets),'newMissingReferences':new_missing,'availableInSourceCatalogue':sum(n in source_assets for n in missing_assets),'missing':missing_assets,'owners':dict(missing_owners),'targetArchives':asset_archives},
 'changes':changes,'liveGameTested':False,'originalFilesChanged':False}
(out/'Compatibility.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
lines=['INTEReSports skills -> fresh player client based on Refresh Data (2026-10-26)',
 'Scope: the two supplied skill files, not a complete client executable/folder audit or SQL migration.',
 'Result: data-format conversion is possible. Direct file copying is incompatible; a prepared client/server data set remains untested.',
 '',f'Native reader parsed Refresh: {len(refresh)} skills; converted INTEReSports: {len(inter)} skills, exact EOF.',
 'Both use Basic0x112/88, Apply0x202/2076, Learn0x102/228, Extra0x110/2708, Special0x103/664;9 ranks.',
 'The source loose files use authenticated RXF2. Current supplied files were decoded and checked against the historical decoded hashes.',
 'Source SSF internal lookup table is ARRAY_SKILL_VER2; Refresh expects ARRAY_SKILL_VER3.',
 'SkillStrTable source uses AES version6 with different key material; the native Refresh string reader yielded invalid text.',
 'Source names were independently decoded and verified against hundreds of SN IDs. They need re-encryption/merge for Refresh.',
 '',f'Common IDs: {len(common)}; source-only IDs: {len(added)}; Refresh IDs absent in source: {len(removed)}; changed common entries: {len(changes)}.',
 'These ID differences describe content, not failure to support a fresh server. Select the desired content and reconcile references in Refresh base data.',
 f"Refresh item definitions parsed to exact EOF: {item_refs['itemsParsed']}; {item_refs['missingAfterSourceOnlyImport']} active-type item references point to {len(item_refs['missingDistinctSkillIDs'])} skill IDs absent from the source set.",
 'These are 24 skillbook definitions and 36 food/buff item definitions. Keep or remap their skills, or omit those items from the new content set.',
 'This checks definitions, not whether those items are actually sold or dropped. NPC/mob/quest references were not validated in this pass.',
 '', 'Class skill counts (source / Refresh; source requirements above135):']
lines += [f"  {r['class']}: {r['sourceSkills']} / {r['refreshSkills']}; above135={r['sourceAbove135']}; highest-required={r['sourceMaxLevel']}" for r in class_rows]
lines += ['',f'Missing source name keys: {len(missing_names)}; missing descriptions: {len(missing_desc)}; duplicate source keys: {len(source_dups)}.',
 f'Dangling source prerequisites: {len(missing_prereq)}; dangling extra-skill references: {len(missing_extra)}.',
 f"Referenced icon/effect basenames: {len(references)}; absent from checked Refresh catalogues: {len(missing_assets)}; present in checked source catalogues: {report['assets']['availableInSourceCatalogue']}.",
 f'New absent references (not already referenced by the Refresh skill table): {len(new_missing)}: '+', '.join(new_missing),
 'Asset checks cover filenames, not rendered animation/effect correctness. See Compatibility.json for exact IDs and filenames.',
 '', 'Example shared-ID changes:']
lines += [f"  {r['id']}: {r['refreshName']} -> {r['sourceName']}; level {r['refreshLevel']} -> {r['sourceLevel']}; {', '.join(r['changedFields'])}" for r in changes[:18]]
lines += ['', 'New-client implementation path: copy the Refresh client baseline into a separate new-client directory;',
 'convert the skill body and name table for the Refresh readers; select intended content and reconcile the retained base-data references;',
 'include required icon/effect/animation assets, and use the same skill definitions on the new server.',
 'Choose the new server level cap explicitly; source requirements above135 are a content decision, not a file-format incompatibility.',
 'Existing-player learned-skill migration is outside this fresh-client scope. SQL schema conversion is not established or required merely by these two client files.',
 'Runtime checks still needed: client start/skill UI, learning from books, all enabled class branches, buff/food use, damage/range/area/cooldowns and animations.',
 '', 'No production skill files, source code, EXEs, SQL or player data were changed. No live game/server was started.',
 'Only read-only inspector tools and staged audit outputs were created under F:\\srcuf64bit.',
 'The staged native-candidate files are inspection intermediates, not a deployment package.']
(out/'Compatibility.txt').write_text('\n'.join(lines)+'\n',encoding='utf-8')
print('\n'.join(lines[:26]))

"""Correct Global260 recipe keys to the legacy Editor's supported 0..999 range."""
from pathlib import Path
import csv,io,json,struct,copy,zipfile,difflib,sys
from PrepareGlobal260Progression import byte_table,sha,outer,write_new

ROOT=Path(__file__).resolve().parents[1]
STAGE=ROOT/'Global260-Editor-Compatible-20261111-08'
GAME=Path('D:/Global Ran/Global Ran 195')
DATA=GAME/'Data/Glogic'
LATEST=GAME/'Global260-Latest'
def js(v):return json.dumps(v,ensure_ascii=False,indent=2).encode('utf-8')
def rekey(raw,expected_count):
    if not raw.startswith(b'GLITEM_MIX\0') or struct.unpack_from('<I',raw,128)[0]!=0x301:raise ValueError('Unsupported mix header')
    table=byte_table('ARRAY_ITEMMIX_VER301');plain=raw[:132]+raw[132:].translate(table)
    count=struct.unpack_from('<I',plain,132)[0]
    if count!=expected_count or len(plain)!=136+count*101:raise ValueError('Unexpected recipes')
    changed=bytearray(plain);keys=set();mapped=0
    for i in range(count):
        off=136+i*101;version,key=struct.unpack_from('<II',plain,off)
        if version!=0x201:raise ValueError('Unsupported recipe record')
        if 280000<=key<280362:
            mid,sub=struct.unpack_from('<HH',plain,off+53)
            if mid!=2800 or sub!=key-280000:raise ValueError('Unexpected Global260 result')
            key=8+sub;struct.pack_into('<I',changed,off+4,key);mapped+=1
        elif key>7:raise ValueError('Preserve unknown recipe')
        if key in keys or key>999:raise ValueError('Duplicate/unsupported recipe key')
        keys.add(key)
        # Only the key may change. Preserve all other fields and legacy records.
        if changed[off:off+4]!=plain[off:off+4] or changed[off+8:off+101]!=plain[off+8:off+101]:raise ValueError('Recipe body changed')
    if mapped!=362:raise ValueError('Expected362 Global260 recipes')
    inverse=bytes(table.index(i) for i in range(256));p=bytes(changed)
    return p[:132]+p[132:].translate(inverse),p

def main():
    if STAGE.exists():raise ValueError('Preserve existing compatibility revision')
    source=ROOT/'Lib_Client/G-Logic/Global260CraftPolicy.h'
    protected=[DATA/n for n in ('ItemMix.ims','global260-recipes.ims','glogic.rcc','item.isf','ItemStrTable.txt','crow.mnsf')]
    protected += [GAME/n for n in ('MiniA.exe','ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe')]
    protected += [LATEST/'Docs/gear-map.csv',LATEST/'Docs/Item-GenID-Monster-Categories.csv']
    hashes={str(p):sha(p.read_bytes()) for p in protected}
    before=source.read_bytes();write_new(STAGE/'Before/Lib_Client/G-Logic/Global260CraftPolicy.h',before)
    eol=b'\r\n' if b'\r\n' in before else b'\n'
    after=before.replace(b'    enum Result',b'    enum { FIRST_RECIPE_KEY=8, RECIPE_COUNT=362 };'+eol+b'    enum Result',1)
    after=after.replace(b'(recipe.dwKey>=280000 && recipe.dwKey<280362)',b'(recipe.dwKey>=FIRST_RECIPE_KEY && recipe.dwKey<FIRST_RECIPE_KEY+RECIPE_COUNT)')
    after=after.replace(b'sub>=362',b'sub>=RECIPE_COUNT').replace(b'recipe.dwKey!=280000+sub',b'recipe.dwKey!=FIRST_RECIPE_KEY+sub')
    if b'280000' in after or before==after:raise ValueError('Source replacement failed')
    source.write_bytes(after);write_new(STAGE/'Source/Lib_Client/G-Logic/Global260CraftPolicy.h',after)
    diff=''.join(difflib.unified_diff(before.decode('ascii').splitlines(True),after.decode('ascii').splitlines(True),fromfile='Before/Global260CraftPolicy.h',tofile='After/Global260CraftPolicy.h'))
    write_new(STAGE/'QA/Global260CraftPolicy.h.diff',diff.encode('ascii'))
    replacements={}
    for name,count in (('ItemMix.ims',370),('global260-recipes.ims',362)):
        encoded,plain=rekey((DATA/name).read_bytes(),count);replacements[name]=encoded
        write_new(STAGE/'Ready/Data/Glogic'/name,encoded);write_new(STAGE/'Raw-Unencrypted/Data/Glogic'/name,plain)
    destination=STAGE/'Ready/Data/Glogic/glogic.rcc'
    with zipfile.ZipFile(DATA/'glogic.rcc') as old:
        for name in replacements:
            if outer(old.read(name))!=(DATA/name).read_bytes():raise ValueError('Loose/RCC mismatch before rekey')
        with zipfile.ZipFile(destination,'x') as target:
            target.comment=old.comment
            for info in old.infolist():target.writestr(copy.copy(info),outer(replacements[info.filename],True) if info.filename in replacements else old.read(info))
        with zipfile.ZipFile(destination) as target:
            if target.testzip() is not None or target.namelist()!=old.namelist():raise ValueError('Archive mismatch')
            for info in old.infolist():
                if info.filename not in replacements and target.read(info.filename)!=old.read(info):raise ValueError('Unrelated RCC member changed')
    for name in ('gear-map.csv','Item-GenID-Monster-Categories.csv'):
        path=LATEST/'Docs'/name;encoding='ascii' if name=='gear-map.csv' else 'utf-8-sig'
        rows=list(csv.DictReader(path.open(encoding=encoding,newline='')))
        for row in rows:
            if row.get('RecipeKey'):
                old=int(row['RecipeKey'])
                if not 280000<=old<280362:raise ValueError('Unknown mapping key')
                row['RecipeKey']=str(old-280000+8)
        buffer=io.StringIO(newline='');writer=csv.DictWriter(buffer,list(rows[0]));writer.writeheader();writer.writerows(rows)
        write_new(STAGE/'Docs'/name,buffer.getvalue().encode(encoding))
    report={'status':'COMPATIBLE_KEYS_PREPARED','originalInputs':hashes,'sourcePath':str(source),
            'sourceBeforeSHA256':sha(before),'sourceAfterSHA256':sha(after),'legacyKeys':[0,7],
            'newKeys':[8,369],'newRecipeCount':362,'activeRecipeCount':370,
            'itemIDsChanged':False,'genIDsChanged':False,'SQL':False,'monsterFilesChanged':False}
    write_new(STAGE/'QA/Preparation.json',js(report))
    print(json.dumps({'prepared':str(STAGE),'activeRecipeKeys':'0..369','newRecipeKeys':'8..369','itemIDsChanged':False,'SQL':False}))

if __name__=='__main__':main()

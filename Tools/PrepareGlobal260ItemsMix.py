"""Author only paired item data, three GenIDs and the existing ItemMix table."""
import copy,csv,io,json,re,struct,sys,zipfile
from pathlib import Path
from PrepareGlobal260Progression import Cipher,byte_table,outer,sha,write_new
from PrepareGlobal260Content import item_records

ROOT=Path(__file__).resolve().parents[1]
GAME=Path('D:/Global Ran/Global Ran 195')
DATA=GAME/'Data/Glogic'
LATEST=GAME/'Global260-Latest'
OUT=ROOT/'Global260-Items-Mix-20261111-07'
CIPHER=Path('D:/srcuf/_Build/GlobalRan195Data/GlobalRanCrypto.dll')
MATERIALS=[
 (260,9001,'เศษโลหะ Global','มอนทั่วไปในแมพฟาร์ม','วัตถุดิบอุปกรณ์ขั้น2-3 สำหรับมอนฟาร์มทั่วไป GenID 9001'),
 (261,9002,'แกนน้ำแข็ง','มอนชั้นสูง มินิบอส และบอสในหมวดเมืองหิมะ','วัตถุดิบอุปกรณ์ขั้น2-3 สำหรับมอนชั้นสูงและบอสเมืองหิมะ GenID 9002'),
 (262,9003,'ผลึกเวฟ','มอนชั้นสูงและบอสในหมวดดันเวฟ','วัตถุดิบอุปกรณ์ขั้น2-3 สำหรับมอนชั้นสูงและบอสดันเวฟ GenID 9003'),
]
def js(v):return json.dumps(v,ensure_ascii=False,indent=2).encode('utf-8')
def encode_payload(data,table,offset=132):
    inverse=bytes(table.index(i) for i in range(256));return data[:offset]+data[offset:].translate(inverse)
def mix_records(raw):
    if not raw.startswith(b'GLITEM_MIX\0') or struct.unpack_from('<I',raw,128)[0]!=0x301:raise ValueError('Review native mix header')
    table=byte_table('ARRAY_ITEMMIX_VER301');plain=raw[:132]+raw[132:].translate(table)
    count=struct.unpack_from('<I',plain,132)[0];records={};signatures=set()
    if len(plain)!=136+count*101:raise ValueError('Review native mix layout')
    for n in range(count):
        pos=136+n*101;version,key=struct.unpack_from('<II',plain,pos)
        if version!=0x201 or key in records:raise ValueError('Invalid/duplicate recipe')
        signature=tuple(sorted(struct.unpack_from('<HHB',plain,pos+8+slot*9) for slot in range(5)))
        signatures.add(signature);records[key]=(plain[pos:pos+101],signature)
    return plain,table,records

def prepare():
    if (OUT/'QA/ItemMixBuildReport.json').exists():raise ValueError('Preserve existing revision')
    reference=json.loads((OUT/'QA/GenReferenceCheck.json').read_text(encoding='utf-8'))
    if not reference['newGroupsUnused']:raise ValueError('GenID reservation not checked')
    protected=[DATA/n for n in ('item.isf','ItemStrTable.txt','ItemMix.ims','global260-recipes.ims','glogic.rcc','crow.mnsf')]
    protected += [GAME/n for n in ('MiniA.exe','ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe')]
    protected += [DATA/n for n in ('Quest/Quest.rcc','Quest/quest.lst','NpcTalk/NpcTalk.rcc')]
    server=GAME/'Data/glogicserver'
    protected += [p for p in server.rglob('*.genitem') if not any('backup' in x.lower() for x in p.relative_to(server).parts)]
    protected += list(server.glob('*.rcc'))
    hashes={str(p):sha(p.read_bytes()) for p in protected}
    cipher=Cipher(CIPHER);old_item=(DATA/'item.isf').read_bytes();original,table,records=item_records(old_item)
    changed=bytearray(original);used=set()
    for identity,(_,_,blocks) in records.items():
        version,pos,length=blocks[6]
        if version!=0x200 or length!=16:raise ValueError('Review item generation layout')
        used.add(struct.unpack_from('<I',original,pos)[0])
    for sub,gen,name,category,description in MATERIALS:
        if gen in used or not 0<gen<9999:raise ValueError('GenID collision')
        _,pos,_=records[(950,sub)][2][6]
        if struct.unpack_from('<IIII',original,pos)!=(0,0,0,0):raise ValueError('Preserve existing material Gen edits')
        struct.pack_into('<IIII',changed,pos,gen,0,0,1)
    item=encode_payload(bytes(changed),table)
    check,_,after=item_records(item)
    touched=[]
    for identity,(start,end,_) in records.items():
        a,b,_=after[identity]
        if original[start:end]!=check[a:b]:touched.append(identity)
    if set(touched)!={(950,260),(950,261),(950,262)}:raise ValueError('Unexpected item changes')
    strings_old=(DATA/'ItemStrTable.txt').read_bytes();text=cipher.text(strings_old)
    for sub,gen,name,category,description in MATERIALS:
        key=('ID_950_%03d'%sub).encode('ascii');pattern=rb'(?m)^('+key+rb'[ \t]+)[^\r\n]*'
        text,num=re.subn(pattern,lambda m:m[1]+description.encode('cp874'),text)
        if num!=1:raise ValueError('Missing/duplicate item description key')
    strings=cipher.encode(strings_old,text)
    names={m[1]:m[2] for m in re.finditer(rb'(?m)^(IN_\d+_\d+)[ \t]+([^\r\n]*)',text)}
    expected=[(950,i) for i in range(260,265)]+[(2800,i) for i in range(362)]
    for mid,sub in expected:
        for prefix in ('IN','ID'):
            key=('%s_%03d_%03d'%(prefix,mid,sub)).encode('ascii')
            if len(re.findall(rb'(?m)^'+re.escape(key)+rb'[ \t]+',text))!=1:raise ValueError('Unpaired item strings')
    old_mix=(DATA/'ItemMix.ims').read_bytes();base,mt,existing=mix_records(old_mix)
    extra,_,addition=mix_records((DATA/'global260-recipes.ims').read_bytes())
    if len(existing)!=8 or len(addition)!=362 or set(existing)&set(addition):raise ValueError('Unexpected recipe keys')
    if len({r[1] for r in addition.values()})!=len(addition):raise ValueError('Duplicate new ingredient signature')
    if {r[1] for r in existing.values()}&{r[1] for r in addition.values()}:raise ValueError('Ingredient collision with existing recipe')
    combined=base[:132]+struct.pack('<I',370)+base[136:]+extra[136:]
    mix=encode_payload(combined,mt);verified,_,all_recipes=mix_records(mix)
    if verified[136:len(base)]!=base[136:] or len(all_recipes)!=370:raise ValueError('Existing recipes changed')
    output=OUT/'Ready/Data/Glogic'
    replacements={'item.isf':item,'ItemStrTable.txt':strings,'ItemMix.ims':mix}
    with zipfile.ZipFile(DATA/'glogic.rcc') as old:
        lookup={n.lower():n for n in old.namelist()}
        if len(lookup)!=len(old.namelist()):raise ValueError('RCC case collision')
        for name in replacements:
            if outer(old.read(lookup[name.lower()]))!=(DATA/name).read_bytes():raise ValueError('Reconcile existing loose/RCC '+name)
        destination=output/'glogic.rcc';destination.parent.mkdir(parents=True,exist_ok=True)
        with zipfile.ZipFile(destination,'x') as z:
            z.comment=old.comment
            for info in old.infolist():
                key=next((n for n in replacements if n.lower()==info.filename.lower()),None)
                z.writestr(copy.copy(info),outer(replacements[key],True) if key else old.read(info))
        with zipfile.ZipFile(destination) as z:
            if z.testzip() is not None or z.namelist()!=old.namelist():raise ValueError('RCC validation failed')
            for info in old.infolist():
                key=next((n for n in replacements if n.lower()==info.filename.lower()),None)
                if key:
                    if outer(z.read(info.filename))!=replacements[key]:raise ValueError('RCC/loose pair mismatch')
                elif z.read(info.filename)!=old.read(info):raise ValueError('Unrelated RCC member changed')
    for name,data in replacements.items():write_new(output/name,data)
    for name,data in {'item.isf':bytes(changed),'ItemStrTable.txt':text,'ItemMix.ims':combined}.items():
        write_new(OUT/'Raw-Unencrypted/Data/Glogic'/name,data)
    fields=['ItemID','Main','Sub','NameKey','Name','GenID','GenEnabled','MonsterCategory','Source','RecipeKey']
    buffer=io.StringIO(newline='');writer=csv.DictWriter(buffer,fields);writer.writeheader()
    categories={sub:(gen,category) for sub,gen,name,category,description in MATERIALS}
    for mid,sub in expected:
        namekey='IN_%03d_%03d'%(mid,sub);name=names[namekey.encode()].decode('cp874',errors='replace')
        gen,category=categories.get(sub,(0,'ไม่กำหนดมอนสเตอร์: รางวัล/แลกเท่านั้น')) if mid==950 else (0,'ไม่กำหนดมอนสเตอร์: อุปกรณ์ผสมเท่านั้น')
        writer.writerow({'ItemID':'%d/%d'%(mid,sub),'Main':mid,'Sub':sub,'NameKey':namekey,'Name':name,
                         'GenID':gen,'GenEnabled':1 if gen else 0,'MonsterCategory':category,
                         'Source':'MonsterDropToConfigure' if gen else ('CraftOnly' if mid==2800 else 'RewardOrExchangeNotEnabled'),
                         'RecipeKey':280000+sub if mid==2800 else ''})
    write_new(OUT/'Docs/Item-GenID-Monster-Categories.csv',buffer.getvalue().encode('utf-8-sig'))
    guide='''Global260 — ไอเท็มและ GenID สำหรับให้ผู้ดูแลตั้งมอนดรอปเอง

950/260 เศษโลหะ Global  GenID9001: มอนทั่วไปในแมพฟาร์ม
950/261 แกนน้ำแข็ง      GenID9002: มอนชั้นสูง มินิบอส และบอสหมวดเมืองหิมะ
950/262 ผลึกเวฟ         GenID9003: มอนชั้นสูงและบอสหมวดดันเวฟ
แต่ละ GenID มีวัตถุดิบชนิดเดียว เปิด GenEnable แล้ว ไม่มีของอื่นปะปนในกลุ่ม
ไม่ตั้งอัตราดรอป ไม่แก้ไฟล์มอนหรือโปรไฟล์ genitem ผู้ดูแลเป็นผู้ผูกมอนเอง
ตรวจ GenID ไม่ชนกับ item.isf และโปรไฟล์ genitem ที่อ่านได้699รายการก่อนเตรียมชุดนี้

950/263 เหรียญภารกิจ และ950/264ตราจุติ: GenID0/ปิดการเกิด ใช้รางวัลหรือแลก ยังไม่เปิดระบบรับ
2800/0..361 อุปกรณ์สองขั้น: GenID0/ปิดการเกิด ใช้สูตรผสม ไม่ใช้กับหมวดมอนสเตอร์
รายละเอียดไอเท็มใหม่367รายการอยู่ใน Item-GenID-Monster-Categories.csv

ไฟล์ที่อัปเดตพร้อมกัน
item.isf: กำหนด GenID/GenEnable เฉพาะวัตถุดิบ3ชนิด รายการอื่นคงเดิม
ItemStrTable.txt: ชื่อเดิมคงครบ ปรับคำอธิบาย3วัตถุดิบให้ตรงกลุ่มมอนและ GenID
ItemMix.ims: คงสูตรเดิม8สูตรทุกไบต์ เพิ่มสูตร362สูตร รวม370สูตร ไม่ชนkey/ส่วนผสมเดิม
glogic.rcc: รวมสามไฟล์ข้างต้น เก็บสมาชิกอื่นรวมสกิลล่าสุดไว้ครบ
ClientและServerใช้ไฟล์ข้อมูลชุดเดียวกัน วางตาม Data/Glogic

สูตรขั้น2: ของฐาน195หนึ่งชิ้น + เศษโลหะ20 + แกนน้ำแข็ง5 + ผลึกเวฟ5 + เงิน100000
สูตรขั้น3: ของขั้น2หนึ่งชิ้น + เศษโลหะ60 + แกนน้ำแข็ง30 + ผลึกเวฟ30 + เงิน500000
อัตราสำเร็จ100% เลเวล260 RecipeKey280000..280361
ระบบ Global260 รับอุปกรณ์ไม่ตีบวก/ไม่มีออปสุ่ม/ไม่มีคอสตูมหรือสีย้อม และครั้งละหนึ่งชิ้น
ยังต้องจัด NPC และแหล่งดรอปเองตามที่ตกลง ไม่มีการแก้ EXE หรือ SQL ในรอบนี้
ไฟล์ Raw-Unencrypted เป็นไบนารีถอดรหัสสำหรับอ้างอิง ต้องเข้ารหัสภายในคืนก่อนโหลดเกม/Editor
ไฟล์ Ready/Data/Glogic เป็นรูปแบบที่เกม/Editor ใช้
'''
    write_new(OUT/'Docs/Drop-Categories-TH.txt',guide.encode('utf-8-sig'))
    report={'status':'DATA_PREPARED_NOT_PLACED','changedItems':touched,'itemCount':len(records),
            'pairedNewItems':367,'newGenIds':{str(s):g for s,g,*_ in MATERIALS},'oldRecipesPreserved':8,
            'newRecipes':362,'totalRecipes':370,'monsterFilesChanged':False,'sqlUsed':False,'exeChanged':False,
            'originalInputs':hashes,'outputs':{str(p.relative_to(OUT)):sha(p.read_bytes()) for p in OUT.rglob('*') if p.is_file()}}
    if any(sha(Path(p).read_bytes())!=h for p,h in hashes.items()):raise ValueError('Input changed during authoring')
    write_new(OUT/'QA/ItemMixBuildReport.json',js(report))
    write_new(OUT/'Authoring/PrepareGlobal260ItemsMix.py',Path(__file__).read_bytes())
    print(json.dumps({'items':len(records),'genIds':[9001,9002,9003],'mixRecipes':370,'status':report['status']}))

if __name__=='__main__':prepare()

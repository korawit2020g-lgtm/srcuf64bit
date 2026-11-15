"""Export every source-proved aura family as an independent named asset set."""
import json
import csv
import datetime
import io
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

sys.dont_write_bytecode=True
import PackageInterItemSets as package
import RepairInterItemSets as repair

ROOT=Path(__file__).resolve().parents[1]
AUDIT=ROOT/'test-results/InterAuraSets-20261030-01'
OUTPUT=ROOT/'INTER-AuraSets-RefreshTools-20261030-01'


def validate_hierarchies(plan):
    probe=repair.AUDIT/'NativeTools/ProbeInterMeshHierarchy.exe'
    files={a['file']:a for a in plan['assets'] if Path(a['path']).suffix.lower()=='.x'}
    rows=[]
    for filename,node in sorted(files.items()):
        result=subprocess.run([str(probe),str(package.DLL),filename],capture_output=True,text=True,timeout=45)
        lines=[json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
        if result.returncode or len(lines)!=1 or lines[0]['status']!='PASS':
            raise ValueError('Aura native hierarchy validation failed: '+filename)
        rows.append({**lines[0],'asset':node['path'],'sha256':node['sha256']})
    report={'passed':len(rows),'tests':rows,'device':'D3D9 NULLREF',
            'rendered':False,'sourceModified':False}
    (AUDIT/'AuraHierarchy-NULLREF.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    return report


def write_package(plan):
    archive=OUTPUT.with_suffix('.zip')
    if OUTPUT.exists() or archive.exists():
        raise ValueError('Aura output already exists; preserve the previous package')
    hierarchy=validate_hierarchies(plan)
    # The shared planner also inventories the wider flat item-update package.
    # Those unrelated roots and its historical X count do not describe this
    # deliberately selected aura catalog.
    plan={k:v for k,v in plan.items() if k not in
          ('updatedPrimaryAssets','unlinkedPrimaryAssets','nativeXPassed')}
    plan['nativeHierarchyPassed']=hierarchy['passed']
    if shutil.disk_usage(ROOT).free < 2*plan['totalDuplicatedBytes']+1024**3:
        raise ValueError('Insufficient space for aura copies and ZIP')
    groups=json.loads((AUDIT/'aura-groups.json').read_text(encoding='utf-8'))
    group_by_id={(i['main'],i['sub']):g for g in groups for i in g['items']}
    nodes={n['key']:n for n in plan['assets']}
    now=datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=7))).replace(microsecond=0)
    OUTPUT.mkdir()
    index=[]
    total_files=0
    for bundle in plan['sets']:
        folder=OUTPUT/bundle['directory']
        folder.mkdir(parents=True)
        files=[]
        paths=set()
        for key in bundle['closure']:
            node=nodes[key]
            if package.normal(node['path']) in paths:
                continue
            paths.add(package.normal(node['path']))
            target=folder/package.safe(node['path'])
            target.parent.mkdir(parents=True,exist_ok=True)
            with Path(node['file']).open('rb') as src,target.open('xb') as dst:
                shutil.copyfileobj(src,dst)
            if package.sha(target.read_bytes())!=node['sha256']:
                raise ValueError('Aura payload hash mismatch: '+str(target))
            files.append({k:node[k] for k in ('path','sha256','bytes','source')})
        total_files+=len(files)
        root_files=[nodes[key]['path'] for key in bundle['roots']]
        abfs=sorted({nodes[key]['path'] for key in bundle['closure'] if Path(nodes[key]['path']).suffix.lower()=='.abf'})
        group=group_by_id[(bundle['items'][0]['main'],bundle['items'][0]['sub'])]
        manifest={'name':bundle['title'],'number':bundle['number'],'status':bundle['status'],
                  'sourceFamily':group['groupKey'],'posterSet':group['posterSet'],
                  'items':[{k:i[k] for k in ('main','sub','name','nameKey')} for i in bundle['items']],
                  'rootAssets':root_files,'fullEffectContainers':abfs,'files':files,
                  'issues':bundle['issues'],'warnings':bundle.get('warnings',[]),
                  'baseClientReferences':bundle['baseClientReferences'],
                  'nativeHierarchyChecked':True,'rendered':False}
        (folder/'Item.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
        with (folder/'Files.csv').open('w',encoding='utf-8-sig',newline='') as stream:
            writer=csv.DictWriter(stream,fieldnames=['path','sha256','bytes','source'])
            writer.writeheader();writer.writerows(files)
        variants='\n'.join(f"{i['main']}/{i['sub']}  {i['name']}" for i in bundle['items'])
        text=(f"{bundle['number']:03d}. {bundle['title']}\nสถานะ: {bundle['status']}\n\n"
              f"รหัส/ชื่อจากไฟล์ไอเท็มต้นฉบับ\n{variants}\n\n"
              f"ไฟล์ประกอบ {len(files)} ไฟล์ รวมโมเดล texture effect animation ที่อ้างถึง\n"
              'นำ Data/Textures/Sounds ของชุดนี้ลง client สำเนาที่ใช้กับเครื่องมือ โดยคงพาธเดิม\n'
              'ไฟล์หลัก\n'+'\n'.join(root_files)+'\n\n')
        if abfs:
            text+=('เปิดเอฟเฟกต์รวมด้วย EditorSkinChar หน้า ABF แล้วเลือก\n'+'\n'.join(abfs)+'\n'
                   'ไฟล์ ABL ใช้หน้า ABL สำหรับการผูกเอฟเฟกต์กับตัวละครชาย/หญิง\n')
        else:
            text+='ใช้ EditorSkinPiece เปิด CPS หลักชาย/หญิงตามรายการด้านบน\n'
        text+=('EditorSkinPiece เปิด APS/CPS เป็นส่วนย่อย จึงอาจแสดงเอฟเฟกต์เพียงบางส่วน\n'
               'Ready หมายถึงโครงสร้างและไฟล์อ้างอิงที่รองรับผ่าน ไม่ใช่ผลเรนเดอร์ GUI/เกมจริง\n'
               'ตรวจ native geometry ด้วย D3D9 NULLREF และข้อมูลภาพด้วย D3DX9 แล้ว ไม่ได้ทดสอบภาพเคลื่อนไหวใน GUI\n'
               'ไม่มี item.isf/ตารางเกม/EXE/ฐานข้อมูลในชุดนี้ ไอคอนและโมเดลของตกพื้นใช้จาก client ฐาน\n')
        if bundle['issues']:
            text+='\nยังมีปัญหา ห้ามถือว่าชุดนี้ครบ ดู issues ใน Item.json\n'+json.dumps(bundle['issues'],ensure_ascii=False,indent=2)+'\n'
        if bundle.get('warnings'):
            text+='\nข้อจำกัด\n'+json.dumps(bundle['warnings'],ensure_ascii=False,indent=2)+'\n'
        (folder/'README-TH.txt').write_text(text,encoding='utf-8-sig')
        for item in bundle['items']:
            index.append({'ลำดับ':bundle['number'],'ชื่อชุด':bundle['title'],'ชื่อไอเท็ม':item['name'],
                          'รหัสไอเท็ม':f"{item['main']}/{item['sub']}",'สถานะ':bundle['status'],
                          'ไฟล์หลัก':' | '.join(root_files),'โฟลเดอร์':bundle['directory']})
    with (OUTPUT/'รายการออร่า.csv').open('w',encoding='utf-8-sig',newline='') as stream:
        writer=csv.DictWriter(stream,fieldnames=list(index[0]))
        writer.writeheader();writer.writerows(index)
    (OUTPUT/'Sets.json').write_text(json.dumps({'createdAtBangkok':now.isoformat(),**plan},ensure_ascii=False,indent=2),encoding='utf-8')
    validation=OUTPUT/'Validation'
    validation.mkdir()
    for name in ('aura-groups.json','AuraRootValidation.json','SetNativeTextures.txt','AuraHierarchy-NULLREF.json',
                 'MissingAuraTextureSearch.json','Line2BoneValidation.json'):
        shutil.copyfile(AUDIT/name,validation/name)
    summary=(f"แพ็กออร่า INTER แยกตามชุด — {now:%d/%m/%Y %H:%M} ประเทศไทย\n\n"
             f"{len(plan['sets'])} กลุ่ม / {plan['itemIDs']} รหัสไอเท็ม\n"
             f"Ready {plan['statusCounts'].get('Ready',0)} / NeedsReview {plan['statusCounts'].get('NeedsReview',0)}\n\n"
             'รวมสร้อยจอมมารอสูร สร้อยกงล้อจักรกล สร้อยมังกรทองเทวะ และสร้อยราชามังกรขาว [Secret] ในภาพอ้างอิง\n'
             'มีออร่าประกายดาว หิ่งห้อย มินิฮาร์ท ฟองสบู่ หูฟังสีฟ้า ไฟโลกันตร์ แบล็คโลกันตร์ จอมมารโลหิต จอมมารทมิฬ และผู้พิทักษ์เวหา\n'
             'แต่ละชุดมีไฟล์ประกอบตามการอ้างอิง พร้อม Item.json, Files.csv และวิธีเปิดเฉพาะชุด\n'
             'ใช้กับ client สำเนาสำหรับเครื่องมือ วาง Data/Textures/Sounds ตามโครงสร้างเดิม\n'
             'เอฟเฟกต์หลายชิ้นให้เปิด EditorSkinChar หน้า ABF/ABL ตาม README ภายในชุด\n'
             'ชื่อชุดและชาย/หญิงอ้างจากไฟล์ต้นทาง ไม่ได้สร้างออร่าใหม่หรือแปลง item.isf\n\n'
             f"ผลตรวจ: ภาพ {plan['nativeImagesPassed']} ไฟล์ผ่าน D3DX9; geometry/skeleton {hierarchy['passed']} ไฟล์ผ่าน D3D9 NULLREF\n"
             'Ready คือผ่านการตรวจโครงสร้าง/ไฟล์อ้างอิงที่รองรับ ยังไม่ได้ทดสอบเรนเดอร์ GUI หรือเข้าเกมจริง\n'
             'NeedsReview มีปัญหาที่ระบุใน Item.json และยังไม่ถือว่าครบ\n'
             'ไฟล์ต้นฉบับ INTER และ Refresh ไม่ถูกแก้ไข\n')
    (OUTPUT/'README-TH.txt').write_text(summary,encoding='utf-8-sig')
    for path in OUTPUT.rglob('*'):
        if path.is_file():os.utime(path,(now.timestamp(),now.timestamp()))
    with zipfile.ZipFile(archive,'x',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for path in sorted(OUTPUT.rglob('*')):
            if path.is_file():
                info=zipfile.ZipInfo(path.relative_to(OUTPUT).as_posix(),now.timetuple()[:6])
                info.compress_type=zipfile.ZIP_DEFLATED
                z.writestr(info,path.read_bytes(),compresslevel=6)
    archive_bytes=archive.read_bytes()
    with zipfile.ZipFile(io.BytesIO(archive_bytes)) as z:
        if z.testzip() is not None:raise ValueError('Aura ZIP CRC failed')
    verification={'archive':str(archive),'bytes':len(archive_bytes),'sha256':package.sha(archive_bytes),
                  'createdAtBangkok':now.isoformat(),'sets':len(plan['sets']),'itemIDs':plan['itemIDs'],
                  'statusCounts':plan['statusCounts'],'copiedAssetFiles':total_files,
                  'nativeImagesPassed':plan['nativeImagesPassed'],'nativeHierarchyPassed':hierarchy['passed'],
                  'allCopiedPayloadHashesMatch':True,'zipCRC':'PASS','guiEditorRendered':False,
                  'sourceModified':False}
    (ROOT/(OUTPUT.name+'-Verification.json')).write_text(json.dumps(verification,indent=2),encoding='utf-8')
    print('AURA_PACKAGE_COMPLETE',json.dumps(verification),flush=True)


def main():
    plan_only='--plan-only' in sys.argv
    repair.prepare()
    rows=json.loads((AUDIT/'aura-items.json').read_text(encoding='utf-8'))
    if len(rows)!=50:
        raise ValueError('Aura source index changed; review the selected families')
    (AUDIT/'linked-items.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
    original=ROOT/'test-results/InterItemSets-20261030-01/index-audit.json'
    audit=json.loads(original.read_text(encoding='utf-8'))
    audit['selection']='Source-name-proved aura families plus the four referenced poster necklaces'
    audit['linkedItems']=len(rows)
    (AUDIT/'index-audit.json').write_text(json.dumps(audit,ensure_ascii=False,indent=2),encoding='utf-8')
    package.AUDIT=AUDIT
    package.OUTPUT=OUTPUT
    package.Catalog=repair.RepairCatalog
    argv=sys.argv
    try:
        sys.argv=[argv[0],'--plan-only']
        package.main()
    finally:
        sys.argv=argv
    if not plan_only:
        write_package(json.loads((AUDIT/'SetPlan.json').read_text(encoding='utf-8')))


if __name__=='__main__':main()

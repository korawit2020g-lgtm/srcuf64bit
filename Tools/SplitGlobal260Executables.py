"""Organize current main-path EXEs for the user; no builds, launches or SQL."""
from pathlib import Path
from datetime import datetime,timedelta,timezone
import hashlib,json,os,struct,zipfile

GAME=Path('D:/Global Ran/Global Ran 195')
LATEST=GAME/'Global260-Latest'
BIN=LATEST/'Binaries'
def sha(data):return hashlib.sha256(data).hexdigest().upper()
def new(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('xb') as f:f.write(data)
def js(value):return json.dumps(value,ensure_ascii=False,indent=2).encode('utf-8')

def main():
    stamp=datetime.now(timezone(timedelta(hours=7))).strftime('%Y%m%d-%H%M%S')
    state_path=LATEST/'LATEST.json';readme_path=LATEST/'README-TH.txt'
    original_state=state_path.read_bytes();original_readme=readme_path.read_bytes()
    state=json.loads(original_state.decode('utf-8'))
    backup=GAME/'_Backup'/('Global260-Before-ExeSplit-'+stamp)
    zip_path=LATEST/'EXE-Client-Server-20261111.zip'
    if (BIN/'Client').exists() or (BIN/'Server').exists() or zip_path.exists():raise ValueError('Preserve existing organized files')
    rows=[];payloads={}
    for name in ('MiniA.exe','ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe'):
        source=GAME/name;payload=source.read_bytes();digest=sha(payload)
        if state['protectedUntouched'].get(str(source))!=digest:raise ValueError('Current executable changed; reconcile first: '+name)
        offset=struct.unpack_from('<I',payload,60)[0]
        if payload[:2]!=b'MZ' or payload[offset:offset+4]!=b'PE\0\0':raise ValueError('Invalid executable')
        machine=struct.unpack_from('<H',payload,offset+4)[0]
        side='Client' if name=='MiniA.exe' else 'Server'
        if machine!=(0x14c if side=='Client' else 0x8664):raise ValueError('Architecture mismatch')
        relative=side+'/'+name;payloads[relative]=payload
        rows.append({'path':relative,'source':str(source),'architecture':'x86' if side=='Client' else 'x64',
                     'sha256':digest,'bytes':len(payload),'revision06BuiltArtifact':name=='ServerField.exe',
                     'provenance':'CURRENT_MAIN_PATH_EXECUTABLE'})
    new(backup/'Global260-Latest/LATEST.json',original_state)
    new(backup/'Global260-Latest/README-TH.txt',original_readme)
    for relative,payload in payloads.items():new(BIN/relative,payload)
    summary='''Global260 — สรุปงานและ EXE แยก Client/Server
โฟลเดอร์หลัก: D:/Global Ran/Global Ran 195

EXE ที่จัดแยก
Global260-Latest/Binaries/Client/MiniA.exe                    x86
Global260-Latest/Binaries/Server/ServerAgent.exe              x64
Global260-Latest/Binaries/Server/ServerField.exe              x64
Global260-Latest/Binaries/Server/ServerLogin.exe              x64
Global260-Latest/Binaries/Server/ServerSession.exe            x64

ทั้งห้าไฟล์เป็นสำเนาที่ตรวจ SHA256 ตรงกับไฟล์ที่โฟลเดอร์หลัก ณ เวลาจัดชุด
ServerField.exe มีงานรอบ06ล่าสุด ส่วน MiniA/Agent/Login/Session เป็นตัวใช้งานเดิมที่คงไว้
รอบ05/06บิลด์เซิร์ฟเวอร์ x64 ผ่านทั้ง4ตัว แต่เลือกวางเฉพาะ ServerField ที่มีงานเปลี่ยน
Client ไม่ได้ rebuild ในรอบ05/06 การจัดแยกครั้งนี้ไม่มีการบิลด์หรือเปลี่ยน EXE หลักเพิ่ม
ให้นำ EXE ไปใช้คู่กับ Data, DLL และไฟล์ตั้งค่าเดิมที่ตรงชุดของแต่ละฝั่ง
ZIP ชุดนี้เก็บเฉพาะ EXE กับสรุป/manifest; ข้อมูล RCC และไฟล์ดิบอยู่จุดล่าสุดตามด้านล่าง

สิ่งที่ทำแล้ว
1. ฐาน260/237
   เตรียม EXP261แถวให้ใช้ดัชนีเลเวล260ได้ คงค่าช่วงเดิมและเพิ่มตัวตรวจข้อมูล
   ตรวจสกิลเรียนถึง237สำหรับบิตคลาส0..13 ไม่ได้ออกแบบสกิลใหม่ในงานนี้
2. ไอเท็มและสูตรฉบับร่าง
   วัตถุดิบ5ชนิด อุปกรณ์สองขั้น362ชิ้นจากฐาน195ที่เปิดใช้181ชิ้น และสูตร362สูตร
   ขั้น2/3เพิ่มค่าบวกของโจมตี ป้องกัน แม่นยำ หลบหลีกเป็น108%/115%ของฐานเดิม
   รวมไอเท็ม18663รายการพร้อมชื่อ/คำอธิบายภาษาไทยใหม่724รายการ
3. เควสต์/NPCฉบับร่าง
   เควสต์7ไฟล์และบทสนทนา8หน้า ยังไม่ผูก NPC หรือเปิดรับเควสต์/แจกของจริง
   เตรียมโปรไฟล์ดันร่างแยกไว้ ยังไม่เปิดรางวัลใหม่
4. ข้อมูลที่วางล่าสุด
   รวมข้อมูลเข้า GLogic.rcc, Quest/Quest.rcc, NpcTalk/NpcTalk.rcc และไฟล์แยก
   วางที่ Data/Glogic ของโฟลเดอร์หลักแล้ว และเก็บการอัปเดตสกิลที่มีเพิ่มไว้ครบ
   ไฟล์ถอดรหัส: Global260-Latest/Raw-Unencrypted
   ไฟล์รูปแบบเกม/Editor: Global260-Latest/Loose-GameFormat
   RCCล่าสุด: Global260-Latest/Encrypted-RCC
5. ตรวจเงื่อนไขผสมฝั่งเซิร์ฟเวอร์ — รอบ05
   ตรวจสูตร เลเวล260 เงิน จำนวนวัตถุดิบ พื้นที่กระเป๋า และจำกัดครั้งละหนึ่งชิ้น
   ป้องกันการใช้ของตีบวก ออปสุ่ม คอสตูม หรือสีที่แก้ไขแล้วเป็นวัตถุดิบ
   ตรวจซ้ำก่อนทำรายการจริงในระบบผลิตแบบตั้งเวลา
6. ธุรกรรมในหน่วยความจำ — รอบ06
   ทำการใส่ผลลัพธ์/หักวัตถุดิบในสำเนากระเป๋า ก่อนสลับกระเป๋าจริงกับยอดเงิน
   ถ้าไม่ผ่าน ของ/เงินเดิมไม่เปลี่ยน ส่งแพ็กเก็ตและบันทึกเส้นทางหลังสำเร็จ
   รักษาข้อมูลของอื่นในกระเป๋า ใช้ตัวนับรหัสที่รองรับ และปิดขณะเทรด/เปิดร้าน

ผลตรวจ
สูตรจริง362สูตรทั้งสองทาง รวม724ครั้งต่อสถาปัตยกรรม ผ่าน x86/x64
จำลองล้มเหลว42กรณี ตรวจส่งซ้ำไม่ซ้ำของ และตรวจเงื่อนไข41สถานการณ์ต่อขั้น
บิลด์โซลูชัน Server-x64 ผ่าน; ยังไม่ได้ทดสอบเล่นจริงหรือบันทึก/โหลดจากฐานข้อมูล
ซอร์สและหลักฐานรอบล่าสุด: Global260-Latest/Revisions/06-Transaction

สถานะที่ยังเหลือ
สูตรใหม่ยังแยกใน global260-recipes.ims ยังไม่เปิดเข้า ItemMix.ims ที่ใช้จริง
เควสต์/รางวัลดัน/รายวันรายสัปดาห์ระดับบัญชี และจุติใหม่ยังไม่เปิด
ธุรกรรมรอบ06สำเร็จพร้อมกันในหน่วยความจำ ยังไม่รับรองการกู้คืนหลังเครื่อง/โปรเซสหยุด
จุติเดิม260กลับ200ใช้50แต้มคงเดิม ไม่แก้ SQL และไม่เชื่อม DB ระหว่างทำงาน
'''
    new(BIN/'SUMMARY-TH.txt',summary.encode('utf-8-sig'))
    manifest={'status':'ORGANIZED_CURRENT_MAIN_PATH_EXECUTABLES','createdBangkok':stamp,
              'sqlUsed':False,'executablesRebuiltDuringSplit':False,'mainExecutablesChanged':False,'files':rows}
    new(BIN/'EXE-MANIFEST.json',js(manifest))
    with zipfile.ZipFile(zip_path,'x',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for relative,payload in payloads.items():z.writestr(relative,payload)
        for name in ('SUMMARY-TH.txt','EXE-MANIFEST.json'):z.write(BIN/name,name)
    with zipfile.ZipFile(zip_path) as z:
        for row in rows:
            if sha(z.read(row['path']))!=row['sha256']:raise ValueError('ZIP mismatch')
    for row in rows:
        if sha((BIN/row['path']).read_bytes())!=row['sha256'] or sha(Path(row['source']).read_bytes())!=row['sha256']:
            raise ValueError('Executable changed during copy')
    state['executableFolders']={'client':str(BIN/'Client'),'server':str(BIN/'Server'),
                                 'manifest':str(BIN/'EXE-MANIFEST.json'),'zip':str(zip_path)}
    def replace(path,data):
        temp=path.with_name(path.name+'.exe-split-new');new(temp,data);os.replace(temp,path)
    if state_path.read_bytes()!=original_state or readme_path.read_bytes()!=original_readme:raise ValueError('Latest metadata changed concurrently')
    replace(state_path,js(state))
    tail='\nEXE แยกฝั่งล่าสุด: Binaries/Client และ Binaries/Server\nสรุปงาน: Binaries/SUMMARY-TH.txt\nทั้งสองโฟลเดอร์เก็บสำเนา EXE ที่ตรงกับโฟลเดอร์หลัก ไม่เปลี่ยนตัวเกมหลักในการจัดแยกรอบนี้\n'
    replace(readme_path,original_readme+tail.encode('utf-8'))
    print(json.dumps({'client':str(BIN/'Client'),'server':str(BIN/'Server'),'files':len(rows),
                      'zip':str(zip_path),'zipBytes':zip_path.stat().st_size,'summary':str(BIN/'SUMMARY-TH.txt'),
                      'mainExecutablesChanged':False,'sqlUsed':False},indent=2))

if __name__=='__main__':main()

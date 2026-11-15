from pathlib import Path
import collections,configparser,hashlib,json,re,subprocess,xml.etree.ElementTree as ET

source=Path(r'D:\RAN RETURN 150\RAN RETURN 150')
review=Path(r'F:\srcuf64bit\change-reviews\DungeonNames-20261102-01')
out=Path(r'F:\srcuf64bit\DungeonNames-20261102-01')
assert not out.exists()
out.mkdir()
enc=bytes((((b^0x55)+0xAF)&255) for b in range(256))
dec=bytes((((b-0xAF)&255)^0x55) for b in range(256))
raw=(review/'Backup/Data/Gui/gameintext.xml').read_bytes();plain=raw.translate(dec)
assert plain.translate(enc)==raw and plain.startswith(b'<?xml')

texts={
 'MONSTER_HUNT_TITLE':'เมืองหิมะ',
 'MONSTER_HUNT_OBJECTIVE':'รวมปาร์ตี้ล่ามอนสเตอร์และบอสในเมืองหิมะ',
 'MONSTER_HUNT_DETAIL_TITLE':'รายละเอียดเมืองหิมะ',
 'MONSTER_HUNT_DETAIL_1':'ร่วมทีมล่ามอนสเตอร์และบอสในเมืองหิมะ',
 'MONSTER_HUNT_DETAIL_2':'พื้นที่ PvE ผู้เล่นโจมตีกันไม่ได้',
 'MONSTER_HUNT_DETAIL_3':'เมื่อหมดเวลากิจกรรม ระบบจะส่งกลับ',
 'MONSTER_HUNT_BATTLE_START':'กิจกรรมเมืองหิมะเริ่มแล้ว',
 'MONSTER_HUNT_BATTLE_TIME_REMAIN':'กิจกรรมสิ้นสุดใน: %02d:%02d',
 'MONSTER_HUNT_CANCEL_BUTTON':'ยกเลิก',
 'MONSTER_HUNT_DAILY_LIMIT':'สิทธิ์เข้าเมืองหิมะของวันนี้หมดแล้ว',
 'MONSTER_HUNT_DAILY_STATUS':'สิทธิ์เข้า: %d/%d  รีเซ็ต: %d/%d',
 'MONSTER_HUNT_DAILY_STATUS_UNLIMITED':'สิทธิ์เข้า: %d/%d  รีเซ็ตไม่จำกัด',
 'MONSTER_HUNT_ENDED':'กิจกรรมเมืองหิมะจบแล้ว ระบบจะส่งกลับ',
 'MONSTER_HUNT_LEADER_REQUIRED':'ให้หัวหน้าปาร์ตี้เป็นผู้เปิดห้องเมืองหิมะ',
 'MONSTER_HUNT_LEVEL_REQ':'เลเวลขั้นต่ำ: %d',
 'MONSTER_HUNT_MEMBER_LEVEL_LOW':'สมาชิกบางคนเลเวลไม่ถึงเกณฑ์เข้าเมืองหิมะ',
 'MONSTER_HUNT_MEMBER_OFFLINE':'สมาชิกต้องออนไลน์และอยู่ใน Field เดียวกัน',
 'MONSTER_HUNT_NEXT_TIME':'กิจกรรมครั้งถัดไป: %s',
 'MONSTER_HUNT_PARTY_REQUIRED':'ต้องมีปาร์ตี้ตามจำนวนขั้นต่ำเพื่อเข้าเมืองหิมะ',
 'MONSTER_HUNT_PLAYER_LIMIT':'ผู้เล่นสูงสุด: %d',
 'MONSTER_HUNT_REGISTER_ALREADY':'คุณเข้าร่วมเมืองหิมะแล้ว',
 'MONSTER_HUNT_REGISTER_BUTTON':'เข้าร่วม',
 'MONSTER_HUNT_REGISTER_CANCELLED':'ยกเลิกเข้าร่วมเมืองหิมะแล้ว',
 'MONSTER_HUNT_REGISTER_FULL':'เมืองหิมะมีผู้เข้าร่วมเต็มแล้ว',
 'MONSTER_HUNT_REGISTER_INVALID_CHAR':'ข้อมูลตัวละครไม่ถูกต้อง',
 'MONSTER_HUNT_REGISTER_LEVEL_LOW':'เลเวลของคุณยังไม่ถึงเกณฑ์เข้าเมืองหิมะ',
 'MONSTER_HUNT_REGISTER_NOT_OPEN':'เมืองหิมะยังไม่เปิดให้เข้าร่วม',
 'MONSTER_HUNT_REGISTER_OPEN':'เมืองหิมะเปิดให้เข้าร่วมแล้ว',
 'MONSTER_HUNT_REGISTER_SUCCESS':'เข้าร่วมเมืองหิมะสำเร็จ',
 'MONSTER_HUNT_REGISTER_TIME_REMAIN':'ปิดรับเข้าร่วมใน: %02d:%02d',
 'MONSTER_HUNT_REJOIN_BUTTON':'กลับเข้าดัน',
 'MONSTER_HUNT_REJOIN_DISABLED':'ไม่สามารถกลับเข้าเมืองหิมะได้ในขณะนี้',
 'MONSTER_HUNT_REJOIN_NOT_REGISTERED':'คุณยังไม่ได้เข้าร่วมเมืองหิมะรอบนี้',
 'MONSTER_HUNT_REJOIN_SUCCESS':'กำลังกลับเข้าเมืองหิมะ',
 'MONSTER_HUNT_RESET_ALREADY':'ยังไม่สามารถรีเซ็ตเมืองหิมะซ้ำได้ในขณะนี้',
 'MONSTER_HUNT_RESET_DB_ERROR':'รีเซ็ตสิทธิ์เมืองหิมะไม่สำเร็จ กรุณาลองใหม่',
 'MONSTER_HUNT_RESET_INVALID_ITEM':'ไม่พบบัตรรีเซ็ตเมืองหิมะที่กำหนด',
 'MONSTER_HUNT_RESET_SUCCESS':'รีเซ็ตสิทธิ์เข้าเมืองหิมะสำเร็จ',
 'MONSTER_HUNT_ROOM_CREATE_FAILED':'เปิดห้องเมืองหิมะไม่สำเร็จ กรุณาลองใหม่',
 'MONSTER_HUNT_STATE_BATTLE':'กำลังดำเนินกิจกรรม',
 'MONSTER_HUNT_STATE_ENDED':'ปิดกิจกรรม',
 'MONSTER_HUNT_STATE_REGISTER':'เปิดให้เข้าร่วม',
 'MONSTER_HUNT_TIME_REMAIN':'เหลือเวลา: %02d:%02d',
 'ABYSS_INVASION_TITLE':'มอนเตอร์เวฟ',
 'ABYSS_INVASION_OBJECTIVE':'ฝ่ามอนสเตอร์ 10 เวฟ และโค่นบอสสองเวฟสุดท้าย',
 'ABYSS_INVASION_DETAIL_TITLE':'รายละเอียดมอนเตอร์เวฟ',
 'ABYSS_INVASION_DETAIL_1':'10 เวฟ เวฟละ 15 นาที เคลียร์แล้วขึ้นเวฟถัดไป',
 'ABYSS_INVASION_DETAIL_2':'เวฟ 1-8 เป็นมอนทั่วไป เวฟ 9-10 เป็นบอส',
 'ABYSS_INVASION_DETAIL_3':'หมดเวลาเวฟจะจบรอบ ฆ่าบอสสุดท้ายเพื่อผ่านดัน',
 'ABYSS_INVASION_DAILY_STATUS':'สิทธิ์เข้า: %d/%d  รีเซ็ต: %d/%d',
 'ABYSS_INVASION_DAILY_STATUS_UNLIMITED':'สิทธิ์เข้า: %d/%d  รีเซ็ตไม่จำกัด',
 'ABYSS_INVASION_ENTER_BUTTON':'เข้าร่วม',
 'ABYSS_INVASION_LEVEL_REQ':'เลเวลขั้นต่ำ: %d',
 'ABYSS_INVASION_REJOIN_BUTTON':'กลับเข้าดัน',
 'ABYSS_INVASION_STATE_BATTLE':'กำลังต่อสู้',
 'ABYSS_INVASION_STATE_OPEN':'พร้อมเข้าร่วม',
 'ABYSS_INVASION_TIME_REMAIN':'เหลือเวลา: %02d:%02d',
 'ABYSS_INVASION_WAVE_STATUS':'เวฟ: %d/%d',
}
extra={
 'ABYSS_INVASION_RESET_DB_ERROR':'รีเซ็ตสิทธิ์มอนเตอร์เวฟไม่สำเร็จ กรุณาลองใหม่',
 'ABYSS_INVASION_RESET_SUCCESS':'รีเซ็ตสิทธิ์เข้ามอนเตอร์เวฟสำเร็จ',
 'ABYSS_INVASION_RESET_ALREADY':'ยังไม่สามารถรีเซ็ตมอนเตอร์เวฟซ้ำได้ในขณะนี้',
 'ABYSS_INVASION_RESET_INVALID_ITEM':'ไม่พบบัตรรีเซ็ตมอนเตอร์เวฟที่กำหนด',
 'INSTANCE_DUNGEON_WAVE_FORMAT':'เวฟ %u/%u',
 'INSTANCE_DUNGEON_TIME_FORMAT':'เหลือเวลา %02u:%02u',
 'MONSTER_HUNT_INSTANCE_MODE':'ดันเจี้ยนปาร์ตี้',
}
pattern=rb'<SENTENSE\b[^>]*>.*?</SENTENSE>'
def key(block):return re.search(rb'\bId="([^"]+)"',block).group(1).decode('ascii')
blocks=re.findall(pattern,plain,re.S)
existing=collections.Counter(key(b) for b in blocks)
assert set(texts)=={k for k in existing if k.startswith(('MONSTER_HUNT','ABYSS_INVASION'))}
assert len(texts)==58 and all(existing[k]==1 for k in texts)
assert all(k not in existing for k in extra)
placeholder=re.compile(r'%(?:[-+ #0]*\d*(?:\.\d+)?)?(?:I64|ll|l|h)?[diuoxXfFeEgGcs]')
changes=[]
def replace_block(match):
    block=match.group();k=key(block)
    if k not in texts:return block
    values=list(re.finditer(rb'(<VALUE\s+Lang="Common"[^>]*>)(.*?)(</VALUE>)',block,re.S))
    assert len(values)==1,k
    value=values[0];old=value.group(2).decode('utf-8');new=texts[k]
    assert placeholder.findall(old)==placeholder.findall(new),(k,old,new)
    assert new.encode('cp874').decode('cp874')==new
    encoded=new.encode('utf-8')
    changes.append(dict(key=k,before=old,after=new,placeholders=placeholder.findall(new)))
    return block[:value.start(2)]+encoded+block[value.end(2):]
modified=re.sub(pattern,replace_block,plain,flags=re.S)
assert len(changes)==58
for k,v in extra.items():assert v.encode('cp874').decode('cp874')==v
addition=b'\r\n'+b'\r\n'.join(('<SENTENSE Ver="1" Id="'+k+'"><VALUE Lang="Common">'+v+'</VALUE></SENTENSE>').encode('utf-8') for k,v in extra.items())+b'\r\n'
assert modified.count(b'</TEXT>')==1
modified=modified.replace(b'</TEXT>',addition+b'</TEXT>')
def unrelated(data):
    return re.sub(pattern,lambda m:b'' if key(m.group()) in texts or key(m.group()) in extra else m.group(),data,flags=re.S)
# Removing the seven appended nodes leaves only the added whitespace; remove
# that exact suffix and compare all original non-target bytes verbatim.
without_addition=modified.replace(addition,b'',1)
assert unrelated(without_addition)==unrelated(plain)
newcounter=collections.Counter(key(b) for b in re.findall(pattern,modified,re.S))
assert sum(max(0,c-1) for c in newcounter.values())==sum(max(0,c-1) for c in existing.values())
safe=re.sub(rb'&(?!(?:amp|lt|gt|apos|quot|#\d+|#x[0-9A-Fa-f]+);)',b'&amp;',modified)
ET.fromstring(safe)
ready=out/'Client-x86/Data/Gui/gameintext.xml';ready.parent.mkdir(parents=True,exist_ok=True)
ready.write_bytes(modified.translate(enc))
assert ready.read_bytes().translate(dec)==modified
(review/'gameintext.after.xml').write_bytes(modified)
(review/'TextChanges.json').write_text(json.dumps(dict(changed=changes,added=extra),ensure_ascii=False,indent=2),encoding='utf-8')

def ini_semantics(data):
    p=configparser.ConfigParser(interpolation=None,strict=True);p.read_string(data.decode('utf-8-sig'))
    return {s:dict(p[s]) for s in p.sections()}
ini_changes=[]
for name in ('mh1.ini','AbyssInvasion.ini'):
    raw_ini=(review/'Backup/Data/glogicserver'/name).read_bytes();text=raw_ini.decode('utf-8-sig')
    if name=='mh1.ini':
        text=text.replace('ดันเจี้ยนล่ามอนสเตอร์ (Monster Hunt)','เมืองหิมะ').replace('ดันเจี้ยนล่ามอนสเตอร์','เมืองหิมะ').replace('Monster Hunt','เมืองหิมะ')
    else:
        text=text.replace('ศึกบุกแดนอเวจี (Abyss Invasion)','มอนเตอร์เวฟ').replace('ศึกบุกแดนอเวจี','มอนเตอร์เวฟ')
    candidate=text.encode('utf-8')
    assert ini_semantics(candidate)==ini_semantics(raw_ini)
    p=out/'Server-INI/Data/glogicserver'/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(candidate)
    ini_changes.append(dict(name=name,valuesUnchanged=True,SHA256=hashlib.sha256(candidate).hexdigest().upper()))

probe=Path(r'D:\srcuf\_Build\DungeonPort-20261101-01\UI\Global195\Native\NativeGuiProbe.exe')
r=subprocess.run([str(probe),str(ready)],capture_output=True,text=True,timeout=30)
native=[json.loads(line) for line in r.stdout.splitlines()]
assert r.returncode==0 and len(native)==1 and native[0]['status']=='PASS',r.stdout+r.stderr
assert native[0]['duplicateIDs']==27
report=dict(status='PASS',changedTextIDs=len(changes),addedTextIDs=len(extra),oldTextIDCount=sum(existing.values()),
            newTextIDCount=sum(newcounter.values()),baselineDuplicateIDs=27,unrelatedXMLBytesPreserved=True,
            encoding='UTF-8 no BOM; native XML converts to font codepage',allNewThaiStringsCP874RoundTrip=True,
            nativeXML=native,ini=ini_changes,gameplayTested=False,activeFilesModified=False)
(out/'ResourceValidation.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=True,indent=2))

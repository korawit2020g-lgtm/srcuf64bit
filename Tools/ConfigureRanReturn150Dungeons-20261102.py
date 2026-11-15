from pathlib import Path
import configparser,difflib,hashlib,json,shutil

target=Path(r'D:\RAN RETURN 150\RAN RETURN 150\Data\glogicserver')
review=Path(r'F:\srcuf64bit\change-reviews\RanReturn150-Dungeons-20261102-01')
assert target.is_dir() and not review.exists()

def sha(data): return hashlib.sha256(data).hexdigest().upper()
def parse(data):
    p=configparser.ConfigParser(interpolation=None,strict=True)
    p.read_string(data.decode('utf-8-sig'))
    return p

paths={name:target/name for name in ('AbyssInvasion.ini','mh1.ini')}
before={name:p.read_bytes() for name,p in paths.items()}
old={name:parse(data) for name,data in before.items()}
review.mkdir(parents=True)
for name,p in paths.items(): shutil.copy2(p,review/name)

common={
 'ENABLE':'เปิดระบบดันเจี้ยน: 1 = เปิด, 0 = ปิด (ต้องเปิดสวิตช์หลักใน GAME_FEATURE ด้วย)',
 'EVENT_MAP':'เลขแมพดันเจี้ยน = แมพหลัก, แมพย่อย',
 'EVENT_GATE':'หมายเลขประตูเข้าดันเจี้ยน',
 'EXIT_MAP':'แมพปลายทางเมื่อออกดัน = แมพหลัก, แมพย่อย',
 'EXIT_GATE':'หมายเลขประตูปลายทางเมื่อออกดัน',
 'PLAYER_LIMIT':'จำนวนผู้เล่นสูงสุดตามกติกาของดันเจี้ยน',
 'LEVEL_REQ':'เลเวลขั้นต่ำที่เข้าดันได้',
 'MIN_PARTY_MEMBERS':'จำนวนสมาชิกปาร์ตี้ขั้นต่ำที่เข้าดันได้',
 'DAILY_ENTRY_LIMIT':'จำนวนสิทธิ์เข้าดันต่อบัญชีต่อวัน',
 'RESET_UNLIMITED':'1 = ใช้บัตรรีเซ็ตได้ไม่จำกัดครั้งต่อวัน แต่ยังใช้บัตรจริงครั้งละ 1 ใบ',
 'DAILY_RESET_LIMIT':'จำนวนรีเซ็ตสูงสุดต่อวัน ใช้เฉพาะเมื่อ RESET_UNLIMITED = 0',
 'ALLOW_REJOIN':'อนุญาตให้กลับเข้าห้องเดิมเมื่อหลุด: 1 = อนุญาต, 0 = ไม่อนุญาต',
 'RESET_CARD':'เลขไอเท็มบัตรรีเซ็ต = MID, SID',
 'DURATION_BATTLE':'เวลาต่อสู้รวมสูงสุดของห้อง หน่วยวินาที',
 'EXIT_DELAY':'เวลารอก่อนออกดันหลังจบรอบหรือหมดเวลา หน่วยวินาที',
 'END_ON_BOSS_KILL':'คง 0 เพื่อผ่านบอสเวฟ 9 ไปเวฟ 10; เคลียร์เวฟสุดท้ายแล้วดันจบเอง',
 'WAVE_MODE':'2 = เคลียร์มอนทั้งหมดก่อนเริ่มเวฟถัดไป; 1 = อิงเวลารวมตั้งแต่เริ่มห้อง',
 'DAILY_PARTY_MODE':'โหมดเข้าดันแบบปาร์ตี้รายวัน: 1 = เปิด, 0 = ใช้ตารางกิจกรรมเดิม',
 'DURATION_REGISTER':'ระยะเวลาลงทะเบียนของโหมดกิจกรรม หน่วยวินาที',
 'BATTLE_TIME':'ตารางโหมดกิจกรรม = วัน, ชั่วโมง, นาที (1 = อาทิตย์ ถึง 7 = เสาร์)',
}

def translated_event(name,title,overrides=None,extras=None):
    overrides=overrides or {}; extras=extras or {}
    result=[f'; {title}', '; คำอธิบายภาษาไทย: คงชื่อคีย์ภาษาอังกฤษเพื่อให้เซิร์ฟเวอร์อ่านได้',
            '; Agent และ Field ต้องอ่านไฟล์ตั้งค่าชุดเดียวกัน', '[EVENT]']
    in_event=False
    for line in before[name].decode('utf-8-sig').splitlines():
        stripped=line.strip()
        if stripped.startswith('['):
            in_event=stripped.upper()=='[EVENT]'
            continue
        if not in_event or not stripped or stripped.startswith((';','#')) or '=' not in line: continue
        key,value=line.split('=',1); key=key.strip(); value=value.strip()
        note=extras.get(key,common.get(key))
        if note: result.append('; '+note)
        result.append(f'{key} = {overrides.get(key,value)}')
    return result

abyss=translated_event('AbyssInvasion.ini','ศึกบุกแดนอเวจี (Abyss Invasion) — 10 เวฟ เวฟละ 15 นาที',
    {'WAVE_MODE':'2','DURATION_BATTLE':'9600','END_ON_BOSS_KILL':'0'},
    {'DURATION_BATTLE':'เวลารวมเผื่อครบ 10 เวฟ = 9600 วินาที (2 ชั่วโมง 40 นาที); เวฟละ 900 วินาที',
     'RESET_CARD':'บัตรรีเซ็ตศึกบุกแดนอเวจี = MID 950, SID 251'})
abyss+=['','; รูปแบบ MONSTER/BOSS = MID, SID, จำนวน, พิกัดแมพ X, ค่ากลางที่ไม่ใช้, พิกัดแมพ Y',
        '; ใช้พิกัดที่แสดงบนมินิแมพ/EditorLevel ไม่ใช่พิกัดโลก',
        '; START_AFTER ของเวฟแรกนับจากเริ่มห้อง; เวฟอื่นนับหลังเคลียร์เวฟก่อน',
        '; TIME_LIMIT เริ่มหลังมอนเกิด: หมดเวลาแล้วจบดันทั้งรอบ ไม่ข้ามไปเวฟถัดไป',
        '; SPREAD_RADIUS คือรัศมีกระจายเป็นช่องแมพ; 0 = เกิดตรงจุดที่ระบุ']
names=[(1,'ไอ้จอบขุด'),(4,'Mad Wolf (หมาป่าคลั่ง)'),(8,'Big Man (นักโทษ)'),
       (9,'พัศดี'),(10,'ไอ้ค้อนใหญ่ (นักโทษ)'),(11,'Stone Man (นักโทษ)'),
       (14,'นักฆ่าดาบคู่'),(15,'นักฆ่าปืนคู่'),(17,'นักวางเพลิง'),(18,'โจ๋เด็กแนว')]
for number,(sid,name) in enumerate(names,1):
    boss=number>=9
    abyss+=['',f'; เวฟ {number}: CN_040_{sid:03} — {name}'+(' (บอส)' if boss else ''),
            f'[WAVE_{number}]',f'START_AFTER = {10 if number==1 else 0}',
            'TIME_LIMIT = 900',f'SPREAD_RADIUS = {"0.0" if boss else "4.0"}',
            f'{"BOSS" if boss else "MONSTER"} = 40, {sid}, {1 if boss else 15}, 15.0, 0.0, {"7.0" if boss else "13.0"}']

mh=translated_event('mh1.ini','ดันเจี้ยนล่ามอนสเตอร์ (Monster Hunt)',
    extras={'RESET_CARD':'บัตรรีเซ็ตดันเจี้ยนล่ามอนสเตอร์ = MID 950, SID 250',
            'EVENT_MAP':'แมพ Monster Hunt = แมพหลัก, แมพย่อย (คงค่าที่ตั้งไว้)',
            'DURATION_BATTLE':'เวลาต่อสู้ของ Monster Hunt หน่วยวินาที; คงค่าที่ตั้งไว้'})

after={}
for name,lines in [('AbyssInvasion.ini',abyss),('mh1.ini',mh)]:
    newline='\r\n' if b'\r\n' in before[name] else '\n'
    after[name]=(newline.join(lines)+newline).encode('utf-8')

checked={name:parse(data) for name,data in after.items()}
ap=checked['AbyssInvasion.ini']
assert ap.sections()==['EVENT']+[f'WAVE_{i}' for i in range(1,11)]
for key,value in old['AbyssInvasion.ini']['EVENT'].items():
    if key not in ('wave_mode','duration_battle','end_on_boss_kill'):
        assert ap['EVENT'][key]==value,(key,value,ap['EVENT'][key])
assert ap.getint('EVENT','WAVE_MODE')==2 and ap.getint('EVENT','END_ON_BOSS_KILL')==0
assert ap.getint('EVENT','DURATION_BATTLE')==9600
for number,(sid,_) in enumerate(names,1):
    s=ap[f'WAVE_{number}'];boss=number>=9
    assert s.getint('TIME_LIMIT')==900
    assert s.getint('START_AFTER')==(10 if number==1 else 0)
    assert set(s)=={'start_after','time_limit','spread_radius','boss' if boss else 'monster'}
    spawn=[float(x.strip()) for x in s['BOSS' if boss else 'MONSTER'].split(',')]
    assert spawn[:3]==[40,sid,1 if boss else 15]
assert {s:dict(old['mh1.ini'][s]) for s in old['mh1.ini'].sections()}=={s:dict(checked['mh1.ini'][s]) for s in checked['mh1.ini'].sections()}
assert sum(ap.getint(f'WAVE_{i}','TIME_LIMIT')+ap.getint(f'WAVE_{i}','START_AFTER') for i in range(1,11))==9010

for name,p in paths.items():
    assert p.read_bytes()==before[name], 'Config changed during preparation: '+str(p)
    staged=p.with_name(p.name+'.codex-write')
    assert not staged.exists()
    staged.write_bytes(after[name]); staged.replace(p)
    assert p.read_bytes()==after[name]
    diff=''.join(difflib.unified_diff(before[name].decode('utf-8-sig').splitlines(True),
        after[name].decode('utf-8-sig').splitlines(True),fromfile='before/'+name,tofile='after/'+name))
    (review/(name+'.diff')).write_bytes(diff.encode('utf-8'))

report=dict(status='PASS_CONFIGURATION_CHECKS',target=str(target),backup=str(review),
            waves=10,monsterIDs=[f'40/{sid}' for sid,_ in names],normalPerWave=15,bossPerWave=1,
            bossWaves=[9,10],waveSeconds=900,nextWaveDelaySeconds=0,firstWaveDelaySeconds=10,
            waveMode=2,endOnEarlierBossKill=False,roomSeconds=9600,fullLimitsWithDelaysSeconds=9010,
            otherAbyssEventValuesPreserved=True,allMonsterHuntValuesPreserved=True,
            thaiCommentsEncoding='UTF-8 without BOM',serverRestarted=False,gameplayTested=False,
            files=[dict(path=str(paths[n]),beforeSHA256=sha(before[n]),afterSHA256=sha(after[n])) for n in paths])
(review/'Validation.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False,indent=2))

from pathlib import Path
import re,json,hashlib,shutil
root=Path(r'D:\RAN RETURN 150\RAN RETURN 150')
review=Path(r'F:\srcuf64bit\change-reviews\DungeonNames-20261102-01')
assert not review.exists()
review.mkdir(parents=True)
dec=bytes((((b-0xAF)&255)^0x55) for b in range(256))
enc=bytes((((b^0x55)+0xAF)&255) for b in range(256))
names=('gameintext.xml','_inner_competitionui.xml','_inner_monsterhunt.xml','_inner_abyssinvasion.xml','_inner_instance_dungeon_timer.xml')
for name in names:
    source=root/'Data/Gui'/name; raw=source.read_bytes();plain=raw.translate(dec)
    assert plain.startswith(b'<?xml') and plain.translate(enc)==raw
    plain.decode('utf-8')
    dest=review/'Backup/Data/Gui'/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,dest)
    (review/name).write_bytes(plain)
for name in ('mh1.ini','AbyssInvasion.ini'):
    p=review/'Backup/Data/glogicserver'/name;p.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(root/'Data/glogicserver'/name,p)
shutil.copy2(root/'MiniA.exe',review/'Backup/MiniA.exe')
plain=(review/'gameintext.xml').read_bytes()
rows=[]
for block in re.findall(rb'<SENTENSE\b[^>]*>.*?</SENTENSE>',plain,re.S):
    key=re.search(rb'\bId="([^"]+)"',block).group(1).decode('ascii')
    if key.startswith(('MONSTER_HUNT','ABYSS_INVASION','INSTANCE_DUNGEON')):
        values=[(m[0].decode('ascii'),m[1].decode('utf-8')) for m in re.findall(rb'<VALUE\s+Lang="([^"]+)"[^>]*>(.*?)</VALUE>',block,re.S)]
        rows.append(dict(key=key,values=values))
(review/'ExistingDungeonTexts.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
for row in rows: print(row['key']+' = '+str(row['values']))
print('Backup and inspection: '+str(review))

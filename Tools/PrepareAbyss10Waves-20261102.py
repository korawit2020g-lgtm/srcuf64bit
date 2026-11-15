from pathlib import Path
import configparser,json,shutil,hashlib

base=Path(r'D:\Global Ran\Global Ran 195\Abyss-WaveFix-20261101-01\Server-x64\Data\GLogicServer\AbyssInvasion.ini')
out=Path(r'F:\srcuf64bit\Abyss-10Waves-20261102-01')
mirror=Path(r'D:\Global Ran\Global Ran 195')/out.name
assert not out.exists() and not mirror.exists(), 'Do not overwrite an existing package'
body=base.read_bytes(); newline=b'\r\n' if b'\r\n' in body else b'\n'
header=body.split(b'[WAVE_1]',1)[0]
assert header.count(b'DURATION_BATTLE = 1800')==1
header=header.replace(b'DURATION_BATTLE = 1800',b'DURATION_BATTLE = 3600')
assert b'WAVE_MODE = 2' in header and b'END_ON_BOSS_KILL = 0' in header
waves=[]
for wave in range(1,11):
    boss=wave==10
    lines=[f'[WAVE_{wave}]',f'START_AFTER = {10 if wave==1 else 5}',
           f'TIME_LIMIT = {600 if boss else 300}',f'SPREAD_RADIUS = {"0.0" if boss else "4.0"}']
    if boss: lines.append('BOSS = 71, 1, 1, 15.0, 0.0, 7.0')
    else: lines.append(f'MONSTER = 71, {2 if wave%2 else 3}, 15, 15.0, 0.0, 13.0')
    waves.append(newline.join(line.encode('ascii') for line in lines))
data=header+newline.join([b'',*(wave+newline for wave in waves)])
parser=configparser.ConfigParser(interpolation=None,strict=True)
parser.read_string(data.decode('utf-8-sig'))
sections=[s for s in parser.sections() if s.startswith('WAVE_')]
assert sections==[f'WAVE_{i}' for i in range(1,11)]
assert parser.getint('EVENT','WAVE_MODE')==2 and parser.getint('EVENT','DURATION_BATTLE')==3600
assert all('BOSS' not in parser[f'WAVE_{i}'] for i in range(1,10))
assert 'MONSTER' not in parser['WAVE_10']
worst=sum(parser.getint(s,'START_AFTER')+parser.getint(s,'TIME_LIMIT') for s in sections)
assert worst==3355 and worst<parser.getint('EVENT','DURATION_BATTLE')
out.mkdir()
(out/'AbyssInvasion.ini').write_bytes(data)
summary=dict(waves=10,waveMode=2,normalMonsters=135,bosses=1,bossWave=10,
             normalMonsterIDs=['71/2','71/3'],bossID='71/1',roomSeconds=3600,
             fullWaveLimitsPlusDelaysSeconds=worst,spawnPositionsTakenFromUser=True,
             configurationParsed=True,gameplayTested=False,activeFilesModified=False,
             sha256=hashlib.sha256(data).hexdigest().upper())
(out/'ConfigurationCheck.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
shutil.copytree(out,mirror)
assert (mirror/'AbyssInvasion.ini').read_bytes()==data
print(json.dumps(summary,indent=2))
print('Ready: '+str(mirror/'AbyssInvasion.ini'))

from pathlib import Path
import hashlib,json,shutil,zipfile
root=Path(r'F:\srcuf64bit')
out=root/'GMConsole-Control-Thai-20261102-01'
mirror=Path(r'D:\Global Ran\Global Ran 195')/out.name
assert (out/'PackageVerification.json').is_file() and (mirror/'PackageVerification.json').is_file()
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest().upper()
for name in ('Results.json','Review.txt','FixtureResults.json'):
    source=root/'test-results/GMConsole-Control-20261102-01/EventLifecycle'/name
    dest=out/'Validation/EventLifecycle'/name
    shutil.copy2(source,dest)
source=root/'change-reviews/GMConsole-Control-20261102-01/EventLifecycleChanges.json'
shutil.copy2(source,out/'Validation/EventLifecycle/SourceChanges.json')
target=out/'03-Source-Validation.zip'
with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for folder in ('SourceChanges','Validation'):
        for p in sorted((out/folder).rglob('*')):
            if p.is_file(): z.write(p,p.relative_to(out).as_posix())
    for name in ('00-README-TH.txt','01-Commands.txt'): z.write(out/name,name)
with zipfile.ZipFile(target) as z:
    assert z.testzip() is None
    for info in z.infolist(): assert hashlib.sha256(z.read(info)).hexdigest().upper()==sha(out/info.filename)
rows=[dict(name=n,SHA256=sha(out/n),bytes=(out/n).stat().st_size) for n in
      ('01-Client-x86.zip','02-Server-x64.zip','03-Source-Validation.zip')]
(out/'PackageVerification.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
(out/'SHA256SUMS.txt').write_text(''.join(r['SHA256']+'  '+r['name']+'\n' for r in rows),encoding='ascii')
for p in out.rglob('*'):
    if p.is_file():
        q=mirror/p.relative_to(out)
        if not q.is_file() or sha(p)!=sha(q):
            q.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,q)
        assert sha(p)==sha(q)
print('PASS final review metadata included; source-validation ZIP and delivery mirror verified')

"""Stage or install the verified Global195 update with per-file backups."""
import argparse
import datetime
import hashlib
import json
import os
import shutil
import struct
import sys
import uuid
import zipfile
from pathlib import Path
sys.dont_write_bytecode=True
workspace=Path(__file__).resolve().parents[1]
target=Path(r'D:\Global Ran\Global Ran 195')
package=workspace/'Global195-Update-20261028-01'
review=workspace/'change-reviews/Global195-20261028-01'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest().upper()
def metadata(path):return {'path':str(path.relative_to(package)),'bytes':path.stat().st_size,'sha256':sha(path)}
def pe(path):
    raw=path.read_bytes();at=struct.unpack_from('<I',raw,60)[0]
    if raw[:2]!=b'MZ' or raw[at:at+4]!=b'PE\0\0':raise ValueError('Not PE: '+str(path))
    machine=struct.unpack_from('<H',raw,at+4)[0]
    optional=at+24
    if machine!=0x14c or struct.unpack_from('<H',raw,optional)[0]!=0x10b:
        raise ValueError('Not x86: '+str(path))
    count=struct.unpack_from('<H',raw,at+6)[0]
    section_table=optional+struct.unpack_from('<H',raw,at+20)[0]
    sections=[struct.unpack_from('<IIII',raw,section_table+i*40+8) for i in range(count)]
    def offset(rva):
        for virtual_size,start,size,file_offset in sections:
            if start<=rva<start+size:return file_offset+rva-start
        raise ValueError('PE import RVA outside raw sections')
    imports=[]
    import_rva=struct.unpack_from('<I',raw,optional+104)[0]
    if import_rva:
        descriptor=offset(import_rva)
        for _ in range(200):
            fields=struct.unpack_from('<5I',raw,descriptor)
            if not any(fields):break
            name=offset(fields[3]);end=raw.index(b'\0',name)
            imports.append(raw[name:end].decode('ascii'))
            descriptor+=20
        else:raise ValueError('PE import budget exceeded')
    return {'machine':'x86','imports':imports}

def stage():
    results=json.loads((workspace/'build-logs/Global195-20261028-01/results.json').read_text(encoding='utf-8-sig'))
    if len(results)!=5 or any(r['ExitCode'] for r in results):raise ValueError('Matched build did not pass')
    source_changes=json.loads((review/'source-changes.json').read_text())
    for row in source_changes:
        if sha(workspace/row['path']).lower()!=row['after']:raise ValueError('Source changed after build')
    data=json.loads((package/'DataChanges.json').read_text(encoding='utf-8'))
    files=list(data['files'])
    for filename in ('MiniA.exe','ServerField.exe','ServerAgent.exe','ServerLogin.exe','ServerSession.exe'):
        source=workspace/'_Bin/Release'/filename
        pe(source)
        shutil.copy2(source,package/filename)
        files.append(metadata(package/filename))
    redist=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.50.35710\x86')
    runtime=list((redist/'Microsoft.VC145.CRT').glob('*.dll'))
    runtime.append(redist/'Microsoft.VC145.MFC/mfc140.dll')
    runtime.extend(Path(r'C:\Program Files (x86)\Windows Kits\10\Redist\10.0.26100.0\ucrt\DLLs\x86').glob('*.dll'))
    if len(runtime)<20:raise ValueError('Portable x86 runtime set incomplete')
    for source in runtime:
        pe(source)
        shutil.copy2(source,package/source.name)
        files.append(metadata(package/source.name))
    imports=[]
    inspected=set()
    queue=[package/p['path'] for p in files if Path(p['path']).suffix.lower() in ('.exe','.dll')]
    while queue:
        path=queue.pop()
        if str(path).lower() in inspected:continue
        inspected.add(str(path).lower())
        for name in pe(path)['imports']:
            staged=package/name
            existing=target/name
            system=Path(os.environ['WINDIR'])/'SysWOW64'/name
            if staged.exists():provider=staged
            elif existing.exists():provider=existing
            elif name.lower().startswith(('api-ms-','ext-ms-')) or system.exists():continue
            else:raise ValueError('Unresolved local runtime dependency '+name+' from '+path.name)
            pe(provider)
            imports.append({'module':path.name,'dependency':name,'provider':str(provider)})
            queue.append(provider)
    validation=package/'Validation'
    validation.mkdir(exist_ok=True)
    shutil.copy2(workspace/'build-logs/Global195-20261028-01/results.json',validation/'build-results.json')
    shutil.copy2(workspace/'test-results/Global195-20261028-01/instance-limit-results.json',validation/'instance-limit-results.json')
    shutil.copy2(workspace/'test-results/Global195-20261028-01/pickup-results.txt',validation/'pickup-results.txt')
    shutil.copy2(review/'source-changes.json',validation/'source-changes.json')
    (validation/'x86-imports.json').write_text(json.dumps(imports,indent=2),encoding='utf-8')
    protected={p:sha(target/p) for p in ('Param.ini','config.ini','Data/Glogic/skill.ssf','Data/Glogic/SkillStrTable.txt',
               'Data/Glogic/mapslist.mst','Data/Glogic/crow.mnsf','Data/Glogic/default.charclass')}
    manifest={'target':str(target),'files':files,'inputs':data['inputs'],'protected':protected,
              'allExecutablesX86':True,'localRuntimeDependenciesChecked':True,
              'runtimeDLLs':len(runtime),'gameplayTested':False,'sqlModified':False}
    (package/'UpdateManifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps({'stagedApplicationFiles':len(files),'runtimeDLLs':len(runtime),'allX86':True},indent=2))

def safe_destination(relative):
    name=Path(relative)
    if name.is_absolute() or '..' in name.parts:raise ValueError('Invalid relative update path')
    destination=target/name
    destination.resolve().relative_to(target.resolve())
    return destination

def install():
    manifest=json.loads((package/'UpdateManifest.json').read_text(encoding='utf-8'))
    for relative,digest in manifest['inputs'].items():
        if sha(safe_destination(relative))!=digest:raise ValueError('Game input changed since staging: '+relative)
    for relative,digest in manifest['protected'].items():
        if sha(safe_destination(relative))!=digest:raise ValueError('Protected game input changed')
    for row in manifest['files']:
        if sha(package/row['path'])!=row['sha256']:raise ValueError('Staged output hash mismatch')
        safe_destination(row['path'])
    backup=target/'_Backup/Global195-20261028-01'
    backup.mkdir(parents=True,exist_ok=False)
    before={};added=[];installed=[]
    for row in manifest['files']:
        destination=safe_destination(row['path'])
        if destination.exists():
            saved=backup/row['path'];saved.parent.mkdir(parents=True,exist_ok=True)
            before[row['path']]=sha(destination)
            shutil.copy2(destination,saved)
            if sha(saved)!=before[row['path']]:raise ValueError('Backup hash mismatch')
        else:added.append(row['path'])
    record={'target':str(target),'backup':str(backup),'before':before,'added':added,'status':'backed-up'}
    (backup/'deployment.json').write_text(json.dumps(record,ensure_ascii=False,indent=2),encoding='utf-8')
    def replace(source,destination):
        destination.parent.mkdir(parents=True,exist_ok=True)
        temporary=destination.with_name(destination.name+'.global195-'+uuid.uuid4().hex+'.tmp')
        shutil.copy2(source,temporary)
        os.replace(temporary,destination)  # Replace the path, preserving unrelated hard-linked originals.
    try:
        for row in manifest['files']:
            destination=safe_destination(row['path'])
            replace(package/row['path'],destination)
            installed.append(row['path'])
            if sha(destination)!=row['sha256']:raise ValueError('Installed file verification failed')
        for relative,digest in manifest['protected'].items():
            if sha(safe_destination(relative))!=digest:raise ValueError('Protected file changed during install')
    except Exception:
        for relative in reversed(installed):
            destination=safe_destination(relative)
            if relative in before:replace(backup/relative,destination)
            elif destination.exists():
                quarantine=backup/'rollback-created'/relative
                quarantine.parent.mkdir(parents=True,exist_ok=True)
                os.replace(destination,quarantine)
        record['status']='rolled-back'
        (backup/'deployment.json').write_text(json.dumps(record,ensure_ascii=False,indent=2),encoding='utf-8')
        raise
    record.update(status='installed-and-verified',installedFiles=len(installed),
                  protectedFilesUnchanged=True,sqlModified=False,gameplayTested=False)
    text=json.dumps(record,ensure_ascii=False,indent=2)
    (backup/'deployment.json').write_text(text,encoding='utf-8')
    (package/'Deployment.json').write_text(text,encoding='utf-8')
    archive=package.with_suffix('.zip')
    if archive.exists():raise ValueError('Update ZIP already exists')
    with zipfile.ZipFile(archive,'x') as output:
        for path in sorted(package.rglob('*')):
            if path.is_file():output.write(path,path.relative_to(package).as_posix(),
                compress_type=zipfile.ZIP_STORED if path.suffix.lower()=='.rcc' else zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(archive) as output:
        if output.testzip() is not None:raise ValueError('ZIP verification failed')
    print(json.dumps({'target':str(target),'status':record['status'],'installedFiles':len(installed),
                      'backup':str(backup),'zip':str(archive),'zipSHA256':sha(archive),
                      'protectedFilesUnchanged':True},ensure_ascii=False,indent=2))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode',choices=('stage','install'))
    args=parser.parse_args()
    stage() if args.mode=='stage' else install()

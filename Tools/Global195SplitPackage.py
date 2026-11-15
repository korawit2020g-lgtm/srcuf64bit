"""Prepare old-style x86-client / x64-server overlays without custom SxS."""
import argparse
import json
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path
sys.dont_write_bytecode=True
import Global195MixedArch as previous
root=previous.root
target=previous.target
package=root/'Global195-Split-20261028-03'
client=package/'Client-x86'
server=package/'Server-x64'
servers=previous.servers
sha=previous.sha
machine=previous.machine
probe_root=previous.results

def run(arguments):
    result=subprocess.run([str(a) for a in arguments],capture_output=True,text=True,timeout=60)
    if result.returncode:raise ValueError('Loader/tool failed: '+result.stdout+result.stderr)
    return result.stdout

def stage():
    package.mkdir(exist_ok=False)
    client.mkdir();server.mkdir()
    validation=package/'Validation';validation.mkdir()
    old=json.loads((root/'Global195-Update-20261028-01/UpdateManifest.json').read_text(encoding='utf-8'))
    mixed=json.loads((root/'Global195-Update-20261028-02/Architecture.json').read_text(encoding='utf-8'))
    inputs={}
    def copy_current(relative,destination):
        source=target/relative
        inputs[str(relative)]=sha(source)
        destination.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(source,destination)
    copy_current(Path('MiniA.exe'),client/'MiniA.exe')
    if machine(client/'MiniA.exe')!=0x14c:raise ValueError('Client must be x86')
    # Include the existing x86 base libraries as well as its new VC runtime.
    for source in target.glob('*.dll'):
        if machine(source)!=0x14c:raise ValueError('Unexpected non-x86 client DLL: '+source.name)
        copy_current(Path(source.name),client/source.name)
    for row in old['files']:
        relative=Path(row['path'])
        if relative.parts[0].lower()!='data':continue
        copy_current(relative,client/relative)
        destination=server/relative
        destination.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(client/relative,destination)
    for source in (root/'Global195-Update-20261028-02'/previous.runtime_name).glob('*.dll'):
        if machine(source)!=0x8664:raise ValueError('Server runtime must be x64')
        shutil.copy2(source,server/source.name)
    for name in servers:
        source=root/'_Bin/x64/Release'/name
        if sha(source)!=mixed['servers'][name]['buildSHA256'] or machine(source)!=0x8664:
            raise ValueError('Raw x64 build changed')
        shutil.copy2(source,server/name)
        manifest=validation/(name+'.original-manifest.xml')
        run([previous.mt,'-inputresource:'+str(server/name)+';#1','-out:'+str(manifest),'-nologo'])
        if previous.runtime_name.encode() in manifest.read_bytes():
            raise ValueError('Special runtime dependency remains')
    # Match the exact executable name shown in the user's remote error.
    shutil.copy2(server/'ServerSession.exe',server/'ServerSessiongl.exe')
    for relative in ('Param.ini','config.ini','Data/Glogic/skill.ssf','Data/Glogic/SkillStrTable.txt',
                     'Data/Glogic/mapslist.mst','Data/Glogic/crow.mnsf','Data/Glogic/default.charclass'):
        inputs[relative]=sha(target/relative)
    files=[{'path':str(p.relative_to(package)),'sha256':sha(p),'bytes':p.stat().st_size}
           for directory in (client,server) for p in sorted(directory.rglob('*')) if p.is_file()]
    description={'target':str(target),'layout':{'Client-x86':'x86','Server-x64':'x64'},
                 'files':files,'inputs':inputs,'customSideBySideDependency':False,
                 'sessionAlias':'ServerSessiongl.exe','overlayForExistingInstallations':True,
                 'cfgOrSQLModified':False,'serverEntryPointExecuted':False}
    (package/'Package.json').write_text(json.dumps(description,ensure_ascii=False,indent=2),encoding='utf-8')
    for name in ('DataChanges.json','TravelValidation.json'):
        shutil.copy2(root/'Global195-Update-20261028-01'/name,validation/name)
    print('Staged split overlays:',package,'files',len(files))

def validate(base):
    outputs=[]
    configurations=[('Client-x86',['MiniA.exe'],0x14c,'x86',
        ['mfc140.dll','MSVCP140.dll','VCRUNTIME140.dll','BugTrap.dll','dbghelp.dll','ucrtbase.dll','d3dx9_35.dll','ijl15.dll']),
        ('Server-x64',list(servers)+['ServerSessiongl.exe'],0x8664,'x64',
        ['mfc140.dll','MSVCP140.dll','VCRUNTIME140.dll','VCRUNTIME140_1.dll','BugTrap.dll','dbghelp.dll','ucrtbase.dll','d3dx9_43.dll'])]
    for folder,executables,expected,arch,dlls in configurations:
        directory=base/folder
        for p in directory.glob('*.dll'):
            if machine(p)!=expected:raise ValueError('Architecture mixed in '+folder)
        for name in executables:
            if machine(directory/name)!=expected:raise ValueError('Wrong executable architecture')
            output=run([probe_root/('Probe-'+arch+'.exe'),directory/name,directory,directory,*dlls])
            resolved=0;modules=[]
            for line in output.splitlines():
                if line.startswith('#IMPORTS_OK\t'):
                    resolved=int(line.split('\t')[1]);continue
                dll,loaded_machine,path=line.split('\t',2)
                if int(loaded_machine,16)!=expected:raise ValueError('Wrong loaded DLL architecture')
                if dll.lower()!='ucrtbase.dll' and not Path(path).resolve().is_relative_to(directory.resolve()):
                    raise ValueError('DLL was not found in its own split folder: '+line)
                modules.append({'dll':dll,'machine':loaded_machine,'path':path})
            if not resolved:raise ValueError('Executable imports were not verified')
            outputs.append({'executable':folder+'/'+name,'importedSymbolsResolved':resolved,'modules':modules})
    suffix='installed' if base==target else 'staged'
    (package/'Validation'/('loader-'+suffix+'.json')).write_text(json.dumps(outputs,ensure_ascii=False,indent=2),encoding='utf-8')
    print('PASS plain manifests, native DLL loads and all imported symbols:',len(outputs),'EXE contexts; no server/SQL startup')

def install():
    description=json.loads((package/'Package.json').read_text(encoding='utf-8'))
    for relative,digest in description['inputs'].items():
        if sha(target/relative)!=digest:raise ValueError('Source client/data changed during preparation')
    for row in description['files']:
        if sha(package/row['path'])!=row['sha256']:raise ValueError('Split package output changed')
    for name in ('Client-x86','Server-x64'):
        if (target/name).exists():raise ValueError('Destination split folder already exists')
    backup=target/'_Backup/Global195-Split-20261028-03'
    backup.mkdir(parents=True,exist_ok=False)
    for name in ('Client-x86','Server-x64'):shutil.copytree(package/name,target/name)
    for row in description['files']:
        if sha(target/row['path'])!=row['sha256']:raise ValueError('Installed split output hash mismatch')
    validate(target)
    # Archive only the custom-SxS files that this task previously installed.
    mixed=json.loads((root/'Global195-Update-20261028-02/Architecture.json').read_text(encoding='utf-8'))
    archived=[]
    for name in servers:
        source=target/name
        if source.exists() and sha(source)==mixed['servers'][name]['deliveredSHA256']:
            source.resolve().relative_to(target.resolve())
            destination=backup/name;destination.resolve().relative_to(target.resolve())
            os.replace(source,destination);archived.append(name)
    runtime=target/previous.runtime_name
    expected_files={Path(row['path']).name:row['sha256'] for row in mixed['runtimeFiles']}
    if runtime.exists() and {p.name for p in runtime.iterdir()}==set(expected_files) and all(
            sha(runtime/name)==digest for name,digest in expected_files.items()):
        runtime.resolve().relative_to(target.resolve())
        destination=backup/previous.runtime_name;destination.resolve().relative_to(target.resolve())
        os.replace(runtime,destination);archived.append(previous.runtime_name)
    for relative,digest in description['inputs'].items():
        if sha(target/relative)!=digest:raise ValueError('Original client/data changed unexpectedly')
    report={'target':str(target),'clientFolder':str(target/'Client-x86'),'serverFolder':str(target/'Server-x64'),
            'customSxSArchived':archived,'backup':str(backup),'originalClientAndDataUnchanged':True,
            'ordinaryManifestsAndDllImportsVerified':True,'serverOrSQLStarted':False}
    (backup/'deployment.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    (package/'Deployment.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    archive=package.with_suffix('.zip')
    with zipfile.ZipFile(archive,'x') as z:
        for p in sorted(package.rglob('*')):
            if p.is_file():z.write(p,p.relative_to(package).as_posix(),compress_type=
                zipfile.ZIP_STORED if p.suffix.lower()=='.rcc' else zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:raise ValueError('Split ZIP validation failed')
    print(json.dumps(report|{'zip':str(archive),'sha256':sha(archive)},ensure_ascii=False,indent=2))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode',choices=('stage','validate','install'))
    mode=parser.parse_args().mode
    if mode=='stage':stage()
    elif mode=='validate':validate(package)
    else:install()

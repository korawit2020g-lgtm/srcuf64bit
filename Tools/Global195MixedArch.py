"""Preserve MiniA x86, bind x64 servers to a private native runtime assembly."""
import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
import uuid
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parents[1]
target=Path(r'D:\Global Ran\Global Ran 195')
previous=root/'Global195-Update-20261028-01'
package=root/'Global195-Update-20261028-02'
runtime_name='Ran.Global195.Runtime64'
namespace='urn:schemas-microsoft-com:asm.v1'
ET.register_namespace('',namespace)
ET.register_namespace('asmv3','urn:schemas-microsoft-com:asm.v3')
mt=Path(r'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\mt.exe')
servers=('ServerSession.exe','ServerField.exe','ServerAgent.exe','ServerLogin.exe')
results=root/'test-results/Global195-MixedArch-20261028-02'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest().upper()
def machine(path):
    raw=path.read_bytes();pe=struct.unpack_from('<I',raw,60)[0]
    if raw[:2]!=b'MZ' or raw[pe:pe+4]!=b'PE\0\0':raise ValueError('Not a PE image')
    return struct.unpack_from('<H',raw,pe+4)[0]
def code_sections(path):
    data=path.read_bytes();pe=struct.unpack_from('<I',data,60)[0]
    start=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections={}
    for i in range(struct.unpack_from('<H',data,pe+6)[0]):
        at=start+i*40
        name=data[at:at+8].rstrip(b'\0').decode('ascii')
        if name!='.rsrc':
            length,offset=struct.unpack_from('<II',data,at+16)
            sections[name]=hashlib.sha256(data[offset:offset+length]).hexdigest()
    return sections
def run(args):
    process=subprocess.run([str(v) for v in args],capture_output=True,text=True,timeout=60)
    if process.returncode:raise ValueError('Tool failed: '+process.stdout+process.stderr)
    return process.stdout
def identity(parent):
    return ET.SubElement(parent,'{'+namespace+'}assemblyIdentity',{
        'name':runtime_name,'version':'1.0.0.0','type':'win32','processorArchitecture':'amd64'})

def stage():
    if (package/'Architecture.json').exists():raise ValueError('Completed mixed-architecture package already exists')
    package.mkdir(exist_ok=True)
    runtime=package/runtime_name;runtime.mkdir(exist_ok=True)
    validation=package/'Validation';validation.mkdir(exist_ok=True)
    old=json.loads((previous/'UpdateManifest.json').read_text(encoding='utf-8'))
    baseline={}
    # Keep the verified client/data set currently installed, including its x86 DLLs.
    for row in old['files']:
        relative=Path(row['path'])
        if relative.name in servers:continue
        source=target/relative
        baseline[str(relative)]=sha(source)
        destination=package/relative;destination.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(source,destination)
    if machine(package/'MiniA.exe')!=0x14c:raise ValueError('Client must remain x86')
    redist=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.50.35710\x64')
    providers=list((redist/'Microsoft.VC145.CRT').glob('*.dll'))
    providers.append(redist/'Microsoft.VC145.MFC/mfc140.dll')
    providers.extend(Path(r'C:\Program Files (x86)\Windows Kits\10\Redist\10.0.26100.0\ucrt\DLLs\x64').glob('*.dll'))
    providers.extend([root/'_Bin/x64/Release/BugTrap.dll',
        root/'ThirdParty/Microsoft.DXSDK.D3DX.9.29.952.3/build/native/release/bin/x64/D3DX9_43.dll',
        Path(r'C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\dbghelp.dll')])
    for source in providers:
        if machine(source)!=0x8664:raise ValueError('Wrong x64 provider '+str(source))
        shutil.copy2(source,runtime/source.name)
    assembly=ET.Element('{'+namespace+'}assembly',{'manifestVersion':'1.0'})
    identity(assembly)
    for source in sorted(runtime.glob('*.dll')):
        ET.SubElement(assembly,'{'+namespace+'}file',{'name':source.name})
    assembly_path=runtime/(runtime_name+'.manifest')
    ET.ElementTree(assembly).write(assembly_path,encoding='utf-8',xml_declaration=True)
    run([mt,'-manifest',assembly_path,'-validate_manifest','-nologo'])
    originals={}
    for filename in servers:
        source=root/'_Bin/x64/Release'/filename
        if machine(source)!=0x8664:raise ValueError('Server must be x64')
        destination=package/filename;shutil.copy2(source,destination)
        manifest=validation/(filename+'.manifest')
        run([mt,'-inputresource:'+str(destination)+';#1','-out:'+str(manifest),'-nologo'])
        tree=ET.parse(manifest);app=tree.getroot()
        if app.find('{'+namespace+'}assemblyIdentity') is None:
            app.insert(0,ET.Element('{'+namespace+'}assemblyIdentity',{
                'name':'Ran.Global195.'+Path(filename).stem,'version':'1.0.0.0',
                'type':'win32','processorArchitecture':'amd64'}))
        if app.find('{'+namespace+'}dependency/{'+namespace+'}dependentAssembly/{'+namespace+'}assemblyIdentity') is not None:
            raise ValueError('Unexpected existing server assembly dependency; merge needs review')
        dependency=ET.SubElement(app,'{'+namespace+'}dependency')
        dependent=ET.SubElement(dependency,'{'+namespace+'}dependentAssembly')
        identity(dependent)
        tree.write(manifest,encoding='utf-8',xml_declaration=True)
        run([mt,'-manifest',manifest,'-validate_manifest','-nologo'])
        run([mt,'-manifest',manifest,'-outputresource:'+str(destination)+';#1','-nologo'])
        if machine(destination)!=0x8664 or code_sections(source)!=code_sections(destination):
            raise ValueError('Server code changed while embedding manifest')
        originals[filename]={'buildSHA256':sha(source),'deliveredSHA256':sha(destination),
                             'executableSectionsUnchanged':True,'beforeInstalledSHA256':sha(target/filename)}
    baseline['MiniA.exe']=sha(target/'MiniA.exe')
    for filename in ('DataChanges.json','TravelValidation.json'):
        shutil.copy2(previous/filename,package/filename)
    manifest={'target':str(target),'clientArchitecture':'x86','serverArchitecture':'x64',
              'runtimeAssembly':runtime_name,'baselineUnchangedFiles':baseline,
              'servers':originals,'runtimeFiles':[{ 'path':str(p.relative_to(package)),'sha256':sha(p)}
                for p in sorted(runtime.iterdir())],
              'clientSHA256':sha(package/'MiniA.exe'),'serverOrSQLStarted':False}
    (package/'Architecture.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
    print('Staged x86 client / x64 servers with private runtime:',package)

def validate(base):
    description=json.loads((package/'Architecture.json').read_text(encoding='utf-8'))
    outcomes=[]
    for filename in servers:
        dlls=['mfc140.dll','MSVCP140.dll','VCRUNTIME140.dll','VCRUNTIME140_1.dll',
              'BugTrap.dll','D3DX9_43.dll','dbghelp.dll','ucrtbase.dll']
        output=run([results/'Probe-x64.exe',base/filename,base,target,*dlls])
        for line in output.splitlines():
            name,loaded_machine,path=line.split('\t',2);provider=Path(path)
            if int(loaded_machine,16)!=0x8664:raise ValueError('Loader selected a non-x64 DLL')
            if name.lower()!='ucrtbase.dll' and not provider.resolve().is_relative_to((base/runtime_name).resolve()):
                raise ValueError('Server runtime was not privately resolved: '+line)
            outcomes.append({'executable':filename,'dll':name,'loadedFrom':path,'machine':'x64'})
    output=run([results/'Probe-x86.exe',base/'MiniA.exe',base,target,
                'mfc140.dll','MSVCP140.dll','VCRUNTIME140.dll','BugTrap.dll','dbghelp.dll','ucrtbase.dll'])
    for line in output.splitlines():
        name,loaded_machine,path=line.split('\t',2)
        # WOW64 may report System32 for a redirected OS DLL; inspect the loaded
        # image in the child process rather than reopening that path as x64.
        if int(loaded_machine,16)!=0x14c:raise ValueError('Client runtime is not x86')
        outcomes.append({'executable':'MiniA.exe','dll':name,'loadedFrom':path,'machine':'x86'})
    validation=package/'Validation'/('loader-installed.json' if base==target else 'loader-staged.json')
    validation.write_text(json.dumps(outcomes,ensure_ascii=False,indent=2),encoding='utf-8')
    print('PASS actual Windows activation-context/DLL loads:',len(outcomes),'server/SQL entry points not executed')

def validate_evidence():
    description=json.loads((package/'Architecture.json').read_text(encoding='utf-8'))
    for filename,row in description['servers'].items():
        built=root/'_Bin/x64/Release'/filename
        delivered=package/filename
        if sha(built)!=row['buildSHA256'] or sha(delivered)!=row['deliveredSHA256']:
            raise ValueError('Server build or packaged image changed')
        if code_sections(built)!=code_sections(delivered):raise ValueError('Non-resource server bytes changed')
        row['allNonResourceSectionsUnchanged']=True
    source_freeze=root/'change-reviews/Global195-20261028-01/source-changes.json'
    for row in json.loads(source_freeze.read_text(encoding='utf-8')):
        if sha(root/row['path']).lower()!=row['after']:raise ValueError('Source freeze drift')
    build_results=root/'build-logs/verified-entry-20261028T1516400790226Z/build-results.json'
    records=json.loads(build_results.read_text(encoding='utf-8'))
    if len(records)!=1 or records[0]['Target']!='Server-x64' or records[0]['ExitCode']!=0:
        raise ValueError('Fresh x64 server build did not pass')
    shutil.copy2(build_results,package/'Validation/server-x64-build-results.json')
    shutil.copy2(source_freeze,package/'Validation/source-freeze.json')
    previous_build=json.loads((previous/'Validation/build-results.json').read_text(encoding='utf-8'))
    (package/'Validation/client-x86-build-results.json').write_text(json.dumps(
        [r for r in previous_build if r['Target']=='GameClient'],indent=2),encoding='utf-8')
    description['freshX64BuildVerified']=True
    (package/'Architecture.json').write_text(json.dumps(description,ensure_ascii=False,indent=2),encoding='utf-8')

def install():
    validate_evidence()
    description=json.loads((package/'Architecture.json').read_text(encoding='utf-8'))
    for relative,digest in description['baselineUnchangedFiles'].items():
        if sha(target/relative)!=digest:raise ValueError('Existing client/data changed; installation stopped')
    for filename,row in description['servers'].items():
        if sha(target/filename)!=row['beforeInstalledSHA256']:raise ValueError('Existing server changed')
        if sha(package/filename)!=row['deliveredSHA256']:raise ValueError('Packaged server changed')
    for row in description['runtimeFiles']:
        if sha(package/row['path'])!=row['sha256']:raise ValueError('Packaged runtime changed')
    runtime_target=target/runtime_name
    if runtime_target.exists():raise ValueError('Runtime folder already exists')
    backup=target/'_Backup/Global195-MixedArch-20261028-02';backup.mkdir(parents=True,exist_ok=False)
    for filename in servers:
        shutil.copy2(target/filename,backup/filename)
        if sha(backup/filename)!=description['servers'][filename]['beforeInstalledSHA256']:
            raise ValueError('Backup verification failed')
    def replace(source,destination):
        temporary=destination.with_name(destination.name+'.mixedarch-'+uuid.uuid4().hex+'.tmp')
        shutil.copy2(source,temporary);os.replace(temporary,destination)
    try:
        shutil.copytree(package/runtime_name,runtime_target)
        for row in description['runtimeFiles']:
            if sha(target/row['path'])!=row['sha256']:raise ValueError('Installed runtime hash mismatch')
        for filename,row in description['servers'].items():
            replace(package/filename,target/filename)
            if sha(target/filename)!=row['deliveredSHA256']:raise ValueError('Installed server hash mismatch')
        for relative,digest in description['baselineUnchangedFiles'].items():
            if sha(target/relative)!=digest:raise ValueError('Client/data changed unexpectedly')
        validate(target)
    except Exception:
        for filename in servers:replace(backup/filename,target/filename)
        if runtime_target.exists():
            quarantine=backup/'rollback-runtime'
            runtime_target.resolve().relative_to(target.resolve())
            quarantine.resolve().relative_to(target.resolve())
            os.replace(runtime_target,quarantine)
        (backup/'ROLLBACK.txt').write_text('All four original servers restored. Client/data unchanged.',encoding='utf-8')
        raise
    (backup/'architecture.json').write_text(json.dumps(description,ensure_ascii=False,indent=2),encoding='utf-8')
    report={'target':str(target),'backup':str(backup),'client':'x86','servers':'x64',
            'clientDataAndRootDLLsUnchanged':True,'actualWindowsLoaderVerified':True,
            'serverOrSQLStarted':False}
    (package/'Deployment.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    archive=package.with_suffix('.zip')
    with zipfile.ZipFile(archive,'x') as output:
        for path in sorted(package.rglob('*')):
            if path.is_file():output.write(path,path.relative_to(package).as_posix(),
                compress_type=zipfile.ZIP_STORED if path.suffix.lower()=='.rcc' else zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(archive) as output:
        if output.testzip() is not None:raise ValueError('Mixed architecture ZIP validation failed')
    print(json.dumps(report|{'zip':str(archive),'sha256':sha(archive)},ensure_ascii=False,indent=2))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode',choices=('stage','validate','install'))
    mode=parser.parse_args().mode
    if mode=='stage':stage()
    elif mode=='validate':validate_evidence();validate(package)
    else:install()

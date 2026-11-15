param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only test required'}
$taskOutput=Join-Path $taskRoot ('test-results\PersistentSnapshot-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp'))
function Get-Function([string]$Marker){
    $taskAt=$taskSource.IndexOf($Marker,[StringComparison]::Ordinal);if($taskAt -lt 0){throw ('Missing actual function '+$Marker)}
    $taskOpen=$taskSource.IndexOf('{',$taskAt);$taskDepth=0
    for($taskN=$taskOpen;$taskN -lt $taskSource.Length;++$taskN){
        if($taskSource[$taskN] -eq '{'){++$taskDepth}
        elseif($taskSource[$taskN] -eq '}'){--$taskDepth;if(!$taskDepth){return $taskSource.Substring($taskAt,$taskN-$taskAt+1)}}
    };throw 'Unclosed actual function'
}
$taskSave=Get-Function 'BOOL GLGaeaServer::SaveRanLifePersistentAI ('
$taskFind=Get-Function 'PGLCHAR FindRanLifePersistentActor('
$taskHeader=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLGaeaServer.h'))
if($taskHeader -notmatch 'BOOL SaveRanLifePersistentAI \( DWORD dwUserNum, CByteStream\* savedInventory = NULL \)'){throw 'Missing backward-compatible optional output'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskProject=[xml][IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\Lib_Client.vcxproj'))
$taskNs=[Xml.XmlNamespaceManager]::new($taskProject.NameTable);$taskNs.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$taskIncludes=$taskProject.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$taskNs)[0].InnerText
$taskSdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$taskArguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $taskSdk $_)+'"'}
foreach($taskInclude in $taskIncludes.Split(';')){if($taskInclude -and $taskInclude -notmatch '%\('){$taskArguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $taskRoot 'Lib_Client') $taskInclude)).TrimEnd('\')+'"'}}
$taskNative='#include "'+(Join-Path $taskRoot 'Lib_Client\stdafx.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\GLGaeaServer.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Network\s_COdbcManager.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifePotionRecoveryField.h').Replace('\','/')+'"'+"`r`n"+
    "#include <stddef.h>`r`nstatic_assert(offsetof(SINVENITEM_SAVE,sItemCustom)>sizeof(WORD)*2,`"native save record has outer padding`");`r`n"+
    "namespace { const DWORD RANLIFE_RUNTIME_LEASE_SECONDS=180;`r`n"+$taskFind+"`r`n}`r`n"+$taskSave+"`r`n"+
    'void OrdinaryCallerCompileProbe(GLGaeaServer& field){field.SaveRanLifePersistentAI(20058);CByteStream bytes;field.SaveRanLifePersistentAI(20058,&bytes);}'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'PersistentFindUnderTest.inc'),$taskFind,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'PersistentSaveUnderTest.inc'),$taskSave,[Text.Encoding]::UTF8)
    $taskFixture=Join-Path $taskRoot 'Tests\RanLifePersistentSnapshotTests.cpp';$taskExe=Join-Path $taskDir 'PersistentSnapshotTests.exe'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDir,$taskFixture,(Join-Path $taskDir 'tests.obj'),$taskExe
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual snapshot fixture compile failed '+$taskArch)}
    $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual snapshot fixture failed '+$taskArch)}
    $taskNativePath=Join-Path $taskDir 'PersistentNativeCompileProbe.cpp';[IO.File]::WriteAllText($taskNativePath,$taskNative,[Text.Encoding]::UTF8)
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $taskVc,$taskArch,($taskArguments -join ' '),$taskNativePath,(Join-Path $taskDir 'NativeProbe.obj')
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'native-compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual native snapshot compile failed '+$taskArch)}
    'PASS actual native record padding + save function + optional callers /c: '+$taskArch
    $taskPaddingPath=Join-Path $taskRoot 'Tests\RanLifeNativeSavePaddingProbe.cpp';$taskPaddingExe=Join-Path $taskDir 'NativeSavePaddingProbe.exe'
    # Header pragmas name optional game libraries; this layout-only executable
    # calls none of those APIs and intentionally links no game implementation.
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}" /Fe"{5}" /link /OPT:REF /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib' -f $taskVc,$taskArch,($taskArguments -join ' '),$taskPaddingPath,(Join-Path $taskDir 'NativePadding.obj'),$taskPaddingExe
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'native-padding-compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual native padding probe compile failed '+$taskArch)}
    $taskResult=& $taskPaddingExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'native-padding.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual native padding probe failed '+$taskArch)}
}
'Scope: actual persistent save function with poisoned independent-copy bytes and mocked DB; actual native declaration/layout/function compile. No SQL/game/server execution.'
'Source SHA256='+(Get-FileHash -LiteralPath (Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp')).Hash
'Output='+$taskOutput

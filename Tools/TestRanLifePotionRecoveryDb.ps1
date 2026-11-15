param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only test required'}
$taskOutput=Join-Path $taskRoot ('test-results\PotionRecoveryDb-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskNative=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Network\s_COdbcGameChaCreate.cpp'))
function Get-Helper([string]$Marker){
    $taskAt=$taskNative.IndexOf($Marker,[StringComparison]::Ordinal);if($taskAt -lt 0){throw ('Missing actual helper '+$Marker)}
    $taskOpen=$taskNative.IndexOf('{',$taskAt);$taskDepth=0
    for($taskN=$taskOpen;$taskN -lt $taskNative.Length;++$taskN){
        if($taskNative[$taskN] -eq '{'){++$taskDepth}
        elseif($taskNative[$taskN] -eq '}'){--$taskDepth;if(!$taskDepth){return $taskNative.Substring($taskAt,$taskN-$taskAt+1)}}
    };throw 'Unclosed helper'
}
$taskHelpers=(Get-Helper 'static bool RanLifeSqlSuccess')+"`r`n"+(Get-Helper 'static bool RanLifeLeaseTokenValid')
if(([regex]::Matches($taskNative,'#include "RanLifePotionRecoveryDb.inl"')).Count -ne 1){throw 'Recovery DB must be compiled exactly once'}
$taskProject=[xml][IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\Lib_Client.vcxproj'))
$taskNs=[Xml.XmlNamespaceManager]::new($taskProject.NameTable);$taskNs.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$taskIncludes=$taskProject.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$taskNs)[0].InnerText
$taskSdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$taskArguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $taskSdk $_)+'"'}
foreach($taskInclude in $taskIncludes.Split(';')){if($taskInclude -and $taskInclude -notmatch '%\('){$taskArguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $taskRoot 'Lib_Client') $taskInclude)).TrimEnd('\')+'"'}}
$taskProbe='#include "'+(Join-Path $taskRoot 'Lib_Network\stdafx.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Network\s_COdbcManager.h').Replace('\','/')+'"'+"`r`n"+
    "#ifdef _WIN64`r`ntypedef SQLLEN RANLIFE_SQLLEN;`r`n#else`r`ntypedef SQLINTEGER RANLIFE_SQLLEN;`r`n#endif`r`n"+
    $taskHelpers+"`r`n"+'#include "'+(Join-Path $taskRoot 'Lib_Network\RanLifeStarterPotionDb.inl').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Network\RanLifePotionRecoveryDb.inl').Replace('\','/')+'"'+"`r`n"
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RecoveryLeaseValidator.inc'),$taskHelpers,[Text.Encoding]::UTF8)
    $taskFixture=Join-Path $taskRoot 'Tests\RanLifePotionRecoveryDbTests.cpp';$taskExe=Join-Path $taskDir 'RecoveryDbTests.exe'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDir,$taskFixture,(Join-Path $taskDir 'tests.obj'),$taskExe
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Mock native ODBC compile failed '+$taskArch)}
    $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Mock native ODBC tests failed '+$taskArch)}
    $taskProbePath=Join-Path $taskDir 'RecoveryNativeCompileProbe.cpp';[IO.File]::WriteAllText($taskProbePath,$taskProbe,[Text.Encoding]::UTF8)
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $taskVc,$taskArch,($taskArguments -join ' '),$taskProbePath,(Join-Path $taskDir 'NativeProbe.obj')
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'native-compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual native ODBC header compile failed '+$taskArch)}
    'PASS actual native ODBC headers+both starter/recovery adapters /c: '+$taskArch
}
'Recovery source SHA256='+(Get-FileHash -LiteralPath (Join-Path $taskRoot 'Lib_Network\RanLifePotionRecoveryDb.inl')).Hash
'Scope: actual recovery RPC/argument helpers, binary+GUID binding, timeout/results/failure boundaries mocked; native API/header compile only. No SQL or game/server executed.'
'Output='+$taskOutput

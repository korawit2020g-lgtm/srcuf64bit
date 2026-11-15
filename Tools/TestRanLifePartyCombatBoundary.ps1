param([ValidateSet('both','x86','x64')][string]$Architecture='both',
    [ValidateSet('RanLifePartyCombatBoundaryTests','RanLifeRealtimePartySupportTests')][string]$Fixture='RanLifePartyCombatBoundaryTests')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only test required'}
$taskPrefix=if($Fixture -eq 'RanLifeRealtimePartySupportTests'){'PartyRealtimeSupport-'}else{'PartyCombatBoundary-'}
$taskOutput=Join-Path $taskRoot ('test-results\'+$taskPrefix+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskHuntPath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'
$taskHunt=[IO.File]::ReadAllText($taskHuntPath)
$taskAt=$taskHunt.IndexOf('bool TryPartyBuffBeforeRanLifeAttack(');if($taskAt -lt 0){throw 'Missing actual support boundary helper'}
$taskOpen=$taskHunt.IndexOf('{',$taskAt);$taskDepth=0;$taskEnd=-1
for($taskN=$taskOpen;$taskN -lt $taskHunt.Length;++$taskN){if($taskHunt[$taskN] -eq '{'){++$taskDepth}elseif($taskHunt[$taskN] -eq '}'){--$taskDepth;if(!$taskDepth){$taskEnd=$taskN+1;break}}}
if($taskEnd -lt 0){throw 'Unclosed actual helper'}
$taskHelper=$taskHunt.Substring($taskAt,$taskEnd-$taskAt)
$taskBegin=$taskHunt.Substring($taskHunt.IndexOf('BOOL GLChar::BeginRanLifeAttack ('))
if($taskBegin.IndexOf('TryPartyBuffBeforeRanLifeAttack(*this,GetTickCount())') -gt $taskBegin.IndexOf('RanLifePrepareRangedSupply(*this)') -or $taskBegin -notmatch 'if \(TryPartyBuffBeforeRanLifeAttack\(\*this,GetTickCount\(\)\)\) return FALSE;'){throw 'Native offensive boundary hook missing/misordered'}
# Reuse current generated native enum fixture without re-running unchanged
# metadata tests; verify it against freshly extracted source enum definitions.
function Read-Native([string]$Path){$taskText=[IO.File]::ReadAllText((Join-Path $taskRoot $Path));$taskText=[regex]::Replace($taskText,'(?s)/\*.*?\*/','');return [regex]::Replace($taskText,'(?m)//.*$','')}
function Find-Enum([string]$Source,[string]$Name){$taskMatch=[regex]::Matches($Source,('\benum\s+'+[regex]::Escape($Name)+'\s*\{[^}]*\}\s*;'));if($taskMatch.Count -ne 1){throw ('Missing native enum '+$Name)};return $taskMatch[0].Value}
$taskChars=Read-Native 'Lib_Client\G-Logic\GLCharDefine.h';$taskBasic=Read-Native 'Lib_Client\G-Logic\GLSkillBasic.h';$taskApply=Read-Native 'Lib_Client\G-Logic\GLSkillApply.h';$taskSpecial=Read-Native 'Lib_Client\G-Logic\GLSkillSpecial.h';$taskDefine=Read-Native 'Lib_Client\G-Logic\GLSkillDefine.h'
$taskConstants=[regex]::Match($taskDefine,'(?s)namespace\s+SKILL\s*\{\s*(enum\s*\{.*?\}\s*;)')
$taskEnums=@((Find-Enum $taskChars 'EMIMPACT_TAR'),(Find-Enum $taskChars 'EMIMPACT_REALM'),(Find-Enum $taskChars 'EMIMPACT_SIDE'),(Find-Enum $taskChars 'EMSTATE_BLOW'),(Find-Enum $taskChars 'EMDISORDER'),(Find-Enum $taskChars 'EMIMPACT_ADDON'),(Find-Enum $taskChars 'EMSPEC_ADDON'),'namespace SKILL {',$taskConstants.Groups[1].Value,(Find-Enum $taskBasic 'EMROLE'),(Find-Enum $taskBasic 'EMACTION'),(Find-Enum $taskApply 'EMTYPES'),(Find-Enum $taskSpecial 'EMSPECIALSKILLTYPE'),'}') -join "`r`n"
$taskMetadata=[IO.File]::ReadAllText((Join-Path $taskRoot 'Tests\RanLifeSkillMetadataTests.cpp'))
$taskBoundary=$taskMetadata.IndexOf('static unsigned long checks');if($taskBoundary -lt 0){throw 'Missing existing fixture boundary'}
$taskFixture=$taskMetadata.Substring(0,$taskBoundary).Replace('DWORD dwMAXLEVEL;','SNATIVEID sNATIVEID; DWORD dwMAXLEVEL;').Replace('WORD wTARNUM,','WORD wAPPLYNUM,wTARNUM,').Replace('../Lib_Client/G-Logic/RanLife/RanLifeSkillMetadata.h',(Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSkillMetadata.h').Replace('\','/'))
$taskExistingRunner=[IO.File]::ReadAllText((Join-Path $taskRoot 'Tools\TestRanLifePartyBuffField.ps1'))
$taskPrototypes=[regex]::Match($taskExistingRunner,"(?s)\`$taskPrototypes=@'\r?\n(.*?)\r?\n'@").Groups[1].Value
if(!$taskPrototypes){throw 'Missing existing adapter forward declarations'}
$taskAdapter=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.inl'));$taskAdapter=[regex]::Replace($taskAdapter,'(?m)^#include[^\r\n]*\r?\n','')
$taskProject=[xml][IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\Lib_Client.vcxproj'))
$taskNs=[Xml.XmlNamespaceManager]::new($taskProject.NameTable);$taskNs.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$taskIncludes=$taskProject.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$taskNs)[0].InnerText
$taskSdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$taskArguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $taskSdk $_)+'"'}
foreach($taskInclude in $taskIncludes.Split(';')){if($taskInclude -and $taskInclude -notmatch '%\('){$taskArguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $taskRoot 'Lib_Client') $taskInclude)).TrimEnd('\')+'"'}}
$taskNative='#include "'+(Join-Path $taskRoot 'Lib_Client\stdafx.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\GLGaeaServer.h').Replace('\','/')+'"'+"`r`n"+
    '#include "'+(Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.h').Replace('\','/')+'"'+"`r`n"+$taskHelper
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeSkillMetadataEnums.inc'),$taskEnums,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifePartyBuffMetadataFixture.inc'),$taskFixture,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifePartyBuffAdapterUnderTest.inc'),$taskPrototypes+"`r`n"+$taskAdapter,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'PartyAttackBoundaryUnderTest.inc'),$taskHelper,[Text.Encoding]::UTF8)
    $taskSource=Join-Path $taskRoot ('Tests\'+$Fixture+'.cpp');$taskExe=Join-Path $taskDir ($Fixture+'.exe')
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDir,$taskSource,(Join-Path $taskDir 'tests.obj'),$taskExe
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Party combat boundary compile failed '+$taskArch)}
    $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Party combat boundary tests failed '+$taskArch)}
    foreach($taskBaseline in @('RanLifeHuntTests','RanLifePopulationTests')){
        $taskBaselineSource=Join-Path $taskRoot ('Tests\'+$taskBaseline+'.cpp');$taskBaselineExe=Join-Path $taskDir ($taskBaseline+'.exe')
        $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD "{2}" /Fo"{3}" /Fe"{4}"' -f $taskVc,$taskArch,$taskBaselineSource,(Join-Path $taskDir ($taskBaseline+'.obj')),$taskBaselineExe
        $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
        $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir ($taskBaseline+'-compile.log')) -Encoding utf8
        if($taskExit -ne 0){$taskCompile|ForEach-Object{Write-Output $_};throw ('Existing Hunt baseline compile failed '+$taskBaseline+' '+$taskArch)}
        $taskResult=& $taskBaselineExe 2>&1;$taskExit=$LASTEXITCODE
        $taskResult|Set-Content -LiteralPath (Join-Path $taskDir ($taskBaseline+'-tests.log')) -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
        if($taskExit -ne 0){throw ('Existing Hunt baseline failed '+$taskBaseline+' '+$taskArch)}
    }
    $taskNativePath=Join-Path $taskDir 'PartyBoundaryNativeCompileProbe.cpp';[IO.File]::WriteAllText($taskNativePath,$taskNative,[Text.Encoding]::UTF8)
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $taskVc,$taskArch,($taskArguments -join ' '),$taskNativePath,(Join-Path $taskDir 'NativeProbe.obj')
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'native-compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Native party boundary helper compile failed '+$taskArch)}
    'PASS actual native support boundary helper + Hunt.h /c: '+$taskArch
}
'Scope: actual idle-boundary helper+support adapter+Population/Hunt with mocked native resource/HP effects; no SQL/game/server execution.'
'HuntField SHA256='+(Get-FileHash -LiteralPath $taskHuntPath).Hash
'Hunt policy SHA256='+(Get-FileHash -LiteralPath (Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHunt.h')).Hash
'Output='+$taskOutput

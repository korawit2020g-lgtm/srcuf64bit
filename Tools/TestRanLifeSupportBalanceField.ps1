param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only focused test'}
$taskOutput=Join-Path $taskRoot ('test-results\SupportBalance-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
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

$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
$taskOldFixture=[IO.File]::ReadAllText((Join-Path $taskRoot 'Tests\RanLifePartyBuffFieldTests.cpp'))
$taskRejectFlag=if($taskOldFixture -match '\brejectCast\b'){'/DSUPPORT_TEST_REJECT_CAST'}else{''}
foreach($taskArch in $taskTargets){
 $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
 [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeSkillMetadataEnums.inc'),$taskEnums,[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifePartyBuffMetadataFixture.inc'),$taskFixture,[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifePartyBuffAdapterUnderTest.inc'),$taskPrototypes+"`r`n"+$taskAdapter,[Text.Encoding]::UTF8)
 $taskSource=Join-Path $taskRoot 'Tests\RanLifeSupportBalanceFieldTests.cpp';$taskExe=Join-Path $taskDir 'Test.exe'
 $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD {2} /I"{3}" "{4}" /Fo"{3}\Test.obj" /Fe"{5}"' -f $taskVc,$taskArch,$taskRejectFlag,$taskDir,$taskSource,$taskExe
 $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
 $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
 if($taskExit -ne 0){throw ('Focused support compile failed '+$taskArch)}
 $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
 $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
 if($taskExit -ne 0){throw ('Focused support tests failed '+$taskArch)}
}
'Rejected native-cast seam included: '+[bool]$taskRejectFlag
'Party adapter SHA256='+(Get-FileHash -LiteralPath (Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.inl')).Hash
'Scope: actual native-enum metadata+selector+request/effect proof against controlled Field, actor, HP, cooldown and cast ports; no live server or SQL'
'Output='+$taskOutput
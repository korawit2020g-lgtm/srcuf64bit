param([ValidateSet('both','x86','x64')][string]$Architecture='both')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskOutput=Join-Path $taskRoot ('test-results\PartyBuffField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
& (Join-Path $taskRoot 'Tools\TestRanLifeSkillMetadata.ps1') -Output (Join-Path $taskOutput 'Metadata') -Architecture $Architecture
$taskMetadata=[IO.File]::ReadAllText((Join-Path $taskRoot 'Tests\RanLifeSkillMetadataTests.cpp'))
$taskBoundary=$taskMetadata.IndexOf('static unsigned long checks',[StringComparison]::Ordinal)
if($taskBoundary -lt 0){throw 'Metadata fixture boundary missing.'}
$taskFixture=$taskMetadata.Substring(0,$taskBoundary).Replace('DWORD dwMAXLEVEL;','SNATIVEID sNATIVEID; DWORD dwMAXLEVEL;')
$taskFixture=$taskFixture.Replace('WORD wTARNUM,','WORD wAPPLYNUM,wTARNUM,')
$taskFixture=$taskFixture.Replace('../Lib_Client/G-Logic/RanLife/RanLifeSkillMetadata.h',(Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSkillMetadata.h').Replace('\','/'))
$taskAdapterPath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.inl'
$taskAdapter=[IO.File]::ReadAllText($taskAdapterPath)
$taskAdapter=[regex]::Replace($taskAdapter,'(?m)^#include[^\r\n]*\r?\n','')
$taskLand=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLLandMan.cpp'))
if($taskLand -notmatch '(?s)void GLLandMan::RegSkillAct \([^}]*SSKILLACT queued\(sACT\);[^}]*CaptureHunterPartyHealEffect[^}]*m_listSkillAct.push_back\(queued\)' -or
    $taskLand -notmatch '(?s)void GLLandMan::DoSkillAct \([^}]*VerifyHunterPartyHealEffect') {throw 'Native heal queue/delivery proof hooks missing'}
$taskHunt=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'))
$taskSelf=$taskHunt.Substring($taskHunt.IndexOf('BOOL GLChar::TryRanLifeSelfBuff'))
if($taskSelf.IndexOf('TryHunterPartySupport') -gt $taskSelf.IndexOf('DWORD(m_sHP.wNow)*100')){throw 'Wounded support must run before self-buff HP60 gate'}
$taskPrototypes=@'
namespace RanLife {
bool IsHunterHealingSkill(const GLSKILL*,WORD);
void CaptureHunterPartyHealEffect(GLGaeaServer&,GLLandMan&,SSKILLACT&);
bool VerifyHunterPartyHealEffect(GLGaeaServer&,GLLandMan&,const SSKILLACT&);
void CaptureHunterPartyBuffEffect(GLGaeaServer&,GLLandMan&,SSKILLACTEX&);
bool VerifyHunterPartyBuffEffect(GLGaeaServer&,GLLandMan&,const SSKILLACTEX&);
bool TryHunterPartyBuff(GLGaeaServer&,GLChar&,DWORD);
bool TryHunterPartySupport(GLGaeaServer&,GLChar&,DWORD);
bool IsHunterPartyBuffRequest(GLGaeaServer&,GLChar&,const GLMSG::SNETPC_REQ_SKILL&);
bool IsHunterPartyBuffCast(GLGaeaServer&,GLChar&,SNATIVEID,WORD,const STARID*);
bool IsHunterPartyBuffTarget(GLGaeaServer&,GLChar&,SNATIVEID,GLChar&);
bool IsHunterPartyBuffEffect(GLGaeaServer&,GLChar&,SNATIVEID,WORD,GLChar&);
void CancelHunterPartyBuff(GLChar&);
}
'@
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets) {
    $taskDir=Join-Path $taskOutput $taskArch
    New-Item -ItemType Directory -Path $taskDir | Out-Null
    Copy-Item -LiteralPath (Join-Path $taskOutput "Metadata\$taskArch\RanLifeSkillMetadataEnums.inc") -Destination $taskDir
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifePartyBuffMetadataFixture.inc'),$taskFixture,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifePartyBuffAdapterUnderTest.inc'),$taskPrototypes+"`r`n"+$taskAdapter,[Text.Encoding]::UTF8)
    $taskSource=Join-Path $taskRoot 'Tests\RanLifePartyBuffFieldTests.cpp'
    $taskExe=Join-Path $taskDir 'RanLifePartyBuffFieldTests.exe'
    $taskObj=Join-Path $taskDir 'RanLifePartyBuffFieldTests.obj'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD /Gm- /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVC,$taskArch,$taskDir,$taskSource,$taskObj,$taskExe
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8
    $taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Party adapter compile failed: '+$taskArch)}
    $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8
    $taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Party adapter tests failed: '+$taskArch)}
}
'Adapter source SHA256='+ (Get-FileHash -LiteralPath $taskAdapterPath).Hash
'Scope: exact party adapter+actual beneficial metadata+native enums; fake actors, map/range wrapper, skill execution and delayed effect delivery. No server/DB/live buffs proof.'
'Party buff output: '+$taskOutput

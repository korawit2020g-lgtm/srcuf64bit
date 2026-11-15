param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only test required'}
$taskOutput=Join-Path $taskRoot ('test-results\HuntResume-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
function Get-Block([string]$Source,[string]$Marker){
    $taskAt=$Source.IndexOf($Marker,[StringComparison]::Ordinal);if($taskAt -lt 0){throw ('Missing actual block '+$Marker)}
    $taskOpen=$Source.IndexOf('{',$taskAt);$taskDepth=0
    for($taskN=$taskOpen;$taskN -lt $Source.Length;++$taskN){
        if($Source[$taskN] -eq '{'){++$taskDepth}
        elseif($Source[$taskN] -eq '}'){--$taskDepth;if(!$taskDepth){return $Source.Substring($taskAt,$taskN-$taskAt+1)}}
    };throw 'Unclosed actual block'
}
$taskFieldPath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'
$taskIntegratedPath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'
$taskField=[IO.File]::ReadAllText($taskFieldPath);$taskIntegrated=[IO.File]::ReadAllText($taskIntegratedPath)
$taskStart=Get-Block $taskField 'BOOL GLGaeaServer::StartRanLifeHunt ('
$taskStop=Get-Block $taskField 'BOOL GLGaeaServer::StopRanLifeHunt ('
$taskStop=$taskStop.Replace('DWORD charID = 0','DWORD charID')
$taskAdmission=Get-Block $taskIntegrated 'if (field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) &&'
if($taskAdmission -notmatch 'IsACTION\(GLAT_IDLE\)' -or $taskAdmission -notmatch '!actor.m_actorMove.PathIsActive\(\)'){throw 'Missing bounded idle retry condition'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'HuntStartUnderTest.inc'),$taskStart,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'HuntStopUnderTest.inc'),$taskStop,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'HuntAdmissionUnderTest.inc'),$taskAdmission,[Text.Encoding]::UTF8)
    $taskFixture=Join-Path $taskRoot 'Tests\RanLifeHuntResumeTests.cpp';$taskExe=Join-Path $taskDir 'HuntResumeTests.exe'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDir,$taskFixture,(Join-Path $taskDir 'tests.obj'),$taskExe
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual hunt resume compile failed '+$taskArch)}
    $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Actual hunt resume tests failed '+$taskArch)}
}
'Scope: actual maintenance admission + Start/Stop wrapper + Population/Hunt; native actor/skill ports mocked. No SQL/game/server execution.'
'HuntField SHA256='+(Get-FileHash -LiteralPath $taskFieldPath).Hash
'Integrated SHA256='+(Get-FileHash -LiteralPath $taskIntegratedPath).Hash
'Output='+$taskOutput

param([string]$Output='F:\srcuf64bit\test-results\AutoNameServer',[ValidateSet('both','x64','x86')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only name adapter test'}
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\NameAppearanceServer.inl'))
$taskStart=$taskSource.IndexOf('DWORD GLChar::GetNameStatus() const',[StringComparison]::Ordinal)
$taskEnd=$taskSource.IndexOf('void GLChar::UpdateNameStatus()',$taskStart,[StringComparison]::Ordinal)
if($taskStart -lt 0 -or $taskEnd -le $taskStart){throw 'Actual name adapter not found'}
$taskAdapter=$taskSource.Substring($taskStart,$taskEnd-$taskStart)
if($taskAdapter -match '\bm_bUsingBot\s*=(?!=)' -or $taskAdapter -match 'ConsumeBotTime|QueryBotTime|UpdateBotStatus'){throw 'Appearance must not mutate bot admission/quota'}
$taskDrop=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharEx.cpp'))
if($taskDrop -notmatch '(?s)nameStatus=GetNameStatus\(\).*?nameStatus & 1.*?CHAR_BOT'){throw 'Spawn name flag is not derived from the same status'}
$taskFrame=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLChar.cpp'))
if($taskFrame -notmatch '(?s)ranLifeHunterPotionOwner=RanLife::HunterProgressionIdentity.*?m_pAutoPotion.m_bActive && !ranLifeHunterPotionOwner'){throw 'Hunter F6 double-consumer fence missing'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskArchitectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskArch in $taskArchitectures){
    $taskDir=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeAutoNameServerUnderTest.inc'),$taskAdapter,[Text.Encoding]::UTF8)
    $taskExe=Join-Path $taskDir 'AutoNameServerTests.exe'
    $taskObj=Join-Path $taskDir 'AutoNameServerTests.obj'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $taskVc,$taskArch,$taskDir,(Join-Path $taskRoot 'Tests\RanLifeAutoAppearanceServerTests.cpp'),$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Name adapter failed: $taskArch"}
}
'PASS exact status adapter + spawn/broadcast-source and single potion-owner source fences. No live game/DB.'

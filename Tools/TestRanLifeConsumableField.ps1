param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskOutput=Join-Path $taskRoot ('test-results\ConsumableField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskAdapterPath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeConsumableField.inl'
$taskAdapter=[IO.File]::ReadAllText($taskAdapterPath)
if($taskAdapter -match '\.INCREASE\s*\(|\.wTurnNum\s*[-+]?=(?!=)|\.InsertItem\s*\(|\.DeleteItem\s*\('){throw 'Adapter may not mutate resources/inventory directly'}
$taskAdapter=[regex]::Replace($taskAdapter,'(?m)^#include[^\r\n]*\r?\n','')
$taskActor=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLChar.cpp'))
$taskFrameHook=[regex]::Match($taskActor,'(?s)const bool ranLifeHunterPotionOwner=RanLife::HunterProgressionIdentity\(\s*IsRanLifePersistent\(\),GetRanLifeUserNum\(\),m_dwCharID\);.{0,600}?const bool ranLifeHunterFrameReady=ranLifeHunterPotionOwner && !RanLife::IsCommerceBusy\(\*this\);\s*if \(ranLifeHunterFrameReady\) RanLife::TryHunterF6Potion\(\*this,60,30,30\);')
if(!$taskFrameHook.Success -or ([regex]::Matches($taskActor,'RanLife::TryHunterF6Potion\(')).Count -ne 1){throw 'Missing unique exact persistent hunter per-frame F6 owner hook'}
if($taskActor -notmatch 'm_pAutoPotion\.m_bActive && !ranLifeHunterPotionOwner'){throw 'Human F6 must retain the AI owner exclusion'}
$taskDefinitions=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLItemDef.h'),[Text.Encoding]::GetEncoding(28591))
$taskEnums=''
foreach($taskName in @('EMITEM_TYPE','EMITEM_DRUG','EMITEM_FLAG')){
    $taskMatch=[regex]::Match($taskDefinitions,'(?s)\benum\s+'+$taskName+'\s*\{.*?\}\s*;')
    if(!$taskMatch.Success){throw ('Missing native enum '+$taskName)}
    $taskEnums+=[regex]::Replace([regex]::Replace($taskMatch.Value,'(?s)/\*.*?\*/',''),'(?m)//[^\r\n]*','')+"`r`n"
}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $taskOutput $taskArch
    New-Item -ItemType Directory -Path $taskDirectory|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'ConsumableAdapterUnderTest.inc'),$taskAdapter,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'ConsumableFrameHookUnderTest.inc'),$taskFrameHook.Value,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'ConsumableEnums.inc'),$taskEnums,[Text.Encoding]::ASCII)
    $taskSource=Join-Path $taskRoot 'Tests\RanLifeConsumableFieldTests.cpp';$taskExe=Join-Path $taskDirectory 'RanLifeConsumableFieldTests.exe'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /W4 /WX /MD /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDirectory,$taskSource,(Join-Path $taskDirectory 'tests.obj'),$taskExe
    $taskCompile=& cmd /d /s /c $taskCommand 2>&1
    $taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDirectory 'compile.log') -Encoding utf8
    $taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Consumable fixture compile failed '+$taskArch)}
    $taskResult=& $taskExe 2>&1
    $taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDirectory 'tests.log') -Encoding utf8
    $taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Consumable tests failed '+$taskArch)}
}
& (Join-Path $taskRoot 'Tools\TestRanLifeConsumableNativeCompile.ps1') -Output (Join-Path $taskOutput 'Native') -Architecture $Architecture
'Adapter SHA256='+(Get-FileHash -LiteralPath $taskAdapterPath).Hash
'Actual adapter/shared F6/native enums tested with mocked native item use; actual headers compile /c. No live game/server/DB test.'
'Output='+$taskOutput

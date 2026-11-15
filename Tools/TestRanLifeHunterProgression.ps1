param([string]$Output='F:\srcuf64bit\test-results\HunterProgression',[ValidateSet('x64','x86','both')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
$taskAdapter=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHunterProgression.inl'))
foreach($taskContract in @('GetCharID(actor.m_dwCharID)!=&actor','actor.MsgProcess((NET_MSG_GENERIC*)&request)','actor.CHECKLEARNABLE_SKILL(id)!=EMSKILL_LEARN_OK','field.ReqInvenQItem(actor.m_dwClientID,actor.m_dwGaeaID,&request)','actor.m_dwSkillPoint=beforePoints','step<4','changed<8','state.complete=!state.passChanged')){if(-not $taskAdapter.Contains($taskContract)){throw "Progression source contract missing: $taskContract"}}
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
if(-not $taskSource.Contains('MaintainHunterProgression(field,actor)')){throw 'Progression runtime hook missing'}
$taskLevel=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharMsg.cpp'))
if(-not $taskLevel.Contains('HunterProgressionIdentity(IsRanLifePersistent(),GetRanLifeUserNum(),m_dwCharID)') -or -not $taskLevel.Contains('hunter && !RanLife::HunterLevelUpAllowed(pvpHunter,m_wLevel)') -or -not $taskLevel.Contains('hunter && RanLife::IsConfiguredPvPGuildHunter(*this)')){throw 'Native automatic level-up path is not capped for AI hunters'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory|Out-Null
    $taskExe=Join-Path $taskDirectory 'HunterProgressionTests.exe'
    $taskObj=Join-Path $taskDirectory 'HunterProgressionTests.obj'
    $taskTest=Join-Path $taskRoot 'Tests\RanLifeHunterProgressionTests.cpp'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}" && "{4}"' -f $taskVc,$taskArch,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Progression tests failed: $taskArch"}
}
'PASS: compiled production policy x86/x64 + native adapter source contracts. No DB, game, rewards, quest or live save assertions.'

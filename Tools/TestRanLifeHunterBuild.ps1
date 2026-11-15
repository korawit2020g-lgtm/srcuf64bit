param([string]$Output='F:\srcuf64bit\test-results\HunterBuild',[ValidateSet('x64','x86','both')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHunterBuildField.inl'))
foreach($taskForbidden in @('RESET_SKILL','m_ExpSkills.clear')) {if($taskSource.Contains($taskForbidden)){throw "Build helper contains forbidden skill rewrite: $taskForbidden"}}
$taskRepairStart=$taskSource.IndexOf('    bool TryRepairHunterLevelStats(')
$taskRepairEnd=$taskSource.IndexOf('    bool TryAllocateHunterBuildStat(')
if($taskRepairStart -lt 0 -or $taskRepairEnd -le $taskRepairStart){throw 'Missing separate optional native level-floor helper'}
$taskRepair=$taskSource.Substring($taskRepairStart,$taskRepairEnd-$taskRepairStart)
$taskOriginal=$taskSource.Remove($taskRepairStart,$taskRepairEnd-$taskRepairStart)
if($taskOriginal -match '\bm_wStatsPoint\s*='){throw 'Existing allocator/respec must not rewrite original point budget'}
if($taskRepair -match '\bRESET_STATS\s*\(|\bRESET_SKILL\s*\(|m_ExpSkills|m_vecQuest|m_mapQuest|m_sStats\s*='){throw 'Optional floor may not reset stats, skills or reconstruct quest rewards'}
if(([regex]::Matches($taskRepair,'\bm_wStatsPoint\s*=')).Count -ne 1 -or -not $taskRepair.Contains('actor.m_wStatsPoint = WORD(repaired);')){throw 'Optional floor must contain only its guarded free-point deficit write'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory|Out-Null
    $taskExe=Join-Path $taskDirectory 'HunterBuildTests.exe'
    $taskObj=Join-Path $taskDirectory 'HunterBuildTests.obj'
    $taskTest=Join-Path $taskRoot 'Tests\RanLifeHunterBuildTests.cpp'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}"' -f $taskVc,$taskArch,$taskTest,$taskObj,$taskExe
    $taskCompile=& cmd /d /s /c $taskCommand 2>&1
    $taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDirectory 'compile.log') -Encoding utf8
    $taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw "Hunter build tests failed to compile: $taskArch"}
    $taskResult=& $taskExe 2>&1
    $taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDirectory 'tests.log') -Encoding utf8
    $taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw "Hunter build tests failed: $taskArch"}
}
'PASS: actual new build helper with fake native metadata/stat consumers on selected architectures. No DB, game, real reset/save assertions.'

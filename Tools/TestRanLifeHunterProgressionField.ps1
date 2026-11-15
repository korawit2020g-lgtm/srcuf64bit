param([ValidateSet('both','x86','x64')][string]$Architecture='both')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskSourcePath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHunterProgression.inl'
$taskSource=[IO.File]::ReadAllText($taskSourcePath)
$taskOutput=Join-Path $taskRoot ('test-results\HunterProgressionField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskCharDefine=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharDefine.h'))
$taskSkillHeader=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLSkill.h'))
$taskSkillDefine=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLSkillDefine.h'))
function Native-Number([string]$text,[string]$name){
    $taskMatch=[regex]::Match($text,'\b'+[regex]::Escape($name)+'\s*=\s*(\d+)\s*,')
    if(!$taskMatch.Success){throw ('Native numeric definition missing: '+$name)}
    return [uint32]::Parse($taskMatch.Groups[1].Value,[Globalization.CultureInfo]::InvariantCulture)
}
$taskDimensions='const DWORD EMSKILLCLASS_NSIZE='+ (Native-Number $taskCharDefine 'EMSKILLCLASS_NSIZE')+";`r`n"+
    'const int NATIVE_MAX_CLASSSKILL='+ (Native-Number $taskSkillHeader 'MAX_CLASSSKILL')+";`r`n"+
    'const WORD NATIVE_SKILL_MAX_LEVEL='+ (Native-Number $taskSkillDefine 'MAX_LEVEL')+";`r`n"+
    'const int GLCI_EXTREME_M='+ (Native-Number $taskCharDefine 'GLCI_EXTREME_M')+";`r`n"+
    'const int GLCI_EXTREME_W='+ (Native-Number $taskCharDefine 'GLCI_EXTREME_W')+";`r`n"
function Extract-Block([string]$marker,[bool]$struct=$false) {
    $taskStart=$taskSource.IndexOf($marker,[StringComparison]::Ordinal)
    if($taskStart -lt 0){throw ('Production block missing: '+$marker)}
    $taskDepth=0;$taskOpen=$taskSource.IndexOf('{',$taskStart)
    for($taskIndex=$taskOpen;$taskIndex -lt $taskSource.Length;++$taskIndex) {
        if($taskSource[$taskIndex] -eq '{'){++$taskDepth}
        elseif($taskSource[$taskIndex] -eq '}') {--$taskDepth;if(!$taskDepth){return $taskSource.Substring($taskStart,$taskIndex-$taskStart+1)+$(if($struct){';'}else{''})}}
    }
    throw ('Unclosed block: '+$marker)
}
$taskBlocks=@((Extract-Block 'struct HunterProgressionState' $true),(Extract-Block 'struct HunterProgressionSettings' $true))
$taskBlocks+='const HunterProgressionSettings& GetHunterProgressionSettings();'
foreach($taskName in @('bool TryHunterLevelCard','DWORD HunterStatsFingerprint','bool MaintainHunterProgression')){$taskBlocks+=Extract-Block $taskName}
$taskExtract=$taskBlocks -join "`r`n"
if((Extract-Block 'DWORD HunterStatsFingerprint') -match 'm_sSUMSTATS' -or
    (Extract-Block 'DWORD HunterStatsFingerprint') -notmatch 'm_wStatsPoint'){throw 'Fingerprint must use allocated stats+free points, not temporary totals'}
$taskSettings=Extract-Block 'struct HunterProgressionSettings' $true
$taskLoader=Extract-Block 'const HunterProgressionSettings& GetHunterProgressionSettings()'
if($taskSettings -notmatch 'repairLevelStats\(false\)' -or
    $taskLoader -notmatch 'GetPrivateProfileIntA\("Progression","RepairLevelStats",0,path\)' -or
    $taskLoader -notmatch 'repair\s*<=\s*1' -or
    $taskLoader -notmatch 'settings\.repairLevelStats\s*=\s*repair\s*==\s*1'){
    throw 'Level stat repair must default OFF, read explicit Progression/RepairLevelStats=0, and validate the boolean'
}
$taskMaintain=Extract-Block 'bool MaintainHunterProgression'
if($taskMaintain -notmatch '(?s)if\s*\(!actor\.IsACTION\(GLAT_IDLE\).*?return false;.*?settings\.repairLevelStats\s*&&\s*RanLife::TryRepairHunterLevelStats\(actor\).*?field\.StopRanLifeHunt.*?actor\.StopRanLifeCombat.*?return true;.*?if\s*\(state\.complete\).*?TryAllocateHunterBuildStat'){
    throw 'Optional repair must run only at idle, before retry/allocate, and interrupt only on actual repair'
}
New-Item -ItemType Directory -Path $taskOutput | Out-Null
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets) {
    $taskDir=Join-Path $taskOutput $taskArch
    New-Item -ItemType Directory -Path $taskDir | Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeHunterProgressionUnderTest.inc'),$taskExtract,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'HunterNativeDimensions.inc'),$taskDimensions,[Text.Encoding]::ASCII)
    $taskTest=Join-Path $taskRoot 'Tests\RanLifeHunterProgressionFieldTests.cpp'
    $taskExe=Join-Path $taskDir 'RanLifeHunterProgressionFieldTests.exe'
    $taskObj=Join-Path $taskDir 'RanLifeHunterProgressionFieldTests.obj'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /Gm- /I"{2}" /Fo"{3}" /Fe"{4}" "{5}"' -f $taskVC,$taskArch,$taskDir,$taskObj,$taskExe,$taskTest
    & $env:ComSpec /d /s /c $taskCommand 2>&1 | Tee-Object -FilePath (Join-Path $taskDir 'compile.log')
    if($LASTEXITCODE -ne 0){throw ('Progression adapter compile failed: '+$taskArch)}
    & $taskExe | Tee-Object -FilePath (Join-Path $taskDir 'tests.log')
    if($LASTEXITCODE -ne 0){throw ('Progression adapter test failed: '+$taskArch)}
}
'Actual progression adapter source SHA256: '+(Get-FileHash -LiteralPath $taskSourcePath -Algorithm SHA256).Hash
'Native dimensions: '+($taskDimensions -replace '\r?\n',' ')
'Scope: actual MaintainHunterProgression, TryHunterLevelCard and fingerprint/state at native table/rank dimensions; source contracts for default-OFF RepairLevelStats loader and idle/repair/retry/allocate order. Fake engine skill/level/card/stat/repair handlers, inventory, actor, Field and settings loader. No native grant, DB or game assertion.'
'Progression Field output: '+$taskOutput

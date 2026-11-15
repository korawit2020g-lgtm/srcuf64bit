param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskOutput=Join-Path $taskRoot ('test-results\MobSkillCastField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeMobSkillCastField.inl'))
$taskExtract=[regex]::Replace($taskSource,'(?m)^#include[^\r\n]*','')
$taskChar=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLChar.cpp'))
$taskLand=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLLandMan.cpp'))
foreach($taskCall in @('InitHunterMobSkillOrigin','IsHunterMobSkillTarget')){if(!$taskChar.Contains('RanLife::'+$taskCall)){throw ('Missing native damage hook '+$taskCall)}}
if(([regex]::Matches($taskChar,'RanLife::IsHunterMobSkillTarget')).Count -ne 2){throw 'Both SkillProc and AvoidProc must fence individual targets'}
foreach($taskCall in @('CaptureHunterMobSkillEffect','VerifyHunterMobSkillEffect','CaptureHunterMobSkillEffectEx','VerifyHunterMobSkillEffectEx')){if(!$taskLand.Contains('RanLife::'+$taskCall+'(')){throw ('Missing delayed hook '+$taskCall)}}
New-Item -ItemType Directory -Path $taskOutput|Out-Null
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskArchs=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskArchs){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeMobSkillAdapterUnderTest.inc'),$taskExtract,[Text.Encoding]::UTF8)
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /Gm- /D_CRT_SECURE_NO_WARNINGS /I"{2}" /Fo"{3}" /Fe"{4}" "{5}"' -f $taskVc,$taskArch,$taskDir,(Join-Path $taskDir 'Test.obj'),(Join-Path $taskDir 'Test.exe'),(Join-Path $taskRoot 'Tests\RanLifeMobSkillCastFieldTests.cpp')
    & $env:ComSpec /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw ('Compile failed '+$taskArch)}
    & (Join-Path $taskDir 'Test.exe')
    if($LASTEXITCODE -ne 0){throw ('Tests failed '+$taskArch)}
}
'PASS actual native source wiring contracts'
'Output: '+$taskOutput

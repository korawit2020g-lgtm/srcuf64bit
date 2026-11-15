param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskOutput=Join-Path $taskRoot ('test-results\LoggerDirectory-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskSource=[Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes((Join-Path $taskRoot 'Lib_Network\s_CLogSystem.cpp')))
$taskSource=[regex]::Replace($taskSource,'(?m)^#include[^\r\n]*\r?\n','')
$taskSource=[regex]::Replace($taskSource,'(?s)/\*.*?\*/','')
$taskSource=[regex]::Replace($taskSource,'(?m)//[^\r\n]*','')
if($taskSource -match '[^\x00-\x7f]'){throw 'Unexpected non-ASCII logger implementation after comments'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDir=Join-Path $taskOutput $taskArch
    New-Item -ItemType Directory -Path $taskDir | Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeLoggerUnderTest.inc'),$taskSource,[Text.Encoding]::ASCII)
    $taskTest=Join-Path $taskRoot 'Tests\RanLifeLoggerDirectoryTests.cpp'
    $taskExe=Join-Path $taskDir 'LoggerTests.exe'
    $taskObj=Join-Path $taskDir 'LoggerTests.obj'
    # Preserve the legacy logger's unused locals and member-shadowing names.
    $taskCmd='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /MD /W4 /WX /wd4189 /wd4458 /I"{2}" /Fo"{3}" /Fe"{4}" "{5}"' -f $taskVc,$taskArch,$taskDir,$taskObj,$taskExe,$taskTest
    & $env:ComSpec /d /s /c $taskCmd *> (Join-Path $taskDir 'compile.log')
    if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $taskDir 'compile.log');throw ('Logger compile failed: '+$taskArch)}
    $taskResult=& $taskExe $taskDir
    $taskExit=$LASTEXITCODE
    $taskResult | Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8
    $taskResult
    if($taskExit -ne 0){throw ('Logger regression failed: '+$taskArch)}
}
'Actual logger byte source SHA256='+ (Get-FileHash -LiteralPath (Join-Path $taskRoot 'Lib_Network\s_CLogSystem.cpp')).Hash
'Logger output='+$taskOutput

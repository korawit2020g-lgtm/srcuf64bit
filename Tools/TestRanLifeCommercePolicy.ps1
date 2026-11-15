param([ValidateSet('both','x86','x64')][string]$Architecture='both')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskOutput=Join-Path $taskRoot ('test-results\CommercePolicy-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskVs='C:\Program Files\Microsoft Visual Studio\18\Community'
$taskDev=Join-Path $taskVs 'Common7\Tools\VsDevCmd.bat'
if (!(Test-Path -LiteralPath $taskDev)) { throw 'Visual Studio developer environment missing.' }
New-Item -ItemType Directory -Path $taskOutput | Out-Null
$taskArchitectures=if ($Architecture -eq 'both') { @('x86','x64') } else { @($Architecture) }
foreach ($taskArch in $taskArchitectures) {
    $taskDir=Join-Path $taskOutput $taskArch
    New-Item -ItemType Directory -Path $taskDir | Out-Null
    $taskCompiler=Join-Path $taskVs ('VC\Tools\MSVC\14.50.35717\bin\Hostx64\'+$taskArch+'\cl.exe')
    $taskExe=Join-Path $taskDir 'RanLifeCommercePolicyTests.exe'
    $taskObj=Join-Path $taskDir 'RanLifeCommercePolicyTests.obj'
    $taskSource=Join-Path $taskRoot 'Tests\RanLifeCommercePolicyTests.cpp'
    $taskCommand='call "'+$taskDev+'" -no_logo -arch='+$taskArch+' -host_arch=x64 -vcvars_ver=14.50 && "'+$taskCompiler+'" /nologo /EHsc /W4 /WX /MT /Gm- /Fo"'+$taskObj+'" /Fe"'+$taskExe+'" "'+$taskSource+'"'
    & $env:ComSpec /d /s /c $taskCommand
    if ($LASTEXITCODE -ne 0) { throw ('Commerce policy compile failed: '+$taskArch) }
    & $taskExe
    if ($LASTEXITCODE -ne 0) { throw ('Commerce policy test failed: '+$taskArch) }
}
'Commerce policy output: '+$taskOutput

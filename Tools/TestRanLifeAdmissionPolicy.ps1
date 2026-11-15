param(
    [string]$Output='D:\srcuf\_Build\RanLife-AdmissionPolicy-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskRelative='Lib_Client\G-Logic\RanLife\RanLifeAdmissionPolicy.h'
if((Get-FileHash -LiteralPath (Join-Path $taskRoot $taskRelative)).Hash -ne
   (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $taskRelative)).Hash){
    throw "Admission policy mirror differs: $taskRelative"
}
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $taskVC)){throw "Compiler environment not found: $taskVC"}
$taskTest=Join-Path $taskRoot 'Tests\RanLifeAdmissionPolicyTests.cpp'
$taskArchitectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskTarget in $taskArchitectures){
    $taskOutput=Join-Path $Output $taskTarget
    New-Item -ItemType Directory -Force -Path $taskOutput | Out-Null
    $taskExe=Join-Path $taskOutput 'RanLifeAdmissionPolicyTests.exe'
    $taskObj=Join-Path $taskOutput 'RanLifeAdmissionPolicyTests.obj'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}" && "{4}"' -f $taskVC,$taskTarget,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Admission policy regression ($taskTarget) failed: $LASTEXITCODE"}
    "Admission policy $taskTarget /W4 /WX: PASS"
}
'Admission production header mirror: PASS'
'Scope: pure legacy C++ policy, exact school/dummy matching, in-memory admission/tick-wrap/cap tests; no SQL or live runtime integration.'

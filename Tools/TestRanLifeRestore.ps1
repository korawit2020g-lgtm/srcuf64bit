param(
    [string]$Output='D:\srcuf\_Build\RanLife-Restore-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$relative='Lib_Client\G-Logic\RanLife\RanLifeRestore.h'
if((Get-FileHash -LiteralPath (Join-Path $root $relative)).Hash -ne
   (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $relative)).Hash){
    throw "Restore policy mirror differs: $relative"
}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $vc)){throw "Compiler environment not found: $vc"}
$test=Join-Path $root 'Tests\RanLifeRestoreTests.cpp'
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $targetOutput=Join-Path $Output $target
    New-Item -ItemType Directory -Force -Path $targetOutput | Out-Null
    $exe=Join-Path $targetOutput 'RanLifeRestoreTests.exe'
    $obj=Join-Path $targetOutput 'RanLifeRestoreTests.obj'
    $command='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}" && "{4}"' -f $vc,$target,$test,$obj,$exe
    & cmd /d /s /c $command
    if($LASTEXITCODE -ne 0){throw "Restore regression ($target) failed: $LASTEXITCODE"}
    "Restore $target /W4 /WX: PASS"
}
'Restore production header mirror: PASS'
'Scope: pure C++03 policy and in-memory intent/restart models; no SQL or live runtime integration.'

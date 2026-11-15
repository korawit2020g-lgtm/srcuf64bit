param([string]$Output='D:\srcuf\_Build\RanLife-Mode-Tests')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'))
$start=$source.IndexOf('const RanLife::HuntDeployment* GLGaeaServer::GetRanLifeDeployment (')
$finish=$source.IndexOf('void GLGaeaServer::QueryRanLifeIntegratedStatus (',$start)
if($start -lt 0 -or $finish -le $start){throw 'Production mode methods not found'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeModeMethodsUnderTest.inc'),$source.Substring($start,$finish-$start),[Text.Encoding]::UTF8)
$helperStart=$source.IndexOf('    struct DesiredFieldState')
$helperEnd=$source.IndexOf('    bool RanLifeNameInRegistry',$helperStart)
if($helperStart -lt 0 -or $helperEnd -le $helperStart){throw 'Production desired helpers not found'}
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeDesiredFieldHelpersUnderTest.inc'),$source.Substring($helperStart,$helperEnd-$helperStart),[Text.Encoding]::UTF8)
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$test=Join-Path $root 'Tests\RanLifeModeFieldTests.cpp'
$exe=Join-Path $Output 'RanLifeModeFieldTests.exe'
$command='call "{0}" x64 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{1}" "{2}" /Fo"{1}\RanLifeModeFieldTests.obj" /Fe"{3}" && "{3}"' -f $vc,$Output,$test,$exe
& cmd /d /s /c $command
if($LASTEXITCODE -ne 0){throw "Mode Field regression failed: $LASTEXITCODE"}
foreach($relative in @('Lib_Client\G-Logic\RanLife\RanLifeMode.h','Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp')) {
    if((Get-FileHash -LiteralPath (Join-Path $root $relative)).Hash -ne
       (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $relative)).Hash){throw "Mode mirror differs: $relative"}
}
'Mode core and extracted production methods mirror checks: PASS'

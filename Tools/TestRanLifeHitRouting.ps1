param([string]$Output='D:\srcuf\_Build\RanLife-M57-Tests', [string]$FieldSource='')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if(!$FieldSource){$FieldSource=Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'}
$source=[IO.File]::ReadAllText($FieldSource)
$start=$source.IndexOf('BOOL GLGaeaServer::ValidateRanLifeHit (')
$finish=$source.IndexOf('void GLGaeaServer::FrameMoveRanLifeHunt ()',$start)
if($start -lt 0 -or $finish -le $start){throw 'Production hit validator not found'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
# Generated test input is taken verbatim from the current production source.
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeHitValidatorUnderTest.inc'),
    $source.Substring($start,$finish-$start),[Text.Encoding]::UTF8)
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$test=Join-Path $root 'Tests\RanLifeHitRoutingTests.cpp'
$exe=Join-Path $Output 'RanLifeHitRoutingTests.exe'
$command='call "{0}" x64 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{1}" "{2}" /Fo"{1}\RanLifeHitRoutingTests.obj" /Fe"{3}" && "{3}"' -f $vc,$Output,$test,$exe
& cmd /d /s /c $command
if($LASTEXITCODE -ne 0){throw "Hit routing regression failed: $LASTEXITCODE"}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
$start=$source.IndexOf('    void AddStarterBox (')
$finish=$source.IndexOf('    float DistanceSquared (',$start)
if($start -lt 0 -or $finish -le $start){throw 'Production starter box handlers not found'}
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeStarterBoxesUnderTest.inc'),
    $source.Substring($start,$finish-$start),[Text.Encoding]::UTF8)
$test=Join-Path $root 'Tests\RanLifeStarterBoxTests.cpp'
$exe=Join-Path $Output 'RanLifeStarterBoxTests.exe'
$command='call "{0}" x64 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{1}" "{2}" /Fo"{1}\RanLifeStarterBoxTests.obj" /Fe"{3}" && "{3}"' -f $vc,$Output,$test,$exe
& cmd /d /s /c $command
if($LASTEXITCODE -ne 0){throw "Starter box regression failed: $LASTEXITCODE"}

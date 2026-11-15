param([string]$Output='D:\srcuf\_Build\RanLife-Monster-Spawn-Tests')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$relative='Lib_Client\G-Logic\RanLife\RanLifeMonsterSpawn.inl'
$source=[IO.File]::ReadAllText((Join-Path $root $relative))
if($source -notmatch 'bool ResolveMonsterSpawn\('){throw 'Production monster resolver not found'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeMonsterSpawnUnderTest.inc'),$source,[Text.Encoding]::UTF8)
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$test=Join-Path $root 'Tests\RanLifeMonsterSpawnTests.cpp'
$exe=Join-Path $Output 'RanLifeMonsterSpawnTests.exe'
$command='call "{0}" x64 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{1}" "{2}" /Fo"{1}\RanLifeMonsterSpawnTests.obj" /Fe"{3}" && "{3}"' -f $vc,$Output,$test,$exe
& cmd /d /s /c $command
if($LASTEXITCODE -ne 0){throw "Monster spawn regression failed: $LASTEXITCODE"}
if((Get-FileHash -LiteralPath (Join-Path $root $relative)).Hash -ne
   (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $relative)).Hash){throw 'Monster resolver mirror differs'}
'Production monster resolver mirror: PASS'

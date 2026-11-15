$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$out=Join-Path $root 'test-results\Global195-20261028-01'
New-Item -ItemType Directory -Path $out -Force | Out-Null
$source=[IO.File]::ReadAllText((Join-Path $root 'GameClient\GameClient2.cpp'),[Text.Encoding]::GetEncoding(28591))
$source=[regex]::Replace($source,'(?m)^#include "(?:stdafx|GameClient2)\.h"\r?$','')
[IO.File]::WriteAllText((Join-Path $out 'NativeInstanceLimit.inc'),$source,[Text.Encoding]::GetEncoding(28591))
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$cmd='call "{0}" x86 -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MT /DNDEBUG /D_MBCS /D_CRT_SECURE_NO_WARNINGS /I"{1}\GameClient" /I"{2}" "{1}\Tools\Global195InstanceLimitProbe.cpp" /Fo"{2}\InstanceLimit.obj" /Fe"{2}\InstanceLimit.exe"' -f $vc,$root,$out
& $env:ComSpec /d /s /c $cmd *> (Join-Path $out 'instance-compile.log')
if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $out 'instance-compile.log') -Tail 12;throw 'Instance test build failed'}
& 'C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe' -B (Join-Path $root 'Tools\TestGlobal195InstanceLimit.py')
if($LASTEXITCODE -ne 0){throw 'Native instance limit test failed'}

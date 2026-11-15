$ErrorActionPreference='Stop'
$root='F:\srcuf64bit';$out=Join-Path $root 'test-results\Global195-MixedArch-20261028-02'
New-Item -ItemType Directory -Path $out -Force | Out-Null
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach($arch in @('x86','x64')){
    $cmd='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MT /DUNICODE /D_UNICODE "{2}\Tools\Global195RuntimeProbe.cpp" /Fo"{3}\Probe-{1}.obj" /Fe"{3}\Probe-{1}.exe"' -f $vc,$arch,$root,$out
    & $env:ComSpec /d /s /c $cmd *> (Join-Path $out ('compile-'+$arch+'.log'))
    if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $out ('compile-'+$arch+'.log')) -Tail 10;throw 'Runtime probe compile failed'}
}
'Built x86/x64 activation-context probes; no server execution.'

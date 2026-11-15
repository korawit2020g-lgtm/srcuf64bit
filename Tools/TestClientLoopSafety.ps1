param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientPerformanceSafe-20261017')
$ErrorActionPreference='Stop'
$text=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes('D:\srcuf64bit\GameClient\GameClient.cpp'))
$method=[regex]::Match($text,'(?ms)^int CGameClientApp::Run\(\)\s*\r?\n\{.*?^\}')
if(-not $method.Success){throw 'Production Run method not found'}
[IO.File]::WriteAllText((Join-Path $PackageRoot 'QA\ClientRunMethod.inl'),$method.Value,[Text.UTF8Encoding]::new($false))
& cmd /d /c "D:\srcuf\Tools\TestClientLoopSafety.cmd `"$PackageRoot\QA`""
if($LASTEXITCODE -ne 0){throw 'Run-loop regression failed'}

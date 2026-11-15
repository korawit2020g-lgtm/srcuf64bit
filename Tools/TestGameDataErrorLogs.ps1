param([string]$Workspace='D:\srcuf', [string]$PackageRoot='D:\srcuf\_Package\DataErrorLogging-20261012', [string]$QAName='QA')
$ErrorActionPreference='Stop'
$qa=Join-Path $PackageRoot $QAName
New-Item -ItemType Directory -Path $qa -Force | Out-Null
$enc=[Text.Encoding]::GetEncoding(28591)
$debug=[IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\DxCommon\DebugSet.cpp'),$enc)
$start=$debug.IndexOf('void ToLogFile (',[StringComparison]::Ordinal)
$end=$debug.IndexOf('void ClearFile (',$start,[StringComparison]::Ordinal)
if($start -lt 0 -or $end -le $start){throw 'Production log function not found'}
[IO.File]::WriteAllBytes((Join-Path $qa 'ErrorLoggingProduction.inl'),$enc.GetBytes($debug.Substring($start,$end-$start)))
$start=$debug.IndexOf('if ( szLogDirectory && *szLogDirectory )',[StringComparison]::Ordinal)
$end=$debug.IndexOf('m_bLogFileFinalOpen =',$start,[StringComparison]::Ordinal)
if($start -lt 0 -or $end -le $start){throw 'Production directory routing block not found'}
[IO.File]::WriteAllBytes((Join-Path $qa 'GameDataDebugPathProduction.inl'),$enc.GetBytes($debug.Substring($start,$end-$start)))
$crash=[IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\Utils\MinBugTrap.cpp'),$enc)
$start=$crash.IndexOf('void BUG_TRAP::BugTrapInstall(',[StringComparison]::Ordinal)
if($start -lt 0){throw 'Production crash wrapper not found'}
[IO.File]::WriteAllBytes((Join-Path $qa 'GameDataBugTrapProduction.inl'),$enc.GetBytes($crash.Substring($start)))
$env:PATH='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\IDE;C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\bin;'+$env:PATH
$env:INCLUDE='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\include;C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\PlatformSDK\Include'
$env:LIB='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\lib;C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\PlatformSDK\Lib'
foreach($test in @('ErrorLoggingTests','GameDataErrorLoggingTests')){
    & 'C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\bin\cl.exe' /nologo /EHsc /I"$qa" /Fo"$qa\$test.obj" /Fe"$qa\$test.exe" (Join-Path $Workspace "Tests\$test.cpp") /link kernel32.lib user32.lib
    if($LASTEXITCODE -ne 0){throw "Compile failed: $test"}
    $fixture=Join-Path $qa ($test+'-fixtures')
    if(Test-Path -LiteralPath $fixture){throw 'Fixture already exists; choose a new QA directory'}
    & (Join-Path $qa "$test.exe") $fixture
    if($LASTEXITCODE -ne 0){throw "Test failed: $test"}
}
& (Join-Path $Workspace 'Tests\ErrorLoggingSourceTests.ps1') -Workspace $Workspace

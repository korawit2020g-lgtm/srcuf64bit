param([string]$Workspace='D:\srcuf',[string]$PackageRoot='D:\srcuf\_Package\DocumentsTwoLogs-20261012')
$ErrorActionPreference='Stop'
$qa=Join-Path $PackageRoot 'QA'
if(Test-Path -LiteralPath $qa){throw 'QA directory exists'}
New-Item -ItemType Directory -Path $qa | Out-Null
$enc=[Text.Encoding]::GetEncoding(28591)
$source=[IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\DxCommon\DebugSet.cpp'),$enc)
function Export-Block([string]$Start,[string]$End,[string]$Name) {
    $begin=$source.IndexOf($Start,[StringComparison]::Ordinal)
    $finish=$source.IndexOf($End,$begin,[StringComparison]::Ordinal)
    if($begin -lt 0 -or $finish -le $begin){throw "Production block missing: $Name"}
    [IO.File]::WriteAllBytes((Join-Path $qa $Name),$enc.GetBytes($source.Substring($begin,$finish-$begin)))
}
Export-Block 'void ToFile (' 'void ToTracingFile (' 'TwoLogToFile.inl'
Export-Block 'void ToFileWithTime (' 'void ToHackingFile(' 'TwoLogToFileWithTime.inl'
Export-Block 'void ToLogFile (' 'void ClearFile (' 'TwoLogGeneral.inl'
Export-Block 'void ToLogFile (' 'void ClearFile (' 'ErrorLoggingProduction.inl'
Export-Block 'void ClearFile (' 'const char* GetPath' 'TwoLogClear.inl'
$begin=$source.IndexOf('std::string strErrorVersion_LogFileName',[StringComparison]::Ordinal)
$finish=$source.IndexOf('namespace CLOCKCHECK',$begin,[StringComparison]::Ordinal)
$errors=$source.Substring($begin,$finish-$begin)
$closing=$errors.LastIndexOf('};',[StringComparison]::Ordinal)
if($closing -lt 0){throw 'Error function namespace end missing'}
[IO.File]::WriteAllBytes((Join-Path $qa 'TwoLogErrors.inl'),$enc.GetBytes($errors.Substring(0,$closing)))
$env:PATH='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\IDE;C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\bin;'+$env:PATH
$env:INCLUDE='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\include;C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\PlatformSDK\Include'
$env:LIB='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\lib;C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\PlatformSDK\Lib'
foreach($test in @('ErrorLoggingTests','DocumentsTwoLogsTests')){
    & 'C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7\bin\cl.exe' /nologo /EHsc /I"$qa" /Fo"$qa\$test.obj" /Fe"$qa\$test.exe" (Join-Path $Workspace "Tests\$test.cpp") /link kernel32.lib user32.lib
    if($LASTEXITCODE -ne 0){throw "Compile failed: $test"}
    & (Join-Path $qa "$test.exe") (Join-Path $qa "$test-fixtures")
    if($LASTEXITCODE -ne 0){throw "Test failed: $test"}
}
$response=[IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\DxResponseMan.cpp'),$enc)
$crash=[IO.File]::ReadAllText((Join-Path $Workspace 'Lib_Engine\Utils\MinBugTrap.cpp'),$enc)
if(-not $response.Contains('CDebugSet::OneTimeSceneInit ( szPROFILE, true );') -or
    $response.Contains('GameErrorLogPath::Prepare(') -or $crash.Contains('BTA_SAVEREPORT')){
    throw 'Documents routing / no automatic crash archive source check failed'
}
if(-not $source.Contains('strFileName = ClientTwoLogPolicy::Limited() ? "ErrorCode.txt" : "log.txt";')){throw 'Generic log routing missing'}
foreach($signature in @('ToTracingFile','ToHackingFile','ToBillionUpdateFile','TempOnOff')){
    $start=$source.IndexOf("void $signature",[StringComparison]::Ordinal)
    if($start -lt 0 -or -not $source.Substring($start,220).Contains('if ( ClientTwoLogPolicy::Limited() ) return;')){
        throw "Extra client writer not disabled: $signature"
    }
}
Write-Output 'PASS: Documents profile retained, general log goes to ErrorCode, extra MiniA writers and automatic crash archives disabled; non-client writer behavior retained.'

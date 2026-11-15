param([string]$Output='D:\srcuf\_Build\OfflinePlayerReconnectAuth-Tests')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskRelative='Lib_Network\OfflinePlayerReconnectAuth.inl'
$taskOriginal=Join-Path $taskRoot $taskRelative
$taskMirror=Join-Path 'D:\srcuf64bit' $taskRelative
if((Get-FileHash -LiteralPath $taskOriginal -Algorithm SHA256).Hash -ne
    (Get-FileHash -LiteralPath $taskMirror -Algorithm SHA256).Hash){throw 'Reconnect proof implementation mirror differs'}
$taskSource=[IO.File]::ReadAllText($taskOriginal)
foreach($taskForbidden in @('ExecuteSpInt','Print(','GetErrorString','UserLogout','UserCheck(',
    'SetAccountPass','MsgLogInBack','sprintf','CString')){
    if($taskSource.Contains($taskForbidden)){throw "Unexpected query/logging/account mutation path: $taskForbidden"}
}
foreach($taskRequired in @('int COdbcManager::CheckOfflinePlayerReconnectAuth(',
    '{call dbo.sp_OfflinePlayerReconnectAuth(?,?,?,?,?,?,?,?)}',
    'm_pUserDB->GetConnection()', '::SQLBindParameter(', '::SQLMoreResults(',
    'SQL_RESET_PARAMS', 'SQL_NULL_DATA', 'm_pUserDB->FreeConnection(connection)')){
    if(-not $taskSource.Contains($taskRequired)){throw "Missing actual reconnect proof contract: $taskRequired"}
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$taskLog=Join-Path $Output 'results.log'
Start-Transcript -Path $taskLog -Force | Out-Null
try {
    'Actual reconnect proof mirror and no-log/no-mutation source contracts: PASS'
    $taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
    foreach($taskArch in @('x86','x64')){
        $taskDirectory=Join-Path $Output $taskArch
        New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
        $taskTest=Join-Path $taskRoot 'Tests\OfflinePlayerReconnectAuthTests.cpp'
        $taskInclude=Join-Path $taskRoot 'Lib_Network'
        $taskExe=Join-Path $taskDirectory 'OfflinePlayerReconnectAuthTests.exe'
        $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}\OfflinePlayerReconnectAuthTests.obj" /Fe"{5}" && "{5}"' -f $taskVC,$taskArch,$taskInclude,$taskTest,$taskDirectory,$taskExe
        & cmd /d /s /c $taskCommand
        if($LASTEXITCODE -ne 0){throw "Actual $taskArch offline reconnect auth regression failed: $LASTEXITCODE"}
    }
    'Both architectures compiled the actual production inl using real Windows ODBC types and API doubles; no SQL executed'
} finally { Stop-Transcript | Out-Null }

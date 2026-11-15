param([string]$Output='D:\srcuf\_Build\OfflinePlayerAccountStore-Tests')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
foreach($taskName in @('OfflinePlayerAccountStore.h','OfflinePlayerAccountStore.inl')){
    $taskOriginal=Join-Path (Join-Path $taskRoot 'Lib_Network') $taskName
    $taskMirror=Join-Path 'D:\srcuf64bit\Lib_Network' $taskName
    if((Get-FileHash -LiteralPath $taskOriginal -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath $taskMirror -Algorithm SHA256).Hash){throw "Account store mirror differs: $taskName"}
}
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Network\OfflinePlayerAccountStore.inl'))
foreach($taskForbidden in @('ExecuteSpInt','SQLExecDirect','GetErrorString','Print(','printf','m_pGameDB','UserCheck(','UserLogoutSimple','SetAccountPass')){
    if($taskSource.Contains($taskForbidden)){throw "Unexpected query/logging/identity bypass: $taskForbidden"}
}
foreach($taskRequired in @('OfflineSessionStatus(', 'OfflineSessionStatusByLogin(', 'BeginOfflineSession(',
    'OfflineSessionStatusToken(', 'AdvanceOfflineSession(', 'FinishOfflineSession(', 'DebitOfflineBotTime(', 'SQLMoreResults(', 'SQL_RESET_PARAMS')){
    if(-not $taskSource.Contains($taskRequired)){throw "Missing actual store contract: $taskRequired"}
}
$taskSqlRoot=Join-Path $taskRoot 'Database\OfflinePlayer'
$taskSessions=[IO.File]::ReadAllText((Join-Path $taskSqlRoot 'Migration-P2-AccountSessions.sql'))
$taskDebit=[IO.File]::ReadAllText((Join-Path $taskSqlRoot 'Migration-P2-BotDebit.sql'))
$taskAudit=[IO.File]::ReadAllText((Join-Path $taskSqlRoot 'Audit-P2-ReadOnly.sql'))
foreach($taskSql in @($taskSessions,$taskDebit)){
    if($taskSql -match '(?m)^\s*GO\s*$|(?i)ALTER\s+PROCEDURE|(?i)DROP\s+(TABLE|PROCEDURE)'){
        throw 'Migrations must remain one guarded non-overwriting SQL2008 batch'
    }
    foreach($taskRequired in @('BEGIN TRY','BEGIN TRANSACTION','ROLLBACK','COMMIT','UPDLOCK,HOLDLOCK','EXISTS_REVIEW_NO_CHANGES')){
        if(-not $taskSql.Contains($taskRequired)){throw "Missing transactional/source SQL contract: $taskRequired"}
    }
}
foreach($taskRequired in @('WHERE State>0','OwnerToken uniqueidentifier','@Current=@Stage','@Stage IN(2,3)',
    '@State<>4','UserLoginState=0','@ExpectedTransactionDepth','XACT_STATE()<>1',
    'IF @Parameters=6 EXEC dbo.user_logout','@TotalTime,@OfflineTime', 'S.State<>0','U.UserID=@Login')){
    if(-not $taskSessions.Contains($taskRequired)){throw "Missing journal lifecycle/source contract: $taskRequired"}
}
& (Join-Path $PSScriptRoot 'TestOfflinePlayerLogoutSignature.ps1') -Output (Join-Path $Output 'LogoutSignature')
$taskFinishAt=$taskSessions.IndexOf('EXEC(N''CREATE PROCEDURE dbo.sp_FinishOfflineSession',[StringComparison]::Ordinal)
if($taskFinishAt -lt 0){throw 'Finish procedure source not found'}
$taskFinish=$taskSessions.Substring($taskFinishAt)
$taskLogoutAt=$taskFinish.IndexOf('IF @Parameters=6 EXEC dbo.user_logout',[StringComparison]::Ordinal)
$taskDepthAt=$taskFinish.IndexOf('IF @@TRANCOUNT<>@ExpectedTransactionDepth',[StringComparison]::Ordinal)
$taskObservedAt=$taskFinish.IndexOf('AND UserLoginState=0',[StringComparison]::Ordinal)
$taskReleaseAt=$taskFinish.IndexOf('UPDATE dbo.OfflinePlayerSessions SET State=0',[StringComparison]::Ordinal)
if($taskLogoutAt -lt 0 -or $taskDepthAt -le $taskLogoutAt -or $taskObservedAt -le $taskDepthAt -or $taskReleaseAt -le $taskObservedAt){
    throw 'Actual finish source must call logout, verify transaction and observed logout, THEN release journal'
}
foreach($taskRequired in @('@PriorUser=@UserNum AND @PriorSeconds=@Seconds AND @PriorLimit=@FreeLimit',
    'SET @Result=@PriorRemaining','@StoredDay<>@DayKey','SET @FreeUsed=0','@Result=-2',
    'PaidSeconds=@Paid-(@Seconds-@UseFree)','INSERT dbo.OfflineBotDebitReceipt','@Balance-@Seconds>2147483647')){
    if(-not $taskDebit.Contains($taskRequired)){throw "Missing idempotent debit/source contract: $taskRequired"}
}
$taskAuditTokens=[regex]::Replace($taskAudit,'(?s)/\*.*?\*/','')
if($taskAuditTokens -match '(?i)\b(INSERT|UPDATE|DELETE|EXEC|CREATE|ALTER|DROP|MERGE)\b'){
    throw 'Read-only audit must inspect metadata only'
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$taskTransition=[regex]::Match($taskSessions,'(?s)IF NOT\s*(\(\(@Current=1.*?\)\))\s*BEGIN ROLLBACK; SET @Result=0; RETURN; END;')
if(-not $taskTransition.Success){throw 'Actual SQL allowed-transition predicate not found'}
$taskExpression=$taskTransition.Groups[1].Value -replace '@Stage\s+IN\(2,3\)','(stage==2 || stage==3)'
$taskExpression=$taskExpression -replace '@Current','current' -replace '@Stage','stage'
$taskExpression=$taskExpression -replace '(?<![=!<>])=(?!=)','==' -replace '\bAND\b','&&' -replace '\bOR\b','||'
if($taskExpression -match '[^a-z0-9()=|&\s]'){throw 'Unexpected token in extracted SQL transition expression'}
$taskGenerated=Join-Path $Output 'OfflineStoreSqlTransitions.generated.h'
[IO.File]::WriteAllText($taskGenerated,('static bool SourceSqlAdvanceAllowed(int current,int stage) {'+
    'if(current==stage && current>=1 && current<=4)return true;return '+$taskExpression+';}'),[Text.Encoding]::ASCII)
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try {
    'Actual helper mirrors/no-log/UserDB contracts and SQL source inspection: PASS (NOT SQL execution)'
    $taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
    foreach($taskArch in @('x86','x64')){
        $taskDirectory=Join-Path $Output $taskArch
        New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
        $taskTest=Join-Path $taskRoot 'Tests\OfflinePlayerAccountStoreTests.cpp'
        $taskExe=Join-Path $taskDirectory 'OfflinePlayerAccountStoreTests.exe'
        $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}\Lib_Network" /I"{6}" "{3}" /Fo"{4}\OfflinePlayerAccountStoreTests.obj" /Fe"{5}" && "{5}"' -f $taskVC,$taskArch,$taskRoot,$taskTest,$taskDirectory,$taskExe,$Output
        & cmd /d /s /c $taskCommand
        if($LASTEXITCODE -ne 0){throw "Actual $taskArch account store regression failed: $LASTEXITCODE"}
    }
    'Both architectures compiled actual seven COdbcManager methods with Windows GUID/ODBC ABI doubles and source-extracted SQL transition predicate; NO live database/SQL executed'
} finally { Stop-Transcript | Out-Null }

param([string]$OriginalProcedure='')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$script:taskChecks=0
function Check([bool]$Condition,[string]$Message){
    if(!$Condition){throw "FAIL: $Message"}
    $script:taskChecks++
}
$taskSQL=[IO.File]::ReadAllText((Join-Path $taskRoot 'Database\OfflinePlayer\Create-ReconnectAuthProof.sql'))
$taskAudit=[IO.File]::ReadAllText((Join-Path $taskRoot 'Database\OfflinePlayer\Audit-ReconnectAuth-ReadOnly.sql'))
$taskMatch=[regex]::Match($taskSQL,"EXEC\(N'(?<body>(?:[^']|'')*)'\);",[Text.RegularExpressions.RegexOptions]::Singleline)
Check $taskMatch.Success 'dynamic CREATE extracted without executing SQL'
$taskBody=$taskMatch.Groups['body'].Value.Replace("''","'")
Check ($taskBody.StartsWith('CREATE PROCEDURE dbo.sp_OfflinePlayerReconnectAuth')) 'new dedicated procedure only'
Check ($taskSQL -notmatch '(?im)^\s*(ALTER|DROP)\s+PROCEDURE') 'existing login procedure never replaced'
foreach($taskSignature in @('@userId char(25)','@userPass char(25)','@userIp char(25)',
    '@SvrGrpNum int','@SvrNum int','@proPass varchar(6)','@proNum varchar(2)','@nReturn int OUTPUT')){
    Check ($taskBody.Contains($taskSignature)) ('exact supplied login parameter '+$taskSignature)
}
foreach($taskColumn in @('UserNum','UserID','UserPass','UserLoginState','UserAvailable','UserBlock','UserBlockDate','SGNum','SvrNum')){
    Check ($taskSQL.Contains("COL_LENGTH(N'dbo.UserInfo',N'$taskColumn') IS NULL")) ('preflight column '+$taskColumn)
}
foreach($taskColumn in @("COL_LENGTH(N'dbo.BlockAddress',N'BlockAddress')", "COL_LENGTH(N'dbo.IPInfo',N'ipAddress')", "COL_LENGTH(N'dbo.IPInfo',N'useAvailable')")){
    Check ($taskSQL.Contains($taskColumn)) ('IP-policy schema preflight '+$taskColumn)
}
foreach($taskGate in @('SET @nReturn=0;','SET @AccountRows=0;','@AccountRows=COUNT(*) OVER()','@AccountRows<>1',
    'UserID=@userId AND UserPass=@userPass AND UserAvailable=1',
    'UserLoginState=1 AND SGNum=@SvrGrpNum AND SvrNum=@SvrNum',
    '@Blocked IS NULL OR @Blocked NOT IN(0,1)',
    '@Blocked=1 AND (@BlockUntil IS NULL OR @BlockUntil>GETDATE())',
    'FROM dbo.BlockAddress WHERE BlockAddress=@userIp','@proNum IS NULL',
    "@proNum LIKE '%[^0-9]%'", 'COL_LENGTH(N''dbo.Randpass'',@Column)')){
    if($taskGate.Contains("N''")){$taskGate=$taskGate.Replace("''","'")}
    Check ($taskBody.Contains($taskGate)) ('authoritative fail-closed gate '+$taskGate)
}
foreach($taskBinding in @('QUOTENAME(@Column)',"WHERE userid=@ID AND ",
    "N'@ID char(25),@Proof varchar(6),@Count int OUTPUT'",
    '@ID=@userId,@Proof=@proPass,@Count=@Matches OUTPUT','IF @Matches<>1 RETURN 0;',
    'AND ISNULL(useAvailable,0)<>1','SET @nReturn=@UserNum;')){
    Check ($taskBody.Contains($taskBinding)) ('bound proof contract '+$taskBinding)
}
Check ($taskBody -notmatch '(?im)^\s*(INSERT|UPDATE|DELETE|ALTER|DROP|TRUNCATE|GRANT|REVOKE)\b') 'proof has no account/permission writes'
Check (!$taskBody.Contains('NOLOCK')) 'proof does not use dirty reads'
Check (!$taskBody.Contains('user_verify(')) 'proof never invokes state-changing original login'
Check ($taskSQL.Contains('BEGIN TRY') -and $taskSQL.Contains('BEGIN CATCH') -and
       $taskSQL.LastIndexOf('END CATCH;') -lt $taskSQL.LastIndexOf('PASS_RECONNECT_AUTH_PROOF_CREATED_USER_VERIFY_UNCHANGED')) 'creation failure cannot report PASS'
Check ($taskSQL.Contains("OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth',N'P') IS NULL") -and
       $taskSQL.Contains('Reconnect authentication procedure verification failed.')) 'post-CREATE verification required'
Check ($taskSQL.Contains('EXISTS_REVIEW_BEFORE_REPLACING')) 'existing proof definition is not overwritten'
Check (($taskSQL+$taskAudit) -notmatch '(?i)\b(THROW|MERGE|CREATE OR ALTER)\b') 'no newer SQL constructs'
Check ($taskAudit.Contains('SIGNATURE_OK_BODY_AND_SERVER_INTEGRATION_STILL_REQUIRE_REVIEW')) 'metadata audit cannot certify runtime readiness'
Check ($taskAudit -notmatch '(?im)^\s*(UPDATE|DELETE|ALTER|DROP|TRUNCATE|GRANT|REVOKE)\s') 'audit has no persistent writes'
Check ($taskAudit -notmatch '(?i)\bFROM\s+dbo\.(UserInfo|Randpass)\b') 'audit does not select accounts or passwords'
if($OriginalProcedure){
    $taskOriginal=[IO.File]::ReadAllText($OriginalProcedure)
    $taskDuplicate=$taskOriginal.IndexOf('SET @nReturn = 5')
    Check ($taskDuplicate -gt 0) 'supplied original duplicate return located'
    foreach($taskLaterGate in @('---Login delay check','FROM BlockAddress','FROM IPInfo','IF (@nBlock = 1)')){
        Check ($taskOriginal.IndexOf($taskLaterGate) -gt $taskDuplicate) ('original duplicate precedes '+$taskLaterGate)
    }
}
"PASS: $script:taskChecks reconnect-auth SQL source contracts. No SQL parser/DB execution, authentication attempt or deployment performed."

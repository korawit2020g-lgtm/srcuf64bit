param(
 [string]$Output='D:\srcuf\_Build\OfflinePlayerBotPrerequisites-20261021-01',
 [string]$ScriptDom='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\Microsoft\SQLCommon\Microsoft.SqlServer.TransactSql.ScriptDom.dll'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskSql=[IO.File]::ReadAllText((Join-Path $taskRoot 'Database\OfflinePlayer\Create-BotTime-Prerequisites-RanUser.sql'))
$taskAudit=[IO.File]::ReadAllText((Join-Path $taskRoot 'Database\OfflinePlayer\Audit-BotTime-Prerequisites-ReadOnly.sql'))
$taskDb=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Network\s_COdbcBotTime.cpp'))
$taskDebit=[IO.File]::ReadAllText((Join-Path $taskRoot 'Database\OfflinePlayer\Migration-P2-BotDebit.sql'))
$script:taskChecks=0
function Assert-Task([bool]$Value,[string]$Message){$script:taskChecks++;if(-not $Value){throw $Message}}
function Get-TaskCanonical([string]$Path){
 $taskBody=[IO.File]::ReadAllText($Path)
 $taskBody=$taskBody.Substring($taskBody.IndexOf('ALTER PROCEDURE '))
 return (($taskBody -replace '\r?\nGO\s*$','') -replace '^ALTER PROCEDURE ','CREATE PROCEDURE ').Trim().Replace("`r`n","`n")
}
Add-Type -Path $ScriptDom
$taskParser=New-Object Microsoft.SqlServer.TransactSql.ScriptDom.TSql100Parser($true)
New-Item -ItemType Directory -Force -Path $Output | Out-Null
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try{
 $taskBodies=@([regex]::Matches($taskSql,"EXEC\(N'((?:[^']|'')*)'\);") | ForEach-Object {$_.Groups[1].Value.Replace("''","'")})
 Assert-Task ($taskBodies.Count -eq 2) 'Exactly the two canonical procedures are created'
 Assert-Task ($taskBodies[0].Trim().Replace("`r`n","`n") -ceq (Get-TaskCanonical (Join-Path $taskRoot 'SQL\BotAccountTime.sql'))) 'Normal-time behavior must equal existing canonical SQL body'
 Assert-Task ($taskBodies[1].Trim().Replace("`r`n","`n") -ceq (Get-TaskCanonical (Join-Path $taskRoot 'SQL\BotPremiumTime.sql'))) 'Premium-time behavior must equal existing canonical SQL body'
 Assert-Task ($taskDb.Contains('m_pUserDB->ExecuteSpInt(szSQL)') -and -not $taskDb.Contains('m_pGameDB')) 'Current runtime must use the UserDB procedure store'
 Assert-Task ($taskDb.Contains('nMode-3') -and $taskDb.Contains('nResult > 0 ? nResult - 1 : -1')) 'Preserve Premium mode mapping and encoded remaining+1 decoding'
 Assert-Task ($taskDebit.Contains('FROM dbo.BotAccountTime WITH(UPDLOCK,HOLDLOCK)')) 'Offline debit must share the same canonical table'
 $taskReleasedDebit=[IO.File]::ReadAllText((Join-Path $taskRoot '_Package\OfflinePlayer-P2-20261020-01\Export\SQL\RanUser\03-Migration-P2-BotDebit.sql'))
 Assert-Task ($taskReleasedDebit.Replace("`r`n","`n") -ceq $taskDebit.Replace("`r`n","`n")) 'Packaged reference 03 must equal the actual tested offline-debit source'
 $taskOuter=[regex]::Replace($taskSql,"EXEC\(N'((?:[^']|'')*)'\);",'')
 $taskOuter=[regex]::Replace($taskOuter,'(?s)/\*.*?\*/','')
 Assert-Task (-not ($taskOuter -match '(?i)\b(INSERT|UPDATE|DELETE|MERGE|TRUNCATE|ALTER|DROP|EXEC|EXECUTE)\b')) 'Install only creates empty schema; no seeds, existing-data rewrites or installed procedure calls'
 Assert-Task (-not ($taskSql -match '(?im)^\s*GO\s*$|\bALTER\s+PROCEDURE\b|\bDROP\s+(TABLE|PROCEDURE)\b')) 'Single guarded batch never overwrites existing objects'
 $taskCreateAt=$taskSql.IndexOf('CREATE TABLE dbo.BotAccountTime')
 foreach($taskRequired in @('USE [RanUser];','IF @@TRANCOUNT<>0',"IF DB_NAME()<>N'RanUser'",'IS_SRVROLEMEMBER',
  'state<>0 OR ISNULL(HAS_DBACCESS(name),0)<>1','BLOCKED_BOT_TIME_OBJECTS_ALREADY_PRESENT_REVIEW_REQUIRED',
  'BEGIN TRY','BEGIN TRANSACTION;')){
  Assert-Task ($taskSql.IndexOf($taskRequired) -ge 0 -and $taskSql.IndexOf($taskRequired) -lt $taskCreateAt) "Guard before creation: $taskRequired"
 }
 foreach($taskName in @('BotAccountTime','sp_BotAccountTime','BotPremiumTime','sp_BotPremiumTime')){
  Assert-Task ($taskSql.IndexOf("OBJECT_ID(QUOTENAME(D.name)+N'.dbo.$taskName') IS NOT NULL") -lt $taskCreateAt -and
   $taskSql.Contains("OBJECT_ID(QUOTENAME(D.name)+N'.dbo.$taskName') IS NOT NULL")) "Reject existing cross-database object: $taskName"
 }
 foreach($taskRequired in @('UserNum int NOT NULL CONSTRAINT PK_BotAccountTime PRIMARY KEY',
  'UserNum int NOT NULL CONSTRAINT PK_BotPremiumTime PRIMARY KEY','DayKey int NOT NULL',
  'FreeUsedSeconds int NOT NULL DEFAULT(0)','PaidSeconds int NOT NULL DEFAULT(0)',
  'UpdatedAt datetime NOT NULL DEFAULT(GETDATE())','ExpiresAtUTC datetime NOT NULL',
  'UpdatedAtUTC datetime NOT NULL DEFAULT(GETUTCDATE())','CHECK(FreeUsedSeconds>=0)','CHECK(PaidSeconds>=0)',
  'COMMIT TRANSACTION;','IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;',
  'CREATED_EMPTY_CANONICAL_BOT_TIME_PREREQUISITES_RUN_03_NEXT')){
  Assert-Task ($taskSql.Contains($taskRequired)) "Schema/atomicity contract: $taskRequired"
 }
 $taskAuditTokens=[regex]::Replace($taskAudit,'(?s)/\*.*?\*/','')
 Assert-Task (-not ($taskAuditTokens -match '(?i)\b(INSERT|UPDATE|DELETE|EXEC|EXECUTE|CREATE|ALTER|DROP|MERGE|TRUNCATE)\b')) 'Audit must remain metadata-only'
 $taskDebitBodies=@([regex]::Matches($taskDebit,"EXEC\(N'((?:[^']|'')*)'\);") | ForEach-Object {$_.Groups[1].Value.Replace("''","'")})
 Assert-Task ($taskDebitBodies.Count -eq 1) 'Parse actual offline-debit dynamic procedure too'
 $taskBatches=@($taskSql,$taskAudit,("USE [RanUser];`n"+$taskDebit))+$taskBodies+$taskDebitBodies
 Assert-Task ($taskBatches.Count -eq 6) 'Parse bootstrap, metadata audit, RanUser-prefixed debit and three dynamic procedure bodies'
 foreach($taskBatch in $taskBatches){
  $taskErrors=$null
  $taskAst=$taskParser.Parse((New-Object IO.StringReader($taskBatch)),[ref]$taskErrors)
  if($taskErrors.Count){$taskErrors | Select-Object Line,Column,Message}
  Assert-Task ($taskErrors.Count -eq 0 -and $null -ne $taskAst) 'Actual SQL2008 batch/dynamic body syntax must parse'
 }
 "Bot-time prerequisite PASS: $script:taskChecks source/schema/compatibility/syntax checks; $($taskBatches.Count) SQL2008 batches parsed."
 'NO live database, stored-procedure execution, balance changes or game/login tests performed. Production EXEs unchanged.'
}finally{Stop-Transcript | Out-Null}

[CmdletBinding()]
param(
    [string]$Root=(Split-Path -Parent $PSScriptRoot),
    [string]$Mirror='D:/srcuf64bit'
)
$ErrorActionPreference='Stop'
$script:Checks=0
function Check([bool]$Condition,[string]$Message) {
    if (!$Condition) { throw ('FAIL: '+$Message) }
    $script:Checks++
}
function Read([string]$Relative) {
    return [IO.File]::ReadAllText((Join-Path $Root $Relative))
}
function Between([string]$Text,[string]$First,[string]$Next) {
    $start=$Text.IndexOf($First,[StringComparison]::Ordinal)
    $end=$Text.IndexOf($Next,$start+$First.Length,[StringComparison]::Ordinal)
    Check ($start -ge 0 -and $end -gt $start) ('source section '+$First)
    return $Text.Substring($start,$end-$start)
}
$header=Read 'Lib_Network/s_COdbcManager.h'
$cpp=Read 'Lib_Network/s_COdbcGameChaCreate.cpp'
$migration=Read 'Database/RanLife/Migration-M510-DesiredState.sql'
$audit=Read 'Database/RanLife/Audit-M510-DesiredState-ReadOnly.sql'
$desired=Between $cpp 'static bool RanLifeDesiredModeValid(' 'int COdbcManager::ReserveRanLifeIdentity('
$decoder=Between $desired 'static bool RanLifeReadDesiredRow(' 'int COdbcManager::GetRanLifeDesiredState('
$get=Between $desired 'int COdbcManager::GetRanLifeDesiredState(' 'int COdbcManager::ListRanLifeDesiredStates('
$read=Between $desired 'int COdbcManager::ListRanLifeDesiredStates(' 'bool COdbcManager::SetRanLifeDesiredRange('
$write=Between $desired 'bool COdbcManager::SetRanLifeDesiredRange(' 'bool COdbcManager::SetRanLifeDesiredHunt('
$hunt=Between $desired 'bool COdbcManager::SetRanLifeDesiredHunt(' 'bool COdbcManager::StopRanLifeDesiredStates('
$stop=$desired.Substring($desired.IndexOf('bool COdbcManager::StopRanLifeDesiredStates('))

foreach($api in @('IsRanLifeDesiredAvailable','GetRanLifeDesiredState','ListRanLifeDesiredStates','SetRanLifeDesiredRange','SetRanLifeDesiredHunt','StopRanLifeDesiredStates')) {
    Check ($header.Contains($api+'(')) ('public '+$api)
    Check ($desired.Contains('COdbcManager::'+$api+'(')) ('implemented '+$api)
}
foreach($field in @('dwUserNum','dwCharNum','dwMode','dwMapID','dwRadius','dwFieldServerID','dwChannel','bActive','llRevision')) {
    Check ($header.Contains($field)) ('desired record '+$field)
}
Check ($desired.Contains('fieldID >= FIELDSERVER_MAX')) 'native Field limit'
Check ($desired.Contains('channel >= MAX_CHANNEL_NUMBER')) 'native channel limit'
Check ($desired.Contains('first >= 20050 && last <= 20499')) 'hunt reserved identities'
Check ($desired.Contains('first >= 20000 && last <= 20024')) 'shop reserved identities'
Check ($desired.Contains('first >= 20025 && last <= 20049')) 'AFK reserved identities'
Check ($desired.Contains('radius >= 50 && radius <= 300')) 'hunt radius guard'
Check ($desired.Contains('mapID != 22 || radius != 0')) 'town map/radius guard'
Check ($desired.Contains('(mapID & 65535U) == 65535U')) 'invalid map sentinel rejected'
Check ($read.Contains('WITH(READCOMMITTEDLOCK)')) 'committed desired read'
Check (!$read.Contains('WITH(NOLOCK)')) 'no dirty desired read'
Check ($read.Contains('AND LifecycleState IN(1,2,3)')) 'bound and retired lifecycle read'
Check ($get.Contains('AND LifecycleState IN(1,2,3)')) 'fresh fence retains retired identity visibility'
Check ($get.Contains('CASE WHEN Enabled=1 AND LifecycleState IN(1,2) THEN 1 ELSE 0 END')) 'fresh retired identity effectively inactive'
Check ($read.Contains('CASE WHEN Enabled=1 AND LifecycleState IN(1,2) THEN 1 ELSE 0 END')) 'snapshot retired identity effectively inactive'
Check (!$read.Contains('WHERE Enabled=1')) 'disabled identities remain visible'
Check ($decoder.Contains('(value[8] && value[9])')) 'effective active requires registry enabled'
Check ($read.Contains('if (!activeOnly || desired.bActive)')) 'activeOnly computed filter'
Check ($read.Contains('rows.swap(snapshot)')) 'publish complete validated snapshot'
Check ($read.IndexOf('if (!valid) return DB_ERROR;') -lt $read.IndexOf('rows.swap(snapshot)')) 'invalid snapshot never published'
Check ($decoder.Contains('SQL_C_SBIGINT')) '64-bit revision read'
Check ($decoder.Contains('value[1] != value[0]')) 'identity binding checked'
Check ($decoder.Contains('desired.llRevision < 0')) 'negative revision rejected'
Check ($read.Contains('RanLifeReadDesiredRow(connection->hStmt,desired)')) 'list uses common decoder'
Check ($get.Contains('RanLifeReadDesiredRow(connection->hStmt,fresh)')) 'PK fence uses common decoder'
Check ($get.Contains('WITH(READCOMMITTEDLOCK) WHERE UserNum=%u')) 'fresh committed PK read'
Check ($get.Contains('if (!valid) return DB_ERROR;')) 'missing row fails closed, not inactive'
Check ($get.Contains('fresh.dwUserNum == user')) 'PK fence validates requested identity'

foreach($mutation in @($write,$stop)) {
    Check ($mutation.Contains('SET XACT_ABORT ON')) 'mutation aborts transaction errors'
    Check ($mutation.Contains('BEGIN TRY BEGIN TRAN')) 'mutation transaction begins'
    Check ($mutation.Contains('UPDLOCK,HOLDLOCK')) 'serialize desired range'
    Check ($mutation.Contains('COMMIT; SELECT 1;')) 'acknowledge only committed mutation'
    Check ($mutation.Contains('IF @@TRANCOUNT>0 ROLLBACK')) 'rollback failure path'
    Check ($mutation.Contains('DesiredRevision=DesiredRevision+1')) 'monotonic revision on intent change'
    Check ($mutation.Contains('DesiredUpdatedAt=GETDATE()')) 'intent timestamp'
    Check (!$mutation.Contains('LeaseToken=')) 'mutation never clears runtime lease'
    Check (!$mutation.Contains('LifecycleState=')) 'mutation never overwrites lifecycle'
    Check (!$mutation.Contains('dbo.ChaInfo')) 'mutation never rewrites character'
    Check (!$mutation.Contains('dbo.UserInven')) 'mutation never rewrites inventory'
}
Check ($write.Contains('IF @Rows<>%u')) 'whole requested range required'
Check ($write.Contains('ChaNum=UserNum AND Enabled=1 AND LifecycleState IN(1,2)')) 'write verifies eligible identity binding'
Check ($write.Contains('DesiredActive=0 OR (DesiredMode=%u')) 'do not steal active assignments'
foreach($field in @('DesiredMapMain=%u','DesiredMapSub=%u','DesiredRadius=%u','DesiredFieldServerID=%u','DesiredChannel=%u')) {
    Check ($write.Contains($field)) ('active assignment compares '+$field)
}
Check ($stop.Contains('mode > 3')) 'stop mode validates zero wildcard'
Check ($stop.Contains('fieldID != wildcard')) 'stop Field wildcard'
Check ($stop.Contains('channel != wildcard')) 'stop channel wildcard'
Check ($stop.Contains('mapID != wildcard')) 'stop map wildcard'
Check ($stop.Contains('(%u=0 OR DesiredMode=%u)')) 'stop all role wildcard'
Check ($stop.Contains('DesiredActive=0,')) 'stop durable inactive'
Check (!$stop.Contains('Enabled=1')) 'stop includes disabled registry rows'
Check (!$stop.Contains('LifecycleState IN')) 'stop includes unloaded and retired lifecycle'
Check (!$stop.Contains('@@ROWCOUNT<>')) 'zero matching stop is idempotent success'
Check ($stop.Contains('DesiredRevision=9223372036854775807')) 'stop revision overflow guard'
Check ($write.Contains('DesiredRevision<9223372036854775807')) 'start revision overflow guard'
foreach($required in @('BEGIN TRY BEGIN TRAN','UPDLOCK,HOLDLOCK','DECLARE @Chosen TABLE',
    'INNER JOIN dbo.ChaInfo AS C','C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum',
    'R.UserNum BETWEEN 20050 AND 20499','R.DesiredActive=0','C.ChaDeleted=0',
    '(R.LeaseToken IS NULL OR R.LeaseUntil<GETDATE())','C.ChaLevel>1 OR C.ChaSchool=%d',
    'RanLife::SchoolMapSchool(mapID)','IF @@ROWCOUNT<>%u',
    'INNER JOIN @Chosen AS S ON S.UserNum=R.UserNum','DesiredRevision=DesiredRevision+1',
    'COMMIT; SELECT 1;','IF @@TRANCOUNT>0 ROLLBACK')) {
    Check ($hunt.Contains($required)) ('school-aware sparse assignment '+$required)
}
Check ($hunt.Contains('Stop the existing hunt group before assigning it again.')) 'no silently expanded active cohort'
Check (!$hunt.Contains('SET ChaSchool')) 'selector never changes a character school'
Check (!$hunt.Contains('LeaseToken=')) 'selector never steals a runtime lease'
Check (!$hunt.Contains('UPDATE dbo.ChaInfo')) 'selector only reads character profiles'

foreach($column in @('DesiredMode','DesiredActive','DesiredFieldServerID','DesiredChannel','DesiredMapMain','DesiredMapSub','DesiredRadius','DesiredRevision','DesiredUpdatedAt')) {
    Check ($migration.Contains($column)) ('migration adds '+$column)
    Check ($audit.Contains($column)) ('audit observes '+$column)
}
Check ($migration.Contains('@Existing NOT IN (0,9)')) 'partial migration fails closed'
Check ($migration.Contains('system_type_id=127')) 'migration verifies bigint revision'
Check ($migration.Contains('LeaseToken IS NOT NULL AND LeaseUntil>=GETDATE()')) 'migration blocks active leases'
Check ($migration.Contains('WITH(UPDLOCK,HOLDLOCK)')) 'migration serializes lease guard'
Check ($migration.Contains('DesiredActive bit NOT NULL CONSTRAINT DF_RanLifeAI_DesiredActive DEFAULT(0)')) 'migration never auto-enables existing identities'
Check ($migration.Contains("EXEC(N'ALTER TABLE dbo.RanLifeAI ADD")) 'new columns added using separate compilation batch'
Check ($migration.Contains("EXEC(N'ALTER TABLE dbo.RanLifeAI WITH CHECK ADD CONSTRAINT")) 'new column checks use separate compilation batch'
Check ($migration.Contains('ChaNum IS NOT NULL AND ChaNum=UserNum')) 'SQL three-valued null identity guard'
Check (!$migration.Contains('UPDATE dbo.')) 'migration does not import or overwrite assignments'
Check (!$migration.Contains('IDENTITY_INSERT')) 'migration does not modify identity allocation'
Check ($migration.Contains('IF @@TRANCOUNT>0 ROLLBACK')) 'migration rolls back errors'
Check ($audit.Contains('FAIL_DESIRED_SCHEMA_MISSING_OR_TYPES')) 'audit checks complete schema'
Check ($audit.Contains('InvalidDesiredRows')) 'audit reports invalid configurations'
Check ($audit.Contains('EffectiveActive')) 'audit separates configured and effective counts'
Check (!$audit.Contains('WITH(NOLOCK)')) 'audit no dirty-read hint'
Check ($audit -notmatch '(?im)^\s*(UPDATE|DELETE|INSERT|ALTER|DROP|TRUNCATE)\s') 'audit is nonmutating'
Check (($migration+$audit) -notmatch '(?i)\b(THROW|MERGE|CREATE OR ALTER)\b') 'SQL Server 2008 compatible constructs'

if(Test-Path -LiteralPath $Mirror) {
    $mirrorHeader=[IO.File]::ReadAllText((Join-Path $Mirror 'Lib_Network/s_COdbcManager.h'))
    $mirrorCpp=[IO.File]::ReadAllText((Join-Path $Mirror 'Lib_Network/s_COdbcGameChaCreate.cpp'))
    Check ($header -ceq $mirrorHeader) 'manager header mirrored exactly'
    $mirrorDesired=Between $mirrorCpp 'static bool RanLifeDesiredModeValid(' 'int COdbcManager::ReserveRanLifeIdentity('
    Check ($desired -ceq $mirrorDesired) 'new desired SQL implementation mirrored exactly'
    # This architecture fix predates M5.10 and must remain independently preserved.
    Check ($mirrorCpp.Contains('SQLINTEGER nChaNewNum=0; SQLLEN cbChaNewNum=SQL_NTS;')) 'preserve x64 existing indicator type'
    Check ($cpp.Contains('SQLINTEGER nChaNewNum=0, cbChaNewNum=SQL_NTS;')) 'preserve original existing indicator type'
}
Write-Output ('PASS: '+$script:Checks+' desired SQL source checks; no database connection or mutation executed.')

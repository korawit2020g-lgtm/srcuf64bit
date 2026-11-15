param(
    [string]$Package = 'D:\srcuf\_Package\ชีวิตของแรน\M5.2-Identity20000-25691018-200429'
)

$ErrorActionPreference = 'Stop'
$checks = 0

function Read-Sql([string]$name) {
    Get-Content -Raw -LiteralPath (Join-Path $Package "Database\$name")
}
function Require([string]$body, [string]$needle, [string]$label) {
    if (-not $body.Contains($needle)) { throw "FAIL: $label" }
    $script:checks++
}
function Reject([string]$body, [string]$needle, [string]$label) {
    if ($body.Contains($needle)) { throw "FAIL: $label" }
    $script:checks++
}

$audit = Read-Sql 'Audit-RanLife-Identity20000-ReadOnly.sql'
$migration = Read-Sql 'Migrate-RanLife-Identity20000.sql'
$verify = Read-Sql 'Verify-RanLife-Identity20000-ReadOnly.sql'

Require $audit 'READY_RESERVED_RANGE_EMPTY' 'audit success marker'
Require $audit 'BETWEEN @First AND @Last' 'audit checks reserved range'
Reject $audit 'INSERT ' 'audit is read-only: insert'
Reject $audit 'UPDATE ' 'audit is read-only: update'
Reject $audit 'DELETE ' 'audit is read-only: delete'
Reject $audit 'DBCC CHECKIDENT' 'audit is read-only: reseed'

Require $migration 'IDENTITY(20000,1)' 'registry identity seed'
Require $migration 'CHECK (UserNum BETWEEN 20000 AND 20499)' 'registry range constraint'
Require $migration "DBCC CHECKIDENT (N'dbo.ChaInfo', RESEED, 19999)" 'character identity staging'
Require $migration 'RanLifeAI_M52_Backup_20261018' 'registry backup'
Require $migration 'RanLifeChaInfo_M52_Backup_20261018' 'character backup'
Require $migration 'RanLifeUserInven_M52_Backup_20261018' 'inventory backup'
Require $migration 'LeaseToken IS NOT NULL' 'live lease guard'
Require $migration 'RanUser.dbo.UserInfo' 'real account collision guard'
Require $migration 'Prepared only.  Codex did not execute this script.' 'not-executed declaration'

Require $verify 'UserNum = ChaNum' 'identity equality verification'
Require $verify 'PASS_IDENTITY_20000_TO_20499' 'verification pass marker'
Require $verify '<> 500' 'full block population requirement'
Reject $verify 'INSERT ' 'verify is read-only: insert'
Reject $verify 'UPDATE ' 'verify is read-only: update'
Reject $verify 'DELETE ' 'verify is read-only: delete'
Reject $verify 'DBCC CHECKIDENT' 'verify is read-only: reseed'

Write-Host "RanLife M5.2 database package checks: PASS ($checks checks)"

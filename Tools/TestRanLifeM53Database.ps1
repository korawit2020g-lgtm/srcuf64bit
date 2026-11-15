$ErrorActionPreference = 'Stop'
$package = 'D:\srcuf\_Package\ชีวิตของแรน\M5.3-ExactNames500-25691018-210707\Database'
$checks = 0

function Require([string]$Text, [string]$Pattern, [string]$Label) {
    $script:checks++
    if ($Text -notmatch $Pattern) { throw "Missing $Label" }
}

$continue = [IO.File]::ReadAllText((Join-Path $package 'Continue-Existing348-To-Names500.sql'))
$verify = [IO.File]::ReadAllText((Join-Path $package 'Verify-M53-Exact500-ReadOnly.sql'))
$audit = [IO.File]::ReadAllText((Join-Path $package 'Audit-M53-Existing348-ReadOnly.sql'))

Require $continue 'COUNT\(\*\) FROM dbo\.RanLifeAI\) <> 348' 'exact 348-row precondition'
Require $continue '@ExistingLast int = 20347' 'existing last identity'
Require $continue 'IDENT_CURRENT\(N''dbo\.ChaInfo''\)\) <> @ExistingLast' 'ChaInfo identity guard'
Require $continue 'RanLifeAI_M53_Backup_20261018' 'registry backup'
Require $continue 'RanLifeChaInfo_M53_Backup_20261018' 'character backup'
Require $continue 'EXEC dbo\.RenameCharacter' 'normal rename procedure'
Require $continue 'READY_TO_CREATE_REMAINING_152' 'continuation result marker'
Require $continue 'At least one supplied name belongs to another active character' 'name collision guard'
Require $continue 'cannot round-trip through the database ANSI code page' 'ANSI round-trip guard'
Require $verify 'PASS_M53_EXACT_500_NAMES' 'final pass marker'
Require $verify 'FAIL_REGISTRY_COUNT' 'registry count failure'
Require $verify 'FAIL_IDENTITY_OR_EXACT_NAME' 'exact mapping failure'
Require $audit 'READY_M53_CONTINUE_348_TO_500' 'read-only audit pass marker'
Require $audit 'BLOCKED_NAME_COLLISION' 'read-only name collision result'

foreach ($item in @($continue, $verify, $audit)) {
    $checks++
    $rows = [regex]::Matches($item, '(?m)^\s*\(20[0-4][0-9]{2}, CONVERT\(nvarchar\(33\), 0x[0-9A-F]+\)\)')
    if ($rows.Count -ne 500) { throw "Expected 500 embedded name rows; found $($rows.Count)" }
}

$checks++
if ($continue -match '(?i)DBCC\s+CHECKIDENT|DROP\s+TABLE\s+dbo\.RanLifeAI|DELETE\s+FROM\s+dbo\.ChaInfo') {
    throw 'Continuation script contains forbidden identity reset/drop/character delete'
}

Write-Output "RanLife M5.3 database checks: PASS ($checks checks)"

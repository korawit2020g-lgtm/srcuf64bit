$ErrorActionPreference = 'Stop'
$checks = 0

function Read-Source([string]$root, [string]$relative) {
    Get-Content -Raw -LiteralPath (Join-Path $root $relative)
}

function Require([string]$body, [string]$needle, [string]$label) {
    if (-not $body.Contains($needle)) { throw "FAIL: $label" }
    $script:checks++
}

function Reject([string]$body, [string]$needle, [string]$label) {
    if ($body.Contains($needle)) { throw "FAIL: $label" }
    $script:checks++
}

$roots = @('D:\srcuf', 'D:\srcuf64bit')
$files = @(
    'Lib_Client\G-Logic\GLServerAIConfig.h',
    'Lib_Client\G-Logic\GLChar.cpp',
    'Lib_Client\G-Logic\GLGaeaServer.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifeField.cpp',
    'Lib_Network\s_COdbcManager.h',
    'Lib_Network\s_COdbcGameChaCreate.cpp'
)

foreach ($root in $roots) {
    $config = Read-Source $root $files[0]
    $field = Read-Source $root $files[2]
    $odbc = Read-Source $root $files[5]

    Require $config '#define RANLIFE_VIRTUAL_USER_BASE 20000UL' "$root base is 20000"
    Require $config '#define RANLIFE_VIRTUAL_USER_LIMIT (RANLIFE_VIRTUAL_USER_BASE + SERVER_AI_MAX_COUNT - 1)' "$root limit is 20499"
    Require $config 'IsRanLifeReservedIdentity' "$root central identity predicate"
    Require $odbc 'CreateCharacterWithExpectedIdentity( &sAI, dwUserNum )' "$root AI requires ChaNum equals UserNum"
    Require $odbc "IDENT_CURRENT(N'dbo.ChaInfo')" "$root guarded ChaInfo sequence check"
    Require $odbc 'WITH(TABLOCKX,HOLDLOCK)' "$root creation serialization"
    Require $odbc 'ChaNum is reserved for Ran Life population provisioning.' "$root ordinary character reservation guard"
    Require $odbc 'dwChaNum != dwUserNum' "$root registry binding rejects mismatched identity"
    Require $odbc 'nCharNum != nUserNum' "$root registry loading rejects mismatched identity"
    Require $field 'pCharData->m_dwCharID != pCharData->GetUserID()' "$root Field rejects mismatched identity"
    Reject $odbc '1500000000' "$root old identity base removed from persistence"
    Reject $odbc '1999999999' "$root old identity limit removed from persistence"
}

foreach ($relative in $files) {
    $x86 = Join-Path $roots[0] $relative
    $x64 = Join-Path $roots[1] $relative
    if ($relative -eq 'Lib_Network\s_COdbcGameChaCreate.cpp') {
        $left = (Get-Content -Raw -LiteralPath $x86) -replace 'SQLINTEGER nChaNewNum=0, cbChaNewNum=SQL_NTS;', 'SQLINTEGER nChaNewNum=0; SQLLEN cbChaNewNum=SQL_NTS;'
        $right = Get-Content -Raw -LiteralPath $x64
        if ($left -cne $right) { throw "FAIL: normalized x86/x64 mirror differs: $relative" }
    }
    elseif ((Get-FileHash -LiteralPath $x86).Hash -ne (Get-FileHash -LiteralPath $x64).Hash) {
        throw "FAIL: x86/x64 mirror differs: $relative"
    }
    $checks++
}

Write-Host "RanLife M5.2 identity source checks: PASS ($checks checks)"

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$checks = 0

function Body([string]$path) {
    return Get-Content -LiteralPath (Join-Path $root $path) -Raw
}
function Has([string]$path,[string]$text,[string]$name) {
    if (-not (Body $path).Contains($text)) { throw "FAIL: $name" }
    $script:checks++
}
function Lacks([string]$path,[string]$text,[string]$name) {
    if ((Body $path).Contains($text)) { throw "FAIL: $name" }
    $script:checks++
}

$core = 'Lib_Client\G-Logic\RanLife\RanLife.h'
$hunt = 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'
$population = 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'
$maintenance = 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'
$field = 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp'
$agent = 'Lib_Network\s_CAgentServerMsg.cpp'
$create = 'Lib_Network\s_COdbcGameChaCreate.cpp'

Has $core 'AutoProfileScale' 'stable automatic height function'
Has $core '0.88f + float(bucket) * 0.02f' 'height range buckets'
Has $create 'ordinal % GLSCHOOL_NUM' 'three-school distribution'
Has $create 'CharIndexToGender(charIndex)' 'class-linked gender distribution'
Has $create 'RanLife::AutoProfileScale(ordinal)' 'new automatic profile height'
Has $field 'identity.dwTemplateCharNum == 0' 'existing automatic profile selector'
Has $field 'RanLife::AutoProfileScale(dwUserNum - RANLIFE_VIRTUAL_USER_BASE)' 'existing automatic profile height refresh'
Has $field 'school=%u class=%u sex=%u scale=%.2f profile=%s' 'profile load diagnostics'
Has $hunt 'const char* GLChar::GetRanLifeHuntBlockReason' 'hunt admission diagnostics'
Lacks $hunt 'market.IsOpen() || ISLONGRANGE_ARMS()' 'no legacy ranged-weapon ban'
Has $hunt 'if (actor->ISLONGRANGE_ARMS()) range += actor->GETSUM_TARRANGE();' 'authoritative ranged distance'
Has $population 'NotifyRanLifeFieldReady(*this, actor);' 'all loaded actors report ready'
Has $population 'loaded == dwTargetCount' 'population success follows completed load'
Has $population 'integrated-standby' 'aggregated standby reasons'
Has $maintenance '!field.IsRanLifeHuntRegistered(actor.m_dwCharID)' 'deferred unregistered retry'
Has $maintenance 'field.GetRanLifeIntegratedRadius()' 'retry preserves requested radius'
Has $agent '!feedback->bSuccess && feedback->dwLoaded == 0' 'rollback only on zero Field load'
Has $agent 'Partial Field load retained; no population rollback' 'partial load operator feedback'

$pairs = @(
    $core,
    'Lib_Client\G-Logic\GLChar.h',
    'Lib_Client\G-Logic\GLGaeaServer.h',
    'Lib_Client\G-Logic\GLGaeaServer.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifeHunt.h',
    $hunt,$population,$maintenance,$field,$agent,
    'Lib_Network\s_CFieldServerMsg.cpp'
)
foreach ($relative in $pairs) {
    $a = Join-Path 'D:\srcuf' $relative
    $b = Join-Path 'D:\srcuf64bit' $relative
    if ((Get-FileHash -LiteralPath $a).Hash -ne (Get-FileHash -LiteralPath $b).Hash) {
        throw "FAIL: source mirror differs: $relative"
    }
    $checks++
}

# The ODBC source deliberately has one legacy x86/x64 SQL indicator type
# difference; validate the M5.1 snippets in both trees instead of byte equality.
foreach ($tree in @('D:\srcuf','D:\srcuf64bit')) {
    $body = Get-Content -LiteralPath (Join-Path $tree $create) -Raw
    if (-not $body.Contains('#include "../Lib_Client/G-Logic/RanLife/RanLife.h"') -or
        -not $body.Contains('RanLife::AutoProfileScale(ordinal)')) {
        throw "FAIL: ODBC automatic height missing in $tree"
    }
    $checks += 2
}

Write-Host "Ran Life M5.1 population/profile source checks: PASS ($checks checks)"

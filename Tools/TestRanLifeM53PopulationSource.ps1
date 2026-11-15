$ErrorActionPreference = 'Stop'
$roots = @('D:\srcuf', 'D:\srcuf64bit')
$checks = 0

function Require([string]$Text, [string]$Pattern, [string]$Label) {
    $script:checks++
    if ($Text -notmatch $Pattern) { throw "Missing $Label" }
}

foreach ($root in $roots) {
    $names = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeNames.h'))
    $field = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp'))
    $population = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'))
    $server = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLGaeaServer.h'))

    Require $names 'Count\(\) \{ return 500; \}' "$root exact 500-name catalog"
    Require $names 'ordinal >= Count\(\)' "$root bounded exact-name generation"
    Require $names 'memcpy\(output, name, length \+ 1\)' "$root exact name copy"
    Require $server 'BOOL bLoadAfterProvision=TRUE' "$root compatible optional load flag"
    Require $population 'ProvisionRanLifePersistentAI\(dwTemplateChaNum, name, userNum, charNum, FALSE\)' "$root population stores without loading"
    Require $field 'if \(!bLoadAfterProvision\) return TRUE;' "$root database-only population path"
}

$mirror = @(
    'Lib_Client\G-Logic\RanLife\RanLifeNames.h',
    'Lib_Client\G-Logic\RanLife\RanLifeField.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp',
    'Lib_Client\G-Logic\GLGaeaServer.h'
)
foreach ($relative in $mirror) {
    $checks++
    $left = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $roots[0] $relative)).Hash
    $right = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $roots[1] $relative)).Hash
    if ($left -ne $right) { throw "Source mirror differs: $relative" }
}

Write-Output "RanLife M5.3 population source checks: PASS ($checks checks)"

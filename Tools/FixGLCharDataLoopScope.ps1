Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$path = Join-Path $PSScriptRoot '..\Lib_Client\G-Logic\GLCharDataLoad.cpp'
$encoding = [Text.Encoding]::GetEncoding(28591)
$bytes = [IO.File]::ReadAllBytes($path)
$text = $encoding.GetString($bytes)
$pattern = '(?m)^(?<indent>[ \t]*)for \( i=0; i<SLOT_WEAR_SIMPLE2; \+\+i \)\r?$'
$regex = New-Object Text.RegularExpressions.Regex($pattern)
$matches = $regex.Matches($text)
if ($matches.Count -ne 1) {
    throw "Expected exactly one legacy loop-scope match in $path but found $($matches.Count)."
}
$updated = $regex.Replace($text, '${indent}for ( DWORD i=0; i<SLOT_WEAR_SIMPLE2; ++i )', 1)
[IO.File]::WriteAllBytes($path, $encoding.GetBytes($updated))

Write-Host 'Declared the second loop index inside its own scope for modern MSVC.'

$ErrorActionPreference = 'Stop'
$ranLifeRoot = Split-Path -Parent $PSScriptRoot
$ranLifeNames = @([IO.File]::ReadAllLines((Join-Path $ranLifeRoot 'Document\RanLife\AI-NAMES.txt'), [Text.Encoding]::UTF8))
$ranLifeThai = [Text.Encoding]::GetEncoding(874, [Text.EncoderFallback]::ExceptionFallback, [Text.DecoderFallback]::ExceptionFallback)
$ranLifeHeader = [IO.File]::ReadAllText((Join-Path $ranLifeRoot 'Lib_Client\G-Logic\RanLife\RanLifeNames.h'))
$ranLifeRows = @([regex]::Matches($ranLifeHeader, '(?m)^\s*"((?:\\[0-7]{3})+)",\s*$'))
if ($ranLifeNames.Count -ne 500 -or $ranLifeRows.Count -ne $ranLifeNames.Count) { throw 'Catalog/reference count mismatch' }
$ranLifeMaxBytes = 0
for ($index = 0; $index -lt $ranLifeNames.Count; ++$index) {
    $expected = $ranLifeThai.GetBytes($ranLifeNames[$index])
    $actual = [byte[]]@([regex]::Matches($ranLifeRows[$index].Groups[1].Value, '\\([0-7]{3})') |
        ForEach-Object { [Convert]::ToByte($_.Groups[1].Value, 8) })
    if ([Convert]::ToBase64String($expected) -cne [Convert]::ToBase64String($actual) -or
        $ranLifeThai.GetString($actual) -cne $ranLifeNames[$index]) { throw "Name byte mismatch at index $index" }
    if ($expected.Length -lt 1 -or $expected.Length -gt 32) { throw "Name byte limit at index $index" }
    $ranLifeMaxBytes = [Math]::Max($ranLifeMaxBytes, $expected.Length)
}
if (@($ranLifeNames | Group-Object { $_.ToUpperInvariant() } | Where-Object Count -gt 1).Count) { throw 'Duplicate name' }
$ranLifeNetHeader = [IO.File]::ReadAllText((Join-Path $ranLifeRoot 'Lib_Network\s_NetGlobal.h'), [Text.Encoding]::GetEncoding(28591))
if ($ranLifeNetHeader -notmatch '#define\s+CHR_ID_LENGTH\s+33\b') { throw 'Character name capacity changed: review pool bound' }
if ((Get-FileHash -LiteralPath (Join-Path $ranLifeRoot 'Lib_Client\G-Logic\RanLife\RanLifeNames.h')).Hash -ne
    (Get-FileHash -LiteralPath 'D:\srcuf64bit\Lib_Client\G-Logic\RanLife\RanLifeNames.h').Hash) { throw 'Build catalog differs' }
Write-Output "PASS: 500 exact user names; CP874 round-trip; no duplicates; longest=$ranLifeMaxBytes bytes; source/build catalog identical."

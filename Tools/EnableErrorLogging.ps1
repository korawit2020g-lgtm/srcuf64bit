param(
    [string]$Workspace = 'D:\srcuf',
    [string]$BackupDirectory = 'D:\srcuf\_Package\ErrorLogging-20261012\Before'
)

$ErrorActionPreference = 'Stop'
$sourcePath = Join-Path $Workspace 'Lib_Engine\DxCommon\DebugSet.cpp'
$sourceBytes = [IO.File]::ReadAllBytes($sourcePath)
$legacyEncoding = [Text.Encoding]::GetEncoding(28591)
$sourceText = $legacyEncoding.GetString($sourceBytes)
$startMarker = '// User requested these diagnostic messages off, not the underlying features.'
$endMarker = '// Only known repeated diagnostics; never deduplicate transaction/event logs.'
$startIndex = $sourceText.IndexOf($startMarker, [StringComparison]::Ordinal)
$endIndex = $sourceText.IndexOf($endMarker, [StringComparison]::Ordinal)
if ($startIndex -lt 0 -or $endIndex -le $startIndex -or
    $sourceText.LastIndexOf($startMarker, [StringComparison]::Ordinal) -ne $startIndex) {
    throw 'The expected diagnostic mute block is missing or ambiguous.'
}

# Mechanical removal of the existing ASCII-only mute block. Keep every
# unrelated source byte, including the original legacy comments and CRLFs.
$muteBlock = $sourceText.Substring($startIndex, $endIndex - $startIndex)
if ($muteBlock -notmatch 'SGENITEM::LOADFILE' -or
    $muteBlock -notmatch 'SaleInvenLoadFile' -or
    $muteBlock -notmatch 'GenerateSetBonus.ini' -or
    $muteBlock -notmatch 'RenderDefault') {
    throw 'The diagnostic mute block differs from the inspected source.'
}
$replacement = "// Diagnostic categories enabled; repeated warnings remain deduplicated.`r`n`t`t"
$updatedText = $sourceText.Remove($startIndex, $muteBlock.Length).Insert($startIndex, $replacement)
$repeatAnchor = "`t`t`tstrstr(szBuffer,`"ERROR : SaleInvenLoadFile()`") ||`r`n"
if ($updatedText.IndexOf($repeatAnchor, [StringComparison]::Ordinal) -lt 0 -or
    $updatedText.IndexOf($repeatAnchor, [StringComparison]::Ordinal) -ne
    $updatedText.LastIndexOf($repeatAnchor, [StringComparison]::Ordinal)) {
    throw 'The repeated-diagnostic classification anchor is ambiguous.'
}
$updatedText = $updatedText.Replace($repeatAnchor,
    $repeatAnchor + "`t`t`t!strcmp(szBuffer,`"ERROR : CIniLoader::open(), File Open GenerateSetBonus.ini`") ||`r`n")

$backupPath = Join-Path $BackupDirectory 'Lib_Engine\DxCommon\DebugSet.cpp'
if (Test-Path -LiteralPath $backupPath) { throw 'Source backup already exists; refusing to overwrite it.' }
New-Item -ItemType Directory -Path (Split-Path -Parent $backupPath) -Force | Out-Null
[IO.File]::Copy($sourcePath, $backupPath, $false)
[IO.File]::WriteAllBytes($sourcePath, $legacyEncoding.GetBytes($updatedText))
if ([IO.File]::ReadAllText($sourcePath, $legacyEncoding) -ne $updatedText) {
    throw 'Source verification failed.'
}
Write-Output 'Enabled previously muted diagnostic categories; preserved source encoding and existing deduplication.'

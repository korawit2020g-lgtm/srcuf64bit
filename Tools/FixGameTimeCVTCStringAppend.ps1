$ErrorActionPreference = 'Stop'

$targetPath = 'F:\srcuf64bit\Lib_ClientUI\Interface\InGameUserPanel\GameTimeCVTPage.cpp'
if ([IO.Path]::GetFullPath($PSCommandPath) -ine 'F:\srcuf64bit\Tools\FixGameTimeCVTCStringAppend.ps1' -or
    [IO.Path]::GetFullPath($targetPath) -ine 'F:\srcuf64bit\Lib_ClientUI\Interface\InGameUserPanel\GameTimeCVTPage.cpp') {
    throw 'Run only the reviewed fixed F UI compatibility script.'
}
$cursor = $targetPath
while ($cursor) {
    if ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Reparse point prohibited.' }
    $cursor = [IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
}
$legacyEncoding = [Text.Encoding]::GetEncoding(28591)
$sourceText = [IO.File]::ReadAllText($targetPath, $legacyEncoding)
$indent = ([char]9).ToString() + ([char]9).ToString()
$oldText = $indent + 'strText += wMinutesTotal;'
$newText = $indent + 'strText.AppendFormat("%u", static_cast<unsigned int>(wMinutesTotal));'
$matchCount = ([regex]::Matches($sourceText, [regex]::Escape($oldText))).Count

if ($matchCount -ne 2) {
    throw "Expected exactly 2 CString integer appends, found $matchCount."
}

$updatedText = $sourceText.Replace($oldText, $newText)
if ([IO.File]::ReadAllText($targetPath, $legacyEncoding) -cne $sourceText) { throw 'File changed since preflight.' }
[IO.File]::WriteAllText($targetPath, $updatedText, $legacyEncoding)
Write-Host "Updated $matchCount CString integer appends in $targetPath"

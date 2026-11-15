$ErrorActionPreference = 'Stop'

$rootPath = 'D:\srcuf64bit\Lib_Network'
$legacyEncoding = [Text.Encoding]::GetEncoding(28591)
$standalonePattern = '\bSQLINTEGER(?<ws>\s+)(?<name>cb[A-Za-z_0-9]*)'
$mixedPattern = '\bSQLINTEGER(?<ws>\s+)(?<first>[A-Za-z_]\w*(?:\s*=\s*[^,;\r\n]+)?)(?<comma>,\s*)(?<cb>cb[A-Za-z_0-9]*(?:\s*=\s*[^,;\r\n]+)?)'
$standaloneCount = 0
$mixedCount = 0
$updates = New-Object Collections.Generic.List[object]

$sourceFiles = Get-ChildItem $rootPath -File -Recurse -Include '*.cpp', '*.h'
foreach ($sourceFile in $sourceFiles) {
    $sourceText = [IO.File]::ReadAllText($sourceFile.FullName, $legacyEncoding)
    $fileStandaloneCount = ([regex]::Matches($sourceText, $standalonePattern)).Count
    $updatedText = [regex]::Replace($sourceText, $standalonePattern, {
        param($match)
        return 'SQLLEN' + $match.Groups['ws'].Value + $match.Groups['name'].Value
    })
    $fileMixedCount = ([regex]::Matches($updatedText, $mixedPattern)).Count
    $updatedText = [regex]::Replace($updatedText, $mixedPattern, {
        param($match)
        return 'SQLINTEGER' + $match.Groups['ws'].Value + $match.Groups['first'].Value +
               '; SQLLEN ' + $match.Groups['cb'].Value
    })

    $standaloneCount += $fileStandaloneCount
    $mixedCount += $fileMixedCount
    if ($updatedText -ne $sourceText) {
        $updates.Add([pscustomobject]@{
            Path = $sourceFile.FullName
            Text = $updatedText
        })
    }
}

if ($standaloneCount -ne 220 -or $mixedCount -ne 209) {
    throw "Expected 220 standalone and 209 mixed ODBC indicator declarations; found $standaloneCount and $mixedCount."
}

foreach ($update in $updates) {
    [IO.File]::WriteAllText($update.Path, $update.Text, $legacyEncoding)
}

Write-Host "Migrated $($standaloneCount + $mixedCount) ODBC length indicators to SQLLEN in $($updates.Count) files."

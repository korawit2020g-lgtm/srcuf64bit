$ErrorActionPreference = 'Stop'

$rootPath = 'D:\srcuf64bit\Lib_Network'
$legacyEncoding = [Text.Encoding]::GetEncoding(28591)

function Replace-Exact {
    param(
        [string]$Path,
        [string]$OldText,
        [string]$NewText,
        [int]$ExpectedCount
    )
    $sourceText = [IO.File]::ReadAllText($Path, $legacyEncoding)
    $matchCount = ([regex]::Matches($sourceText, [regex]::Escape($OldText))).Count
    if ($matchCount -ne $ExpectedCount) {
        throw "Expected $ExpectedCount matches in $Path, found $matchCount for: $OldText"
    }
    [IO.File]::WriteAllText($Path, $sourceText.Replace($OldText, $NewText), $legacyEncoding)
}

Replace-Exact -Path (Join-Path $rootPath 's_COdbcUserCheck.cpp') -OldText 'SQLINTEGER value=-1, length=0;' -NewText 'SQLINTEGER value=-1; SQLLEN length=0;' -ExpectedCount 1
Replace-Exact -Path (Join-Path $rootPath 's_COdbcSupervisor.cpp') -OldText 'SQLINTEGER nLenBuffer=SQL_NTS;' -NewText 'SQLLEN nLenBuffer=SQL_NTS;' -ExpectedCount 2

$binaryFiles = @(
    @{ Name = 's_COdbcSupervisor.cpp'; Count = 6 },
    @{ Name = 's_COdbcGameInven.cpp'; Count = 1 },
    @{ Name = 's_COdbcGameClub.cpp'; Count = 2 }
)
foreach ($binaryFile in $binaryFiles) {
    Replace-Exact -Path (Join-Path $rootPath $binaryFile.Name) -OldText 'SQLINTEGER  lSize=0, lTotalSize=0;' -NewText 'SQLLEN lSize=0; SQLINTEGER lTotalSize=0;' -ExpectedCount $binaryFile.Count
}

Write-Host 'Updated the remaining ODBC length and indicator variables to SQLLEN.'

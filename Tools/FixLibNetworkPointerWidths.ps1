$ErrorActionPreference = 'Stop'

$legacyEncoding = [Text.Encoding]::GetEncoding(28591)

function Replace-Exact {
    param(
        [string]$Path,
        [string]$OldText,
        [string]$NewText,
        [int]$ExpectedCount = 1
    )

    $sourceText = [IO.File]::ReadAllText($Path, $legacyEncoding)
    $matchCount = ([regex]::Matches($sourceText, [regex]::Escape($OldText))).Count
    if ($matchCount -ne $ExpectedCount) {
        throw "Expected $ExpectedCount matches in $Path, found $matchCount for: $OldText"
    }
    [IO.File]::WriteAllText($Path, $sourceText.Replace($OldText, $NewText), $legacyEncoding)
}

$systemInfoPath = 'D:\srcuf64bit\Lib_Network\s_CSystemInfo.cpp'
$systemText = [IO.File]::ReadAllText($systemInfoPath, $legacyEncoding)
$timestampPattern = '(?ms)^DWORD CSystemInfo::DetermineTimeStamp\(void\)\r?\n\{.*?^\}\r?$'
$newline = [Environment]::NewLine
$timestampReplacement = 'DWORD CSystemInfo::DetermineTimeStamp(void)' + $newline +
                        '{' + $newline +
                        ([char]9).ToString() + 'return static_cast<DWORD>(__rdtsc ());' + $newline +
                        '}'
if (([regex]::Matches($systemText, $timestampPattern)).Count -ne 1) {
    throw 'DetermineTimeStamp implementation was not found exactly once.'
}
$systemText = [regex]::Replace($systemText, $timestampPattern, $timestampReplacement)
[IO.File]::WriteAllText($systemInfoPath, $systemText, $legacyEncoding)

foreach ($fileName in @(
    's_CSessionServerThread.cpp',
    's_CLoginServer.cpp',
    's_CFieldServerThread.cpp',
    's_CAgentServerThread.cpp'
)) {
    $path = Join-Path 'D:\srcuf64bit\Lib_Network' $fileName
    $sourceText = [IO.File]::ReadAllText($path, $legacyEncoding)
    $clientDeclarationPattern = '\bDWORD(\s+)dwClient(\s*)=(\s*)-1;'
    $declarationCount = ([regex]::Matches($sourceText, $clientDeclarationPattern)).Count
    $castPattern = '\(LPDWORD\)(\s*)&dwClient'
    $castCount = ([regex]::Matches($sourceText, $castPattern)).Count
    if ($declarationCount -ne 1 -or $castCount -ne 1) {
        throw "Expected one completion-key declaration and cast in $path; found $declarationCount and $castCount."
    }
    $sourceText = [regex]::Replace($sourceText, $clientDeclarationPattern, 'ULONG_PTR$1dwClient$2=$3static_cast<ULONG_PTR>(-1);')
    $sourceText = [regex]::Replace($sourceText, $castPattern, '&dwClient')
    [IO.File]::WriteAllText($path, $sourceText, $legacyEncoding)
}

$consolePath = 'D:\srcuf64bit\Lib_Network\s_CConsoleMessage.cpp'
Replace-Exact -Path $consolePath -OldText 'DWORD dwRetCode = 0;' -NewText 'DWORD_PTR dwRetCode = 0;' -ExpectedCount 3

$clientConsolePath = 'D:\srcuf64bit\Lib_Network\s_CClientConsoleMsg.cpp'
Replace-Exact -Path $clientConsolePath -OldText 'DWORD dwRetCode;' -NewText 'DWORD_PTR dwRetCode = 0;'

Write-Host 'Updated network completion keys, message results, and RDTSC for x64.'

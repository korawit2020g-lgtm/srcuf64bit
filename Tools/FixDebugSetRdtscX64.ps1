$ErrorActionPreference = 'Stop'

$rootPath = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($rootPath).TrimEnd('\') -ine 'F:\srcuf64bit') {
    throw 'This reconstruction copy may write only to the fixed F: build tree.'
}
$targetPath = Join-Path $rootPath 'Lib_Engine\DxCommon\DebugSet.h'
$legacyEncoding = [Text.Encoding]::GetEncoding(28591)
$sourceText = [IO.File]::ReadAllText($targetPath, $legacyEncoding)
$tab = ([char]9).ToString()
$newline = [Environment]::NewLine

$headerPattern = '(?m)^#define\s+__C_DEBUGSET__\r?$'
$headerCount = ([regex]::Matches($sourceText, $headerPattern)).Count
if ($headerCount -ne 1) {
    throw "Expected one include guard marker, found $headerCount."
}
$sourceText = [regex]::Replace($sourceText, $headerPattern, '$0' + $newline + '#include <intrin.h>')

$startPattern = '(?ms)^\tinline void CLOCKCHK_ST \(\)\r?\n\t\{.*?^\t\}\r?$'
$startReplacement = $tab + 'inline void CLOCKCHK_ST ()' + $newline +
                    $tab + '{' + $newline +
                    $tab + $tab + 'const unsigned __int64 counter = __rdtsc ();' + $newline +
                    $tab + $tab + 'dwSlo = static_cast<DWORD>(counter);' + $newline +
                    $tab + $tab + 'dwShi = static_cast<DWORD>(counter >> 32);' + $newline +
                    $tab + '}'
if (([regex]::Matches($sourceText, $startPattern)).Count -ne 1) {
    throw 'CLOCKCHK_ST body was not found exactly once.'
}
$sourceText = [regex]::Replace($sourceText, $startPattern, $startReplacement)

$endPattern = '(?ms)^\tinline void CLOCKCHK_ED \( DWORD &dwHigh, DWORD &dwLow \)\r?\n\t\{.*?^\t\}\r?$'
$endReplacement = $tab + 'inline void CLOCKCHK_ED ( DWORD &dwHigh, DWORD &dwLow )' + $newline +
                  $tab + '{' + $newline +
                  $tab + $tab + 'const unsigned __int64 counter = __rdtsc ();' + $newline +
                  $tab + $tab + 'dwElo = static_cast<DWORD>(counter);' + $newline +
                  $tab + $tab + 'dwEhi = static_cast<DWORD>(counter >> 32);' + $newline +
                  $newline +
                  $tab + $tab + 'dwHigh = dwEhi - dwShi;' + $newline +
                  $tab + $tab + 'dwLow = dwElo - dwSlo;' + $newline +
                  $tab + '}'
if (([regex]::Matches($sourceText, $endPattern)).Count -ne 1) {
    throw 'CLOCKCHK_ED body was not found exactly once.'
}
$sourceText = [regex]::Replace($sourceText, $endPattern, $endReplacement)

[IO.File]::WriteAllText($targetPath, $sourceText, $legacyEncoding)
Write-Host 'Replaced x86 inline RDTSC assembly with the MSVC intrinsic.'

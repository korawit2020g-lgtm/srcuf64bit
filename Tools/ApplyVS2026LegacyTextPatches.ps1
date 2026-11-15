Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$rootPath = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($rootPath).TrimEnd('\') -ine 'F:\srcuf64bit') { throw 'Fixed F: reconstruction tree required.' }

function Replace-RegexOnce {
    param(
        [Parameter(Mandatory=$true)][string]$Path,
        [Parameter(Mandatory=$true)][string]$Pattern,
        [Parameter(Mandatory=$true)][string]$Replacement
    )

    $encoding = [Text.Encoding]::GetEncoding(28591)
    if (-not [IO.Path]::GetFullPath($Path).StartsWith($rootPath + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Reconstruction path escaped F: source tree.' }
    $bytes = [IO.File]::ReadAllBytes($Path)
    $text = $encoding.GetString($bytes)
    $regex = New-Object Text.RegularExpressions.Regex($Pattern, [Text.RegularExpressions.RegexOptions]::Multiline)
    $matches = $regex.Matches($text)
    if ($matches.Count -ne 1) {
        throw "Expected exactly one match in $Path but found $($matches.Count)."
    }

    $updated = $regex.Replace($text, $Replacement, 1)
    [IO.File]::WriteAllBytes($Path, $encoding.GetBytes($updated))
}

$clubHeader = Join-Path $PSScriptRoot '..\Lib_Client\G-Logic\GLClubMan.h'
$clubPattern = '^[ \t]*typedef[ \t]+CLUBS::reverse_iterator[ \t]+CLUBS_RITER;\r?$'
$clubReplacement = "#if !defined(_MSC_VER) || _MSC_VER < 1900`r`ntypedef CLUBS::reverse_iterator`t`t`t`tCLUBS_RITER;`r`n#endif"
Replace-RegexOnce -Path $clubHeader -Pattern $clubPattern -Replacement $clubReplacement

Write-Host 'Applied VS2026 compatibility patches to legacy-encoded source files.'

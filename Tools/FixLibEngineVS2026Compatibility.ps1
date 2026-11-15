$ErrorActionPreference = 'Stop'
$rootPath = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($rootPath).TrimEnd('\') -ine 'F:\srcuf64bit') { throw 'Fixed F: reconstruction tree required.' }

$legacyEncoding = [Text.Encoding]::GetEncoding(28591)
$tab = ([char]9).ToString()
$newline = [Environment]::NewLine

function Replace-Exact {
    param(
        [string]$Path,
        [string]$OldText,
        [string]$NewText,
        [int]$ExpectedCount = 1
    )

    if (-not [IO.Path]::GetFullPath($Path).StartsWith($rootPath + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Reconstruction path escaped F: source tree.' }
    $sourceText = $legacyEncoding.GetString([IO.File]::ReadAllBytes($Path))
    $matchCount = ([regex]::Matches($sourceText, [regex]::Escape($OldText))).Count
    if ($matchCount -ne $ExpectedCount) {
        throw "Expected $ExpectedCount matches in $Path, found $matchCount."
    }
    [IO.File]::WriteAllBytes($Path, $legacyEncoding.GetBytes($sourceText.Replace($OldText, $NewText)))
}

$animationPath = Join-Path $rootPath 'Lib_Engine\Meshs\SAnimation.cpp'
$oldAnimation = $tab + $tab + 'std::for_each(m_listAniUPBODY.begin(),m_listAniUPBODY.end(),std::bind2nd(std::mem_fun(&SAnimation::SetMix),fCurMixTime));' + $newline +
                $tab + $tab + 'std::for_each(m_listAnimation.begin(),m_listAnimation.end(),std::bind2nd(std::mem_fun(&SAnimation::SetMix),fCurMixTime));'
$newAnimation = $tab + $tab + 'SANILIST_ITER iter = m_listAniUPBODY.begin();' + $newline +
                $tab + $tab + 'for ( ; iter != m_listAniUPBODY.end(); ++iter )' + $newline +
                $tab + $tab + '{' + $newline +
                $tab + $tab + $tab + '(*iter)->SetMix ( fCurMixTime );' + $newline +
                $tab + $tab + '}' + $newline +
                $newline +
                $tab + $tab + 'iter = m_listAnimation.begin();' + $newline +
                $tab + $tab + 'for ( ; iter != m_listAnimation.end(); ++iter )' + $newline +
                $tab + $tab + '{' + $newline +
                $tab + $tab + $tab + '(*iter)->SetMix ( fCurMixTime );' + $newline +
                $tab + $tab + '}'
Replace-Exact -Path $animationPath -OldText $oldAnimation -NewText $newAnimation

$oldQwordGuard = '#ifndef _QWORD_DEFINED'
$newQwordGuard = '#if (!defined(_MSC_VER) || _MSC_VER < 1900) && !defined(_QWORD_DEFINED)'
Replace-Exact -Path (Join-Path $rootPath 'Lib_Engine\Hash\HashCommon.h') -OldText $oldQwordGuard -NewText $newQwordGuard
Replace-Exact -Path (Join-Path $rootPath 'Lib_Engine\Hash\Common.h') -OldText $oldQwordGuard -NewText $newQwordGuard

Write-Host 'Updated Lib_Engine compatibility for current MSVC.'

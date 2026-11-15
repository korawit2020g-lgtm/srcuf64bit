param([Parameter(Mandatory=$true)][string]$Output)
$ErrorActionPreference = 'Stop'
$source = Join-Path (Split-Path -Parent $PSScriptRoot) 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp'
$text = [IO.File]::ReadAllText($source)
$signature = 'BOOL GLChar::BeginRanLifeMove ( const D3DXVECTOR3& target, BOOL bRun )'
$start = $text.IndexOf($signature, [StringComparison]::Ordinal)
if ($start -lt 0) { throw 'Production movement entry not found' }
$brace = $text.IndexOf('{', $start)
$depth = 0
$end = -1
for ($index = $brace; $index -lt $text.Length; ++$index) {
    if ($text[$index] -eq '{') { ++$depth }
    if ($text[$index] -eq '}') {
        --$depth
        if ($depth -eq 0) { $end = $index; break }
    }
}
if ($end -lt $brace) { throw 'Production movement entry is incomplete' }
# Exact production body; only surrounding engine types/methods are mocked by the test.
[IO.File]::WriteAllText([IO.Path]::GetFullPath($Output), $text.Substring($start, $end-$start+1), [Text.Encoding]::ASCII)
Write-Output 'Extracted exact production BeginRanLifeMove for isolated run-state tests.'

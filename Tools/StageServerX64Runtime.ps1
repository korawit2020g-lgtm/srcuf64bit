param(
    [string]$Destination = (Join-Path (Split-Path -Parent $PSScriptRoot) '_Bin\x64\Release')
)

$ErrorActionPreference = 'Stop'

$redistRoot = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC'
if (-not (Test-Path -LiteralPath $redistRoot -PathType Container)) {
    throw "Visual C++ redistributable source directory was not found: $redistRoot"
}

# Prefer the VS2026 v145 14.50 runtime used by this migration. Fall back to the
# newest installed release runtime when a later VS2026 update replaces it.
$versions = @(Get-ChildItem -LiteralPath $redistRoot -Directory |
    Where-Object { $_.Name -match '^14\.\d+\.\d+$' } |
    Sort-Object @{ Expression = { if ($_.Name -like '14.50.*') { 0 } else { 1 } } },
                @{ Expression = { [version]$_.Name }; Descending = $true })

$selected = $null
foreach ($version in $versions) {
    $crt = Join-Path $version.FullName 'x64\Microsoft.VC145.CRT'
    $mfc = Join-Path $version.FullName 'x64\Microsoft.VC145.MFC'
    if ((Test-Path -LiteralPath (Join-Path $crt 'msvcp140.dll')) -and
        (Test-Path -LiteralPath (Join-Path $mfc 'mfc140.dll'))) {
        $selected = [pscustomobject]@{ Version = $version.Name; Crt = $crt; Mfc = $mfc }
        break
    }
}

if ($null -eq $selected) {
    throw 'No release x64 VC145 CRT/MFC runtime was found.'
}

if (-not (Test-Path -LiteralPath $Destination -PathType Container)) {
    throw "Server output directory was not found: $Destination"
}

$sources = @(
    (Join-Path $selected.Mfc 'mfc140.dll'),
    (Join-Path $selected.Crt 'msvcp140.dll'),
    (Join-Path $selected.Crt 'vcruntime140.dll'),
    (Join-Path $selected.Crt 'vcruntime140_1.dll')
)

foreach ($source in $sources) {
    Copy-Item -LiteralPath $source -Destination (Join-Path $Destination (Split-Path -Leaf $source)) -Force
}

Write-Host "Staged VS2026 VC/MFC x64 runtime $($selected.Version) in $Destination"
Get-ChildItem -LiteralPath $Destination -File |
    Where-Object { $_.Name -in @('mfc140.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll') } |
    Select-Object Name, Length, LastWriteTime

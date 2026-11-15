param(
    [Parameter(Mandatory = $true)][string]$DecodedRoot,
    [Parameter(Mandatory = $true)][string]$OutputRoot
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
$basePath = (Resolve-Path -LiteralPath $DecodedRoot).Path.TrimEnd('\')
$outPath = [IO.Path]::GetFullPath($OutputRoot).TrimEnd('\')
$report = Get-Content -LiteralPath (Join-Path $basePath 'report.json') -Raw | ConvertFrom-Json
$gamePath = (Resolve-Path -LiteralPath $report.GameRoot).Path.TrimEnd('\')
if (Test-Path -LiteralPath $outPath) { throw 'Output already exists; choose a new folder.' }
foreach ($protected in @($gamePath, $basePath)) {
    if ($outPath -eq $protected -or $outPath.StartsWith($protected + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Output must be separate from the game and the previous decoded package.'
    }
}
$decoded = @(Import-Csv -LiteralPath (Join-Path $basePath 'decoded-manifest.csv'))
$external = @(Import-Csv -LiteralPath (Join-Path $basePath 'external-assets.csv'))
$plan = New-Object 'System.Collections.Generic.List[object]'
$relativeNames = @{}
foreach ($item in $decoded) {
    if (-not $item.Output) { continue }
    $source = (Resolve-Path -LiteralPath $item.Output).Path
    if (-not $source.StartsWith($basePath + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Decoded source outside base package.' }
    $relative = $source.Substring($basePath.Length + 1)
    if ($relativeNames.ContainsKey($relative)) { throw 'Duplicate destination.' }
    $relativeNames[$relative] = $true
    if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $item.OutputSHA256) { throw 'Decoded source hash mismatch.' }
    $plan.Add([pscustomobject]@{ Source = $source; Relative = $relative; Type = 'decoded-skinobject'; SHA256 = $item.OutputSHA256 })
}
foreach ($item in $external) {
    $source = (Resolve-Path -LiteralPath $item.Path).Path
    if (-not $source.StartsWith($gamePath + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Dependency outside game directory.' }
    $relative = $source.Substring($gamePath.Length + 1)
    if ($relative -notmatch '^(Data\\(Skin|Skeleton|Animation|Piece|Effect)|Textures)\\' -or [IO.Path]::GetExtension($source) -ieq '.rcc') { throw 'Out-of-scope dependency.' }
    if ($relativeNames.ContainsKey($relative)) { throw 'Duplicate dependency destination.' }
    $relativeNames[$relative] = $true
    $plan.Add([pscustomobject]@{ Source = $source; Relative = $relative; Type = 'linked-original-unmodified'; SHA256 = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash })
}
if (@($plan | Where-Object Type -EQ 'decoded-skinobject').Count -ne $report.LooseDecoded -or $external.Count -ne $report.UniqueExternalLooseDependencies) { throw 'Package counts disagree with report.' }

[void](New-Item -ItemType Directory -Path $outPath)
$packManifest = New-Object 'System.Collections.Generic.List[object]'
foreach ($item in $plan) {
    $destination = Join-Path $outPath $item.Relative
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination))
    Copy-Item -LiteralPath $item.Source -Destination $destination
    $outputHash = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
    if ($outputHash -ne $item.SHA256 -or (Get-FileHash -LiteralPath $item.Source -Algorithm SHA256).Hash -ne $item.SHA256) { throw 'Copy verification failed.' }
    $packManifest.Add([pscustomobject]@{
        RelativePath = $item.Relative; Source = $item.Source; Output = $destination; Type = $item.Type
        Bytes = (Get-Item -LiteralPath $destination).Length; SourceSHA256 = $item.SHA256; OutputSHA256 = $outputHash; OriginalUnchanged = $true
    })
}
foreach ($name in @('linked-files.csv','external-assets.csv','archive-index-checks.csv')) {
    Copy-Item -LiteralPath (Join-Path $basePath $name) -Destination (Join-Path $outPath $name)
}
foreach ($item in $decoded) {
    if ($item.Output) { $item.Output = Join-Path $outPath ($item.Output.Substring($basePath.Length + 1)) }
}
$decoded | Export-Csv -LiteralPath (Join-Path $outPath 'decoded-manifest.csv') -NoTypeInformation -Encoding UTF8
foreach ($item in $report.Files) {
    if ($item.Output) { $item.Output = Join-Path $outPath ($item.Output.Substring($basePath.Length + 1)) }
}
$report.OutputRoot = $outPath
$report.CreatedUtc = [DateTime]::UtcNow.ToString('o')
$report.Limitations = @(
    'RCC contents not read or extracted; packed dependencies not traversed.'
    'Core loader fields parsed; remaining embedded effect references use a length-prefixed filename scan.'
    '42 located loose dependencies included with their original directory paths and unchanged bytes. Linked MXF/BIN/MTF files are not decrypted; their embedded dependencies have not been fully traced.'
    'Skinobject files preserve native inner BYTECRYPT. Editor/render/game compatibility not tested.'
)
$report | Add-Member -NotePropertyName SourceDecodedPackage -NotePropertyValue $basePath
$report | Add-Member -NotePropertyName LinkedFilesCopied -NotePropertyValue $external.Count
$report | Add-Member -NotePropertyName TotalAssetFiles -NotePropertyValue $packManifest.Count
$report | ConvertTo-Json -Depth 7 | Out-File -LiteralPath (Join-Path $outPath 'report.json') -Encoding UTF8
$packManifest | Export-Csv -LiteralPath (Join-Path $outPath 'package-manifest.csv') -NoTypeInformation -Encoding UTF8
Write-Output ('PASS: {0} decoded Skinobject + {1} linked originals = {2} assets; original directory names preserved; SHA256 matches; no RCC extracted.' -f $report.LooseDecoded,$external.Count,$packManifest.Count)

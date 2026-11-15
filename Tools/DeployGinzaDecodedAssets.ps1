param(
    [Parameter(Mandatory = $true)][string]$DestinationRoot,
    [Parameter(Mandatory = $true)][string]$BackupRoot
)
# Deploy only already-verified decoded assets, never archives/encrypted files.
# All differing existing targets are backed up before any target write.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
$targetRoot = (Resolve-Path -LiteralPath $DestinationRoot).Path.TrimEnd('\')
if ($targetRoot -ine 'F:\Ran Refresh\Refresh Ran 150') { throw 'This deployment is scoped to the user-named Refresh Ran 150 directory.' }
$backupPath = [IO.Path]::GetFullPath($BackupRoot).TrimEnd('\')
if ($backupPath -eq $targetRoot -or $backupPath.StartsWith($targetRoot + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Backup must be outside the game directory.' }
if (Test-Path -LiteralPath $backupPath) { throw 'Backup directory already exists; choose a new directory.' }
$sourceRoot = 'D:\srcuf\_Decoded'
$skinReport = Get-Content -LiteralPath (Join-Path $sourceRoot 'GinzaLooseSkinobject-20261012\report.json') -Raw | ConvertFrom-Json
$meshReport = Get-Content -LiteralPath (Join-Path $sourceRoot 'GinzaMeshDecode-20261012\report.json') -Raw | ConvertFrom-Json
$textureReport = Get-Content -LiteralPath (Join-Path $sourceRoot 'GinzaTextureImages-20261012\report.json') -Raw | ConvertFrom-Json
$plan = New-Object 'System.Collections.Generic.List[object]'
$seenTargets = @{}
function Add-Plan($source, $relative, $hash, $kind) {
    $sourcePath = (Resolve-Path -LiteralPath $source).Path
    if (-not $sourcePath.StartsWith($sourceRoot + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Source outside decoded-assets directory.' }
    $destination = [IO.Path]::GetFullPath((Join-Path $targetRoot $relative))
    if (-not $destination.StartsWith($targetRoot + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Destination outside requested directory.' }
    if ($relative -notmatch '^(Data\\(Skinobject|Skin|Skeleton)\\[^\\]+\.(cps|aps|abf|abl|x)|Textures\\(item|update)\\[^\\]+\.dds)$') { throw ('Out-of-scope destination: ' + $relative) }
    if ($seenTargets.ContainsKey($destination)) { throw 'Duplicate destination.' }
    $seenTargets[$destination] = $true
    if ((Get-FileHash -LiteralPath $sourcePath -Algorithm SHA256).Hash -ne $hash) { throw ('Source hash mismatch: ' + $sourcePath) }
    $action = 'create'
    $oldHash = ''
    if (Test-Path -LiteralPath $destination) {
        if (-not (Test-Path -LiteralPath $destination -PathType Leaf)) { throw 'Destination is not a file.' }
        $oldHash = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
        $action = if ($oldHash -eq $hash) { 'keep-identical' } else { 'replace-with-backup' }
    }
    $plan.Add([pscustomobject]@{
        Source = $sourcePath; RelativePath = $relative; Destination = $destination; Kind = $kind; ExpectedSHA256 = $hash
        Action = $action; BeforeSHA256 = $oldHash; Backup = ''; Status = 'planned'; FinalSHA256 = ''
    })
}
foreach ($file in $skinReport.Files) {
    if (-not $file.Output -or $file.Cipher -notlike 'ginza-*' -or $file.Parse -ne 'core-fields-and-materials-ok') { throw 'Skinobject is not a verified decoded file.' }
    Add-Plan $file.Output ('Data\Skinobject\' + [IO.Path]::GetFileName($file.Output)) $file.OutputSHA256 'decoded-skinobject'
}
foreach ($file in $meshReport.Files) {
    $folder = Split-Path -Leaf (Split-Path -Parent $file.Output)
    if ($folder -notin @('Skin','Skeleton') -or -not $file.RoundTrip) { throw 'Mesh is not a verified decoded X file.' }
    Add-Plan $file.Output ('Data\' + $folder + '\' + [IO.Path]::GetFileName($file.Output)) $file.OutputSHA256 'decoded-x'
}
foreach ($file in $textureReport.Files) {
    if ($file.Method -notlike 'Ginza-MTF-*') { continue } # Already-DDS originals are not newly decrypted.
    $relative = [IO.Path]::ChangeExtension($file.RelativeSource, '.dds')
    Add-Plan $file.DDS ('Textures\' + $relative) $file.DDSSHA256 'decoded-dds'
}
if ($plan.Count -ne 117) { throw 'Expected 82 Skinobject + 22 X + 13 decrypted DDS files.' }
$archivePath = Join-Path $targetRoot 'Data\Skinobject\skinobject.rcc'
$archiveHash = if (Test-Path -LiteralPath $archivePath) { (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash } else { '' }
[void](New-Item -ItemType Directory -Path $backupPath)
$manifestPath = Join-Path $backupPath 'deployment-manifest.csv'
$plan | Export-Csv -LiteralPath $manifestPath -NoTypeInformation -Encoding UTF8
# Complete and verify all backups first. Original paths and hashes are recorded.
foreach ($file in $plan | Where-Object Action -EQ 'replace-with-backup') {
    if ((Get-FileHash -LiteralPath $file.Destination -Algorithm SHA256).Hash -ne $file.BeforeSHA256) { throw 'Existing target changed before backup.' }
    $backup = Join-Path (Join-Path $backupPath 'OriginalFiles') $file.RelativePath
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($backup))
    [IO.File]::Copy($file.Destination, $backup, $false)
    if ((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $file.BeforeSHA256) { throw 'Backup hash mismatch.' }
    $file.Backup = $backup
}
$plan | Export-Csv -LiteralPath $manifestPath -NoTypeInformation -Encoding UTF8
foreach ($file in $plan) {
    if ((Get-FileHash -LiteralPath $file.Source -Algorithm SHA256).Hash -ne $file.ExpectedSHA256) { throw 'Decoded source changed during deployment.' }
    $currentHash = if (Test-Path -LiteralPath $file.Destination -PathType Leaf) { (Get-FileHash -LiteralPath $file.Destination -Algorithm SHA256).Hash } else { '' }
    if ($currentHash -ne $file.BeforeSHA256) { throw ('Destination changed after planning: ' + $file.Destination) }
    if ($file.Action -ne 'keep-identical') {
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file.Destination))
        $attributes = $null
        if ($file.Action -eq 'replace-with-backup') {
            $attributes = [IO.File]::GetAttributes($file.Destination)
            if ($attributes -band [IO.FileAttributes]::ReadOnly) {
                [IO.File]::SetAttributes($file.Destination, ($attributes -band (-bnot [IO.FileAttributes]::ReadOnly)))
            }
        }
        try { [IO.File]::Copy($file.Source, $file.Destination, ($file.Action -eq 'replace-with-backup')) }
        finally { if ($null -ne $attributes) { [IO.File]::SetAttributes($file.Destination, $attributes) } }
    }
    $file.FinalSHA256 = (Get-FileHash -LiteralPath $file.Destination -Algorithm SHA256).Hash
    if ($file.FinalSHA256 -ne $file.ExpectedSHA256) { throw 'Deployed file hash mismatch.' }
    $file.Status = 'verified'
    $plan | Export-Csv -LiteralPath $manifestPath -NoTypeInformation -Encoding UTF8
}
if ($archiveHash -and (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash -ne $archiveHash) { throw 'RCC changed unexpectedly.' }
$summary = [pscustomobject]@{
    DestinationRoot = $targetRoot; BackupRoot = $backupPath; PlannedFiles = $plan.Count
    Created = @($plan | Where-Object Action -EQ 'create').Count
    ReplacedWithBackup = @($plan | Where-Object Action -EQ 'replace-with-backup').Count
    KeptIdentical = @($plan | Where-Object Action -EQ 'keep-identical').Count
    AllHashesVerified = $true; ExistingRCCUnchanged = $true; SourceAssetsUnchanged = $true
    CopiedEncryptedFiles = 0; CopiedPNG = 0; CopiedBIN = 0; GameOrEditorRendered = $false
    Notes = @('117 files: 82 decoded Skinobject, 22 decoded X, 13 MTF-derived DDS.', '3 already-DDS textures are not deployed; existing matching dependencies checked separately.', 'EditorSkinPiece was running; restart it to refresh file-tree caches.', 'No executable, game source, configuration, database or RCC changed.')
    Files = $plan.ToArray()
}
$summary | ConvertTo-Json -Depth 6 | Out-File -LiteralPath (Join-Path $backupPath 'report.json') -Encoding UTF8
$summary | Select-Object DestinationRoot,BackupRoot,PlannedFiles,Created,ReplacedWithBackup,KeptIdentical,AllHashesVerified,ExistingRCCUnchanged

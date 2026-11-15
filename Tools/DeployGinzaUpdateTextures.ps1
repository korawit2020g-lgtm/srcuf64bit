param(
    [string]$DecodedRoot = 'D:\srcuf\_Decoded\GinzaUpdateTextureImages-20261012',
    [string]$DestinationRoot = 'F:\Ran Refresh\Refresh Ran 150\Textures\update',
    [string]$BackupRoot = 'D:\srcuf\_Deployments\GinzaUpdateTexturesToRefresh150-20261012'
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
$sourceRoot = [IO.Path]::GetFullPath('C:\RAN GINZA EP1\Textures\update').TrimEnd('\')
$decoded = (Resolve-Path -LiteralPath $DecodedRoot).Path.TrimEnd('\')
$target = [IO.Path]::GetFullPath($DestinationRoot).TrimEnd('\')
$backup = [IO.Path]::GetFullPath($BackupRoot).TrimEnd('\')
if ($target -ine 'F:\Ran Refresh\Refresh Ran 150\Textures\update') {
    throw 'Destination must be the user-requested Textures/update directory.'
}
if (Test-Path -LiteralPath $backup) { throw 'Deployment report/backup directory already exists.' }
foreach ($root in @($sourceRoot, $decoded, $target)) {
    if ($backup -ieq $root -or $backup.StartsWith($root + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Backup must be outside the source, stage, and destination.'
    }
}
function Assert-NoReparse([string]$path) {
    $current = $path
    while ($current) {
        if (Test-Path -LiteralPath $current) {
            if ((Get-Item -LiteralPath $current -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
                throw ('Refusing a reparse-point path: ' + $current)
            }
        }
        $parent = [IO.Path]::GetDirectoryName($current)
        if ($parent -eq $current) { break }
        $current = $parent
    }
}
Assert-NoReparse $sourceRoot
Assert-NoReparse $decoded
Assert-NoReparse $target
Assert-NoReparse $backup
$report = Get-Content -LiteralPath (Join-Path $decoded 'report.json') -Raw | ConvertFrom-Json
if ($report.InputRoot -ine $sourceRoot -or $report.MTFDecoded -ne 37 -or
    $report.DDSFiles -ne 37 -or -not $report.OriginalsUnchanged) {
    throw 'Unexpected or unverified texture report.'
}
$plan = New-Object 'System.Collections.Generic.List[object]'
$seen = @{}
foreach ($file in $report.Files) {
    $source = (Resolve-Path -LiteralPath $file.Source).Path
    $stage = (Resolve-Path -LiteralPath $file.DDS).Path
    $relative = [IO.Path]::ChangeExtension($file.RelativeSource, '.dds')
    $destination = [IO.Path]::GetFullPath((Join-Path $target $relative))
    if (-not $source.StartsWith($sourceRoot + '\', [StringComparison]::OrdinalIgnoreCase) -or
        -not $stage.StartsWith($decoded + '\DDS\', [StringComparison]::OrdinalIgnoreCase) -or
        -not $destination.StartsWith($target + '\', [StringComparison]::OrdinalIgnoreCase) -or
        [IO.Path]::GetExtension($destination) -ine '.dds' -or $file.Method -notlike 'Ginza-MTF-*') {
        throw 'Out-of-scope source/stage/destination.'
    }
    if ($seen.ContainsKey($destination)) { throw 'Duplicate destination.' }
    $seen[$destination] = $true
    Assert-NoReparse $source
    Assert-NoReparse $stage
    Assert-NoReparse $destination
    if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $file.SourceSHA256 -or
        (Get-FileHash -LiteralPath $stage -Algorithm SHA256).Hash -ne $file.DDSSHA256) {
        throw 'Source or staged DDS hash differs from the decoder report.'
    }
    $action = 'create'
    $oldHash = ''
    if (Test-Path -LiteralPath $destination) {
        if (-not (Test-Path -LiteralPath $destination -PathType Leaf)) { throw 'Target is not a file.' }
        $oldHash = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
        $action = if ($oldHash -eq $file.DDSSHA256) { 'keep-identical' } else { 'replace-with-backup' }
    }
    $plan.Add([pscustomobject]@{
        OriginalSource = $source; SourceSHA256 = $file.SourceSHA256; StagedDDS = $stage
        RelativePath = $relative; Destination = $destination; Action = $action
        ExpectedSHA256 = $file.DDSSHA256; BeforeSHA256 = $oldHash; Backup = ''
        NativeFormat = $file.NativeFormat; RGBAPixelSHA256 = $file.RGBAPixelSHA256
        Status = 'planned'; FinalSHA256 = ''
    })
}
if ($plan.Count -ne 37) { throw 'Expected exactly 37 decoded textures.' }
New-Item -ItemType Directory -Path $backup | Out-Null
$manifest = Join-Path $backup 'deployment-manifest.csv'
$plan | Export-Csv -LiteralPath $manifest -NoTypeInformation -Encoding UTF8
# Finish and verify all replacement backups before touching the destination.
foreach ($file in $plan | Where-Object Action -EQ 'replace-with-backup') {
    if ((Get-FileHash -LiteralPath $file.Destination -Algorithm SHA256).Hash -ne $file.BeforeSHA256) {
        throw 'Destination changed before backup.'
    }
    $file.Backup = Join-Path (Join-Path $backup 'OriginalFiles') $file.RelativePath
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file.Backup)) | Out-Null
    [IO.File]::Copy($file.Destination, $file.Backup, $false)
    if ((Get-FileHash -LiteralPath $file.Backup -Algorithm SHA256).Hash -ne $file.BeforeSHA256) {
        throw 'Backup read-back mismatch.'
    }
}
$plan | Export-Csv -LiteralPath $manifest -NoTypeInformation -Encoding UTF8
foreach ($file in $plan) {
    if ((Get-FileHash -LiteralPath $file.OriginalSource -Algorithm SHA256).Hash -ne $file.SourceSHA256 -or
        (Get-FileHash -LiteralPath $file.StagedDDS -Algorithm SHA256).Hash -ne $file.ExpectedSHA256) {
        throw 'Input changed after planning.'
    }
    $currentHash = if (Test-Path -LiteralPath $file.Destination -PathType Leaf) {
        (Get-FileHash -LiteralPath $file.Destination -Algorithm SHA256).Hash
    } else { '' }
    if ($currentHash -ne $file.BeforeSHA256) { throw 'Target changed after planning.' }
    if ($file.Action -ne 'keep-identical') {
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file.Destination)) | Out-Null
        $attributes = $null
        if ($file.Action -eq 'replace-with-backup') {
            $attributes = [IO.File]::GetAttributes($file.Destination)
            if ($attributes -band [IO.FileAttributes]::ReadOnly) {
                [IO.File]::SetAttributes($file.Destination, ($attributes -band (-bnot [IO.FileAttributes]::ReadOnly)))
            }
        }
        try { [IO.File]::Copy($file.StagedDDS, $file.Destination, ($file.Action -eq 'replace-with-backup')) }
        finally { if ($null -ne $attributes) { [IO.File]::SetAttributes($file.Destination, $attributes) } }
    }
    $file.FinalSHA256 = (Get-FileHash -LiteralPath $file.Destination -Algorithm SHA256).Hash
    if ($file.FinalSHA256 -ne $file.ExpectedSHA256) { throw 'Deployed DDS hash mismatch.' }
    $file.Status = 'verified'
    $plan | Export-Csv -LiteralPath $manifest -NoTypeInformation -Encoding UTF8
}
$summary = [pscustomobject]@{
    SourceRoot = $sourceRoot; DestinationRoot = $target; BackupRoot = $backup
    DecodedMTF = 37; DestinationDDS = 37
    Created = @($plan | Where-Object Action -EQ 'create').Count
    ReplacedWithBackup = @($plan | Where-Object Action -EQ 'replace-with-backup').Count
    KeptIdentical = @($plan | Where-Object Action -EQ 'keep-identical').Count
    NativePNGConvertedLosslessly = $report.NativePNGConverted
    AllHashesVerified = $true; OriginalsUnchanged = $true; GameOrEditorRendered = $false
    Notes = @('Only verified DDS outputs were copied; PNG previews remain in the decoded stage.',
        'Native DDS payloads and mipmaps are unchanged; one native PNG became pixel-identical legacy RGBA DDS.',
        'No RCC, source assets, executable, configuration, or database was changed.')
    Files = $plan.ToArray()
}
$summary | ConvertTo-Json -Depth 6 | Out-File -LiteralPath (Join-Path $backup 'report.json') -Encoding UTF8
$summary | Select-Object DecodedMTF,DestinationDDS,Created,ReplacedWithBackup,KeptIdentical,NativePNGConvertedLosslessly,AllHashesVerified

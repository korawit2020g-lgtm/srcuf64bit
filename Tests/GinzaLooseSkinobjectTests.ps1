param([Parameter(Mandatory = $true)][string]$DecodedRoot, [string]$ArchivePath = '')
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Text;
public static class GinzaOutputValidation {
    public static void Check(string sourcePath, string outputPath) {
        byte[] source = File.ReadAllBytes(sourcePath), output = File.ReadAllBytes(outputPath);
        if (source.Length != output.Length || output.Length < 136) throw new Exception("Length mismatch: " + outputPath);
        bool plain = Encoding.ASCII.GetString(source, 0, 8) == "default\0";
        for (int i = 0; i < source.Length; i++) {
            int expected = plain ? source[i] : (((source[i] - 228) & 255) ^ 40);
            if (expected != output[i]) throw new Exception("Payload mismatch at " + i + ": " + outputPath);
            if (!plain && (((output[i] ^ 40) + 228) & 255) != source[i]) throw new Exception("Round-trip mismatch");
        }
        if (Encoding.ASCII.GetString(output, 0, 8) != "default\0") throw new Exception("Bad decoded header");
        for (int i = 8; i < 128; i++) if (output[i] != 0) throw new Exception("Header padding mismatch");
    }
}
'@
$report = Get-Content -LiteralPath (Join-Path $DecodedRoot 'report.json') -Raw | ConvertFrom-Json
$manifest = @(Import-Csv -LiteralPath (Join-Path $DecodedRoot 'decoded-manifest.csv'))
$outputs = @($manifest | Where-Object Output)
$sourceFiles = @(Get-ChildItem -LiteralPath (Join-Path $report.GameRoot 'Data\Skinobject') -File -Recurse | Where-Object { $_.Extension.ToLowerInvariant() -in @('.cps','.aps','.abf','.abl') })
if ($outputs.Count -ne $sourceFiles.Count -or $report.LooseDecoded -ne $outputs.Count) { throw 'Missing loose outputs' }
if ($report.PartialParsed -ne 0 -or $report.CoreParsed -ne $manifest.Count) { throw 'Not all core fields parsed successfully' }
foreach ($item in $outputs) {
    [GinzaOutputValidation]::Check($item.Source, $item.Output)
    if ((Get-FileHash -LiteralPath $item.Source -Algorithm SHA256).Hash -ne $item.OriginalSHA256) { throw ('Original hash changed: ' + $item.Source) }
    if ((Get-FileHash -LiteralPath $item.Output -Algorithm SHA256).Hash -ne $item.OutputSHA256) { throw ('Output hash mismatch: ' + $item.Output) }
    if ($item.Warnings) { throw ('Parse warning: ' + $item.Warnings) }
}
foreach ($item in $report.Archives) {
    if ((Get-FileHash -LiteralPath $item.Path -Algorithm SHA256).Hash -ne $item.SHA256) { throw ('Original RCC changed: ' + $item.Path) }
    if ($item.Status -ne 'names-only') { throw 'Archive metadata lookup failed' }
}
$links = @(Import-Csv -LiteralPath (Join-Path $DecodedRoot 'linked-files.csv'))
foreach ($link in $links) {
    if ($link.Status -eq 'loose' -and -not (Test-Path -LiteralPath $link.Path -PathType Leaf)) { throw ('Missing located file: ' + $link.Path) }
    if ($link.Status -eq 'rcc-not-extracted' -and (-not $link.ArchiveEntry -or -not (Test-Path -LiteralPath $link.Path -PathType Leaf))) { throw 'Invalid archive link' }
    if ($link.Evidence -notin @('loader-field','serialized-name-scan')) { throw 'Unlabeled reference evidence' }
}
if (@(Get-ChildItem -LiteralPath $DecodedRoot -File -Recurse | Where-Object Extension -EQ '.rcc').Count -ne 0 -or $report.ArchivesExtracted -ne 0) { throw 'Unexpected RCC output' }
if ($ArchivePath) {
    $zip = [IO.Compression.ZipFile]::OpenRead($ArchivePath)
    try {
        $entries = @($zip.Entries | Where-Object { [IO.Path]::GetExtension($_.FullName).ToLowerInvariant() -in @('.cps','.aps','.abf','.abl') })
        if ($entries.Count -ne $outputs.Count) { throw 'ZIP is missing decoded outputs' }
        if (@($zip.Entries | Where-Object { $_.FullName -like '*.rcc' }).Count -ne 0) { throw 'ZIP contains RCC' }
        foreach ($entry in $entries) {
            $stream = $entry.Open()
            try { $header = New-Object byte[] 8; if ($stream.Read($header,0,8) -ne 8 -or [Text.Encoding]::ASCII.GetString($header) -ne "default`0") { throw 'Bad decoded ZIP header' } }
            finally { $stream.Dispose() }
        }
    } finally { $zip.Dispose() }
}
Write-Output ('PASS: {0} loose outputs; full-byte round-trip/read-back; original and RCC hashes unchanged; {1} dependency rows; ZIP={2}. Editor/game not tested.' -f $outputs.Count,$links.Count,[bool]$ArchivePath)

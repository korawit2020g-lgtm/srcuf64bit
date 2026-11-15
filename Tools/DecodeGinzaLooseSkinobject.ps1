param(
    [string]$GameRoot = 'C:\RAN GINZA EP1',
    [Parameter(Mandatory = $true)][string]$OutputRoot,
    [string]$ByteCryptHeader = ''
)

# Only loose Skinobject files are written. RCC archives are opened for names only.
# Preserve the native version-dependent BYTECRYPT payload for the legacy editor.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
if (-not $ByteCryptHeader) {
    $ByteCryptHeader = Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) '..\Lib_Engine\Common\ByteCryptDefVer1.h'
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
if (-not ('GinzaLooseAssets' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Security.Cryptography;

public class GinzaAssetReference {
    public string Role, Name, Evidence;
    public int Offset;
}
public class GinzaAssetAnalysis {
    public byte[] EditorBytes;
    public uint Version;
    public string CipherMode, ParseStatus, MeshName, BoneName;
    public List<string> Warnings = new List<string>();
    public List<GinzaAssetReference> References = new List<GinzaAssetReference>();
}
public static class GinzaLooseAssets {
    public static byte[] InverseTable(string header, string symbol) {
        Match m = Regex.Match(header, @"\b" + symbol + @"\s*\[256\]\s*=\s*\{([^}]+)\}", RegexOptions.Singleline);
        if (!m.Success) throw new InvalidDataException("Missing table " + symbol);
        MatchCollection values = Regex.Matches(m.Groups[1].Value, @"0x[0-9A-Fa-f]{2}\b");
        if (values.Count != 256) throw new InvalidDataException("Invalid table length");
        byte[] inverse = new byte[256]; bool[] seen = new bool[256];
        for (int i = 0; i < 256; i++) {
            int v = Convert.ToInt32(values[i].Value.Substring(2), 16);
            if (seen[v]) throw new InvalidDataException("Table is not a permutation");
            inverse[v] = (byte)i; seen[v] = true;
        }
        return inverse;
    }
    public static bool HasHeader(byte[] data) {
        if (data.Length < 136) return false;
        byte[] marker = Encoding.ASCII.GetBytes("default\0");
        for (int i = 0; i < marker.Length; i++) if (data[i] != marker[i]) return false;
        for (int i = marker.Length; i < 128; i++) if (data[i] != 0) return false;
        return true;
    }
    public static string Hash(byte[] data) {
        using (SHA256 sha = SHA256.Create()) {
            return BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "");
        }
    }
    public static void WriteNew(string path, byte[] data) {
        using (FileStream stream = new FileStream(path, FileMode.CreateNew, FileAccess.Write)) {
            stream.Write(data, 0, data.Length);
        }
    }
    private class Reader {
        public byte[] Data; public int Pos = 136;
        public Reader(byte[] data) { Data = data; }
        public void Skip(int count) {
            if (count < 0 || Pos > Data.Length - count) throw new InvalidDataException("Read past EOF at " + Pos);
            Pos += count;
        }
        public uint U32() { int p = Pos; Skip(4); return BitConverter.ToUInt32(Data, p); }
        public int Count() {
            uint value = U32();
            if (value > 4096) throw new InvalidDataException("Unreasonable count at " + (Pos - 4));
            return (int)value;
        }
        public string Str() {
            uint size = U32();
            if (size > 8192) throw new InvalidDataException("Unreasonable string size at " + (Pos - 4));
            int start = Pos; Skip((int)size);
            if (size == 0) return "";
            if (Data[Pos - 1] != 0) throw new InvalidDataException("Missing string terminator at " + start);
            for (int i = start; i < Pos - 1; i++) {
                if (Data[i] < 32 || Data[i] > 126) throw new InvalidDataException("Non-ASCII asset name at " + start);
            }
            return Encoding.ASCII.GetString(Data, start, (int)size - 1);
        }
    }
    private static void Ref(GinzaAssetAnalysis a, Reader r, string role) {
        int offset = r.Pos; string name = r.Str();
        if (name.Length != 0) a.References.Add(new GinzaAssetReference {
            Role = role, Name = name, Evidence = "loader-field", Offset = offset
        });
    }
    private static void ParsePiece(GinzaAssetAnalysis a, Reader r) {
        if (a.Version != 0x115 && a.Version != 0x116 && a.Version != 0x201)
            throw new InvalidDataException("Unsupported piece version");
        r.U32(); Ref(a, r, "skeleton"); Ref(a, r, "skin"); a.MeshName = r.Str();
        if (a.Version == 0x115 || a.Version == 0x116) r.U32();
        int materialCount = r.Count();
        for (int i = 0; i < materialCount; i++) {
            uint version = r.U32(), size = r.U32(); int start = r.Pos;
            if (size > r.Data.Length - start) throw new InvalidDataException("Material block past EOF");
            switch (version) {
                case 0x200: case 0x101: r.Skip(8); Ref(a, r, "texture"); break;
                case 0x102: r.Skip(12); Ref(a, r, "texture"); break;
                case 0x104: r.Skip(64); Ref(a, r, "texture"); break;
                case 0x100: Ref(a, r, "texture"); r.Skip(8); break;
                default:
                    r.Skip((int)size);
                    a.Warnings.Add("Unknown material version 0x" + version.ToString("X4"));
                    break;
            }
            if (r.Pos != start + size) throw new InvalidDataException("Material block size mismatch");
        }
    }
    private static void ParseAbf(GinzaAssetAnalysis a, Reader r) {
        if (a.Version != 0x200) throw new InvalidDataException("Unsupported ABF version");
        Ref(a, r, "skeleton"); int pieces = r.Count();
        for (int i = 0; i < pieces; i++) {
            uint used = r.U32();
            if (used > 1) throw new InvalidDataException("Invalid piece BOOL");
            if (used != 0) Ref(a, r, "piece");
        }
        int animations = r.Count();
        for (int i = 0; i < animations; i++) Ref(a, r, "animation");
        r.Skip(40); // scale, height, radius, max/min vectors, world-object BOOL
        r.U32();
    }
    private static void ParseAbl(GinzaAssetAnalysis a, Reader r) {
        if (a.Version != 0x201) throw new InvalidDataException("Unsupported ABL version");
        r.Skip(12); Ref(a, r, "mask-piece"); Ref(a, r, "abf"); Ref(a, r, "skeleton");
        a.BoneName = r.Str();
    }
    private static void ScanSerializedNames(GinzaAssetAnalysis a, byte[] data) {
        // Supplement, not a full effect parser: require DWORD length + printable
        // filename + final NUL. Do not treat arbitrary printable runs as links.
        Regex file = new Regex(@"\.(x|mxf|bin|cps|aps|abf|abl|chf|vcf|vps|dds|mtf|tga|bmp|png|jpg|jpeg|egp|eff|efp)$", RegexOptions.IgnoreCase);
        for (int p = 136; p <= data.Length - 10; p++) {
            uint len = BitConverter.ToUInt32(data, p);
            if (len < 5 || len > 1024 || len > data.Length - p - 4) continue;
            int start = p + 4, end = start + (int)len;
            if (data[end - 1] != 0) continue;
            bool printable = true;
            for (int i = start; i < end - 1; i++) if (data[i] < 32 || data[i] > 126) { printable = false; break; }
            if (!printable) continue;
            string name = Encoding.ASCII.GetString(data, start, (int)len - 1);
            if (!file.IsMatch(name)) continue;
            bool known = false;
            foreach (GinzaAssetReference reference in a.References)
                if (reference.Offset == p || String.Equals(reference.Name, name, StringComparison.OrdinalIgnoreCase)) { known = true; break; }
            if (known) continue;
            string ext = Path.GetExtension(name).ToLowerInvariant(); string role = "embedded-file";
            if (Regex.IsMatch(ext, @"^\.(dds|mtf|tga|bmp|png|jpg|jpeg)$")) role = "texture";
            else if (Regex.IsMatch(ext, @"^\.(cps|aps|abf|abl|chf|vcf|vps)$")) role = "skinobject";
            else if (Regex.IsMatch(ext, @"^\.(egp|eff|efp)$")) role = "effect";
            a.References.Add(new GinzaAssetReference { Name = name, Role = role, Offset = p, Evidence = "serialized-name-scan" });
        }
    }
    public static GinzaAssetAnalysis Analyze(byte[] source, string extension, byte[] container, byte[] piece) {
        GinzaAssetAnalysis a = new GinzaAssetAnalysis();
        byte[] decoded = (byte[])source.Clone();
        if (HasHeader(decoded)) a.CipherMode = "already-readable";
        else {
            for (int i = 0; i < decoded.Length; i++) decoded[i] = (byte)(((decoded[i] - 228) & 255) ^ 40);
            if (!HasHeader(decoded)) throw new InvalidDataException("Ginza outer cipher/header mismatch");
            for (int i = 0; i < decoded.Length; i++)
                if ((byte)(((decoded[i] ^ 40) + 228) & 255) != source[i]) throw new InvalidDataException("Round-trip failed");
            a.CipherMode = "ginza-xor40-add228-roundtrip-ok";
        }
        a.EditorBytes = decoded;
        a.Version = BitConverter.ToUInt32(decoded, 132);
        byte[] readable = (byte[])decoded.Clone();
        if (a.Version >= 0x200) {
            byte[] table = extension == ".cps" || extension == ".aps" ? piece : container;
            for (int i = 136; i < readable.Length; i++) readable[i] = table[readable[i]];
        }
        try {
            Reader r = new Reader(readable);
            switch (extension) {
                case ".cps": case ".aps": ParsePiece(a, r); break;
                case ".abf": ParseAbf(a, r); break;
                case ".abl": ParseAbl(a, r); break;
                default: throw new InvalidDataException("Unsupported linked format");
            }
            a.ParseStatus = "core-fields-and-materials-ok";
        } catch (InvalidDataException ex) { a.ParseStatus = "partial"; a.Warnings.Add(ex.Message); }
        ScanSerializedNames(a, readable);
        return a;
    }
}
'@
}

$gamePath = (Resolve-Path -LiteralPath $GameRoot).Path.TrimEnd('\')
$outPath = [IO.Path]::GetFullPath($OutputRoot).TrimEnd('\')
if ($outPath -eq $gamePath -or $outPath.StartsWith($gamePath + '\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Output must be outside the original game directory.'
}
if (Test-Path -LiteralPath $outPath) { throw 'Output already exists. Choose a new output directory; nothing will be overwritten.' }
$inputPath = Join-Path $gamePath 'Data\Skinobject'
$sources = @(Get-ChildItem -LiteralPath $inputPath -Recurse -File |
    Where-Object { $_.Extension.ToLowerInvariant() -in @('.cps', '.aps', '.abf', '.abl') } | Sort-Object FullName)
if ($sources.Count -eq 0) { throw 'No loose Skinobject files found.' }
$tableText = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $ByteCryptHeader).Path)
$containerTable = [GinzaLooseAssets]::InverseTable($tableText, 'ARRAY_CONTAINER_VAR1')
$pieceTable = [GinzaLooseAssets]::InverseTable($tableText, 'ARRAY_PIECE_VAR1')

# Metadata index restricted to dependency directories, excluding unrelated game data.
$scopes = @('Data\Skinobject', 'Data\Piece', 'Data\Skin', 'Data\Skeleton', 'Data\Animation', 'Data\Effect', 'Textures')
$assetIndex = @{}
$archiveManifest = New-Object 'System.Collections.Generic.List[object]'
function Add-Asset($scope, $name, $path, $storage, $entry) {
    $leaf = [IO.Path]::GetFileName($name.Replace('/', '\'))
    $asset = [pscustomobject]@{ Scope = $scope; Name = $name; Path = $path; Storage = $storage; Entry = $entry }
    foreach ($key in @(($scope + '|' + $leaf).ToLowerInvariant(), ($scope + '|stem|' + [IO.Path]::GetFileNameWithoutExtension($leaf)).ToLowerInvariant())) {
        if (-not $assetIndex.ContainsKey($key)) { $assetIndex[$key] = New-Object 'System.Collections.Generic.List[object]' }
        $assetIndex[$key].Add($asset)
    }
}
foreach ($scope in $scopes) {
    $folder = Join-Path $gamePath $scope
    if (-not (Test-Path -LiteralPath $folder -PathType Container)) { continue }
    foreach ($file in Get-ChildItem -LiteralPath $folder -Recurse -File) {
        if ($file.Extension -ieq '.rcc') {
            $archive = $null
            try {
                $archive = [IO.Compression.ZipFile]::OpenRead($file.FullName)
                foreach ($entry in $archive.Entries) {
                    if ($entry.Name) { Add-Asset $scope $entry.FullName $file.FullName 'rcc-not-extracted' $entry.FullName }
                }
                $archiveManifest.Add([pscustomobject]@{ Path = $file.FullName; Entries = $archive.Entries.Count; Status = 'names-only'; SHA256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash })
            } catch {
                $archiveManifest.Add([pscustomobject]@{ Path = $file.FullName; Entries = 0; Status = ('index-error: ' + $_.Exception.Message); SHA256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash })
            } finally { if ($null -ne $archive) { $archive.Dispose() } }
        } else { Add-Asset $scope $file.Name $file.FullName 'loose' '' }
    }
}

function Resolve-Asset($reference) {
    $name = [IO.Path]::GetFileName($reference.Name.Replace('/', '\'))
    $names = @($name)
    switch ($reference.Role) {
        'skin' { $search = @('Data\Skin'); $names = @([IO.Path]::ChangeExtension($name, '.mxf'), $name) }
        'skeleton' { $search = @('Data\Skeleton'); $names = @([IO.Path]::ChangeExtension($name, '.mxf'), $name) }
        'animation' { $search = @('Data\Animation'); $names = @([IO.Path]::ChangeExtension($name, '.bin'), $name) }
        'texture' { $search = @('Textures'); $names = @([IO.Path]::ChangeExtension($name, '.mtf'), $name) }
        'effect' { $search = @('Data\Effect') }
        { $_ -in @('piece', 'mask-piece', 'abf', 'skinobject') } { $search = @('Data\Skinobject', 'Data\Piece') }
        default { $search = $scopes }
    }
    # Return all exact/extension-alias matches and flag the preference separately.
    $seenMatches = @{}
    $rank = 0
    foreach ($candidate in $names | Select-Object -Unique) {
        foreach ($scope in $search) {
            $key = ($scope + '|' + $candidate).ToLowerInvariant()
            if ($assetIndex.ContainsKey($key)) {
                foreach ($asset in $assetIndex[$key]) {
                    $id = $asset.Path + '::' + $asset.Entry
                    if ($seenMatches.ContainsKey($id)) { continue }
                    $seenMatches[$id] = $true
                    [pscustomobject]@{ Asset = $asset; Match = $(if ($candidate -ieq $name) { 'exact-name' } else { 'loader-extension-alias' }); Priority = $rank }
                }
            }
        }
        $rank++
    }
    if ($seenMatches.Count -eq 0 -and $reference.Role -in @('skin', 'skeleton', 'texture')) {
        foreach ($scope in $search) {
            $key = ($scope + '|stem|' + [IO.Path]::GetFileNameWithoutExtension($name)).ToLowerInvariant()
            if ($assetIndex.ContainsKey($key)) {
                foreach ($asset in $assetIndex[$key]) {
                    [pscustomobject]@{ Asset = $asset; Match = 'loader-stem-fallback'; Priority = $rank }
                }
            }
        }
    }
}

[void](New-Item -ItemType Directory -Path (Join-Path $outPath 'Data\Skinobject'))
$decodedManifest = New-Object 'System.Collections.Generic.List[object]'
$linkRows = New-Object 'System.Collections.Generic.List[object]'
$queue = New-Object 'System.Collections.Generic.Queue[object]'
$seenSources = @{}
foreach ($source in $sources) { $queue.Enqueue([pscustomobject]@{ Path = $source.FullName; Decode = $true }) }
while ($queue.Count -gt 0) {
    $task = $queue.Dequeue()
    if ($seenSources.ContainsKey($task.Path)) { continue }
    $seenSources[$task.Path] = $true
    $bytes = [IO.File]::ReadAllBytes($task.Path)
    $originalHash = [GinzaLooseAssets]::Hash($bytes)
    $extension = [IO.Path]::GetExtension($task.Path).ToLowerInvariant()
    $analysis = [GinzaLooseAssets]::Analyze($bytes, $extension, $containerTable, $pieceTable)
    $outputFile = ''
    if ($task.Decode) {
        $relative = $task.Path.Substring($inputPath.Length).TrimStart('\')
        $outputFile = Join-Path (Join-Path $outPath 'Data\Skinobject') $relative
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($outputFile))
        [GinzaLooseAssets]::WriteNew($outputFile, $analysis.EditorBytes)
        if ([GinzaLooseAssets]::Hash([IO.File]::ReadAllBytes($outputFile)) -ne [GinzaLooseAssets]::Hash($analysis.EditorBytes)) { throw 'Output read-back mismatch' }
    }
    if ((Get-FileHash -LiteralPath $task.Path -Algorithm SHA256).Hash -ne $originalHash) { throw 'Original changed during extraction' }
    $decodedManifest.Add([pscustomobject]@{
        Source = $task.Path; Output = $outputFile; Bytes = $bytes.Length; Version = ('0x{0:X4}' -f $analysis.Version)
        Cipher = $analysis.CipherMode; Parse = $analysis.ParseStatus; MeshName = $analysis.MeshName; BoneName = $analysis.BoneName
        References = $analysis.References.Count; Warnings = ($analysis.Warnings -join '; ')
        OriginalSHA256 = $originalHash; OutputSHA256 = [GinzaLooseAssets]::Hash($analysis.EditorBytes)
        OriginalUnchanged = $true; InnerPayload = 'native-BYTECRYPT-preserved'
    })
    foreach ($reference in $analysis.References) {
        $matches = @(Resolve-Asset $reference)
        if ($matches.Count -eq 0) {
            $linkRows.Add([pscustomobject]@{ Source = $task.Path; Role = $reference.Role; Reference = $reference.Name; Evidence = $reference.Evidence; Offset = $reference.Offset; Status = 'not-found'; Match = ''; Priority = ''; Path = ''; ArchiveEntry = '' })
        } else {
            foreach ($match in $matches) {
                $asset = $match.Asset
                $linkRows.Add([pscustomobject]@{ Source = $task.Path; Role = $reference.Role; Reference = $reference.Name; Evidence = $reference.Evidence; Offset = $reference.Offset; Status = $asset.Storage; Match = $match.Match; Priority = $match.Priority; Path = $asset.Path; ArchiveEntry = $asset.Entry })
                if ($asset.Storage -eq 'loose' -and [IO.Path]::GetExtension($asset.Path).ToLowerInvariant() -in @('.cps', '.aps', '.abf', '.abl')) {
                    $queue.Enqueue([pscustomobject]@{ Path = $asset.Path; Decode = $false })
                }
            }
        }
    }
}
foreach ($archive in $archiveManifest) {
    if ((Get-FileHash -LiteralPath $archive.Path -Algorithm SHA256).Hash -ne $archive.SHA256) { throw 'Archive changed during metadata lookup' }
}
$decodedManifest | Export-Csv -LiteralPath (Join-Path $outPath 'decoded-manifest.csv') -NoTypeInformation -Encoding UTF8
$linkRows | Export-Csv -LiteralPath (Join-Path $outPath 'linked-files.csv') -NoTypeInformation -Encoding UTF8
$archiveManifest | Export-Csv -LiteralPath (Join-Path $outPath 'archive-index-checks.csv') -NoTypeInformation -Encoding UTF8
$packedOnly = @($linkRows | Group-Object Source,Role,Reference | Where-Object {
    @($_.Group | Where-Object { $_.Status -eq 'loose' }).Count -eq 0 -and
    @($_.Group | Where-Object { $_.Status -eq 'rcc-not-extracted' }).Count -gt 0
} | ForEach-Object { $_.Group | Where-Object { $_.Status -eq 'rcc-not-extracted' } })
$externalFiles = @($linkRows | Where-Object { $_.Status -eq 'loose' -and -not $_.Path.StartsWith($inputPath + '\', [StringComparison]::OrdinalIgnoreCase) } | Select-Object -ExpandProperty Path -Unique)
$externalAssetRows = @($linkRows | Where-Object { $_.Status -eq 'loose' -and -not $_.Path.StartsWith($inputPath + '\', [StringComparison]::OrdinalIgnoreCase) } | Group-Object Path | ForEach-Object {
    [pscustomobject]@{ Path = $_.Name; Roles = (($_.Group.Role | Select-Object -Unique) -join '; '); ReferencedNames = (($_.Group.Reference | Select-Object -Unique) -join '; '); ReferencedBy = (($_.Group.Source | Select-Object -Unique) -join '; ') }
})
$externalAssetRows | Export-Csv -LiteralPath (Join-Path $outPath 'external-assets.csv') -NoTypeInformation -Encoding UTF8
$report = [pscustomobject]@{
    GameRoot = $gamePath; OutputRoot = $outPath; CreatedUtc = [DateTime]::UtcNow.ToString('o')
    LooseDecoded = @($decodedManifest | Where-Object Output).Count
    CoreParsed = @($decodedManifest | Where-Object { $_.Parse -eq 'core-fields-and-materials-ok' }).Count
    PartialParsed = @($decodedManifest | Where-Object { $_.Parse -eq 'partial' }).Count
    Relationships = $linkRows.Count
    UniqueLooseDependencies = @($linkRows | Where-Object { $_.Status -eq 'loose' } | Select-Object -ExpandProperty Path -Unique).Count
    UniqueExternalLooseDependencies = $externalFiles.Count
    PackedReferences = @($linkRows | Where-Object { $_.Status -eq 'rcc-not-extracted' }).Count
    PackedOnlyRelationships = $packedOnly.Count
    UnresolvedReferences = @($linkRows | Where-Object { $_.Status -eq 'not-found' }).Count
    ArchivesExtracted = 0; OriginalsUnchanged = $true; EditorOrGameTested = $false
    Limitations = @('RCC contents not read or extracted; packed dependencies not traversed.', 'Core loader fields parsed; remaining embedded effect references use a length-prefixed filename scan.', 'Linked mesh, skeleton, animation and texture files are located only, not copied or decrypted. Embedded references inside linked MXF/BIN/EGP files have not been fully traced.', 'Output preserves native inner BYTECRYPT. No full editor/render compatibility test performed.')
    Files = $decodedManifest.ToArray(); Links = $linkRows.ToArray(); Archives = $archiveManifest.ToArray()
}
$report | ConvertTo-Json -Depth 7 | Out-File -LiteralPath (Join-Path $outPath 'report.json') -Encoding UTF8
$report | Select-Object GameRoot,OutputRoot,LooseDecoded,CoreParsed,PartialParsed,Relationships,UniqueLooseDependencies,PackedReferences,UnresolvedReferences,ArchivesExtracted,OriginalsUnchanged,EditorOrGameTested

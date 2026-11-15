param(
    [string]$SkinobjectRoot='F:\Ran Refresh\Refresh Ran 150\Data\Skinobject',
    [string]$PackageRoot=('D:\srcuf\_Decoded\RefreshDragonSword-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version 2
$toolsRoot=Split-Path -Parent $MyInvocation.MyCommand.Path
# Reuse the existing verified decoder/parser only, without its folder traversal.
$decoder=[IO.File]::ReadAllText((Join-Path $toolsRoot 'DecodeGinzaLooseSkinobject.ps1'))
$start=$decoder.IndexOf('Add-Type -AssemblyName System.IO.Compression.FileSystem',[StringComparison]::Ordinal)
$end=$decoder.IndexOf('$gamePath =',[StringComparison]::Ordinal)
if($start -lt 0 -or $end -le $start){throw 'Decoder boundary not found'}
Invoke-Expression $decoder.Substring($start,$end-$start)
$tableText=[IO.File]::ReadAllText((Join-Path $toolsRoot '..\Lib_Engine\Common\ByteCryptDefVer1.h'))
$containerTable=[GinzaLooseAssets]::InverseTable($tableText,'ARRAY_CONTAINER_VAR1')
$pieceTable=[GinzaLooseAssets]::InverseTable($tableText,'ARRAY_PIECE_VAR1')
$root=(Resolve-Path -LiteralPath $SkinobjectRoot).Path
$package=[IO.Path]::GetFullPath($PackageRoot)
if(Test-Path -LiteralPath $package){throw 'Package exists; choose a new path'}
if($package.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase) -or $package -eq $root){throw 'Backup must be outside source folder'}
$items=@()
foreach($name in @('w_sohot_danlnw_daragon_sword01.cps','w_sohot_danlnw_daragon_sword02.cps')){
    $target=Join-Path $root $name
    $raw=[IO.File]::ReadAllBytes($target)
    $analysis=[GinzaLooseAssets]::Analyze($raw,'.cps',$containerTable,$pieceTable)
    if($analysis.ParseStatus -ne 'core-fields-and-materials-ok'){throw ('Piece parse failed: '+$name+' '+($analysis.Warnings -join '; '))}
    $items += [pscustomobject]@{Name=$name;Target=$target;Raw=$raw;Analysis=$analysis;SourceHash=[GinzaLooseAssets]::Hash($raw);OutputHash=[GinzaLooseAssets]::Hash($analysis.EditorBytes)}
}
[IO.Directory]::CreateDirectory((Join-Path $package 'Before')) | Out-Null
[IO.Directory]::CreateDirectory((Join-Path $package 'Decoded')) | Out-Null
foreach($item in $items){
    [GinzaLooseAssets]::WriteNew((Join-Path (Join-Path $package 'Before') $item.Name),$item.Raw)
    [GinzaLooseAssets]::WriteNew((Join-Path (Join-Path $package 'Decoded') $item.Name),$item.Analysis.EditorBytes)
    if((Get-FileHash -LiteralPath (Join-Path (Join-Path $package 'Before') $item.Name)).Hash -ne $item.SourceHash){throw 'Backup hash mismatch'}
    if((Get-FileHash -LiteralPath (Join-Path (Join-Path $package 'Decoded') $item.Name)).Hash -ne $item.OutputHash){throw 'Decoded stage hash mismatch'}
}
# Acquire both targets before replacing either; never close a game/editor process.
$locks=@()
try{
    foreach($item in $items){
        if((Get-FileHash -LiteralPath $item.Target).Hash -ne $item.SourceHash){throw 'Source changed since inspection'}
        $locks += [IO.File]::Open($item.Target,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    }
    for($index=0;$index -lt $items.Count;$index++){
        $stream=$locks[$index]
        $current=New-Object byte[] $stream.Length
        $offset=0
        while($offset -lt $current.Length){$read=$stream.Read($current,$offset,$current.Length-$offset);if($read -eq 0){throw 'Unexpected EOF'};$offset += $read}
        if([GinzaLooseAssets]::Hash($current) -ne $items[$index].SourceHash){throw 'Locked source changed'}
    }
    for($index=0;$index -lt $items.Count;$index++){
        $bytes=$items[$index].Analysis.EditorBytes
        $locks[$index].Position=0
        $locks[$index].Write($bytes,0,$bytes.Length)
        $locks[$index].SetLength($bytes.Length)
        $locks[$index].Flush($true)
    }
}finally{foreach($stream in $locks){$stream.Dispose()}}
$rows=@()
foreach($item in $items){
    if((Get-FileHash -LiteralPath $item.Target).Hash -ne $item.OutputHash){throw 'Installed hash mismatch'}
    $rows += [pscustomobject]@{
        Target=$item.Target;Backup=(Join-Path (Join-Path $package 'Before') $item.Name)
        Bytes=$item.Raw.Length;Cipher=$item.Analysis.CipherMode;Version=('0x{0:X4}' -f $item.Analysis.Version)
        Parse=$item.Analysis.ParseStatus;MeshName=$item.Analysis.MeshName
        SourceSHA256=$item.SourceHash;OutputSHA256=$item.OutputHash
        References=$item.Analysis.References;Warnings=$item.Analysis.Warnings
    }
}
$report=[pscustomobject]@{PackageRoot=$package;InnerPayload='native-BYTECRYPT-preserved';EditorOrGameTested=$false;Files=$rows}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $package 'report.json') -Encoding utf8
$rows | Select-Object Target,Bytes,Cipher,Version,Parse,MeshName | Format-List
Write-Output ('BACKUP AND REPORT: '+$package)

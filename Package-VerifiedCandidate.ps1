#requires -Version 7.0
param([ValidatePattern('^[A-Za-z0-9][A-Za-z0-9-]{0,63}$')][string]$CandidateName='Candidate',
    [ValidatePattern('^[A-Za-z0-9][A-Za-z0-9-]{0,95}\.zip$')][string]$ArchiveName='RanOnline-Reconstructed-20261024-01.zip')
$ErrorActionPreference='Stop'
$base='F:\srcuf64bit'
if([IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\') -ne $base){throw 'F-only packaging'}
$candidate=Join-Path $base $CandidateName
$zip=Join-Path $base $ArchiveName
if(Test-Path -LiteralPath $zip){throw 'Archive already exists; refusing overwrite'}
$paths=@(Get-ChildItem -LiteralPath $candidate | ForEach-Object {$_.FullName})
foreach($required in @('Server-x64','Client-x86','README.txt','candidate-manifest.json','DependencyReports')){
    if(-not(Test-Path -LiteralPath (Join-Path $candidate $required))){throw "Required candidate artifact missing: $required"}
}
Compress-Archive -LiteralPath $paths -DestinationPath $zip -CompressionLevel Optimal
$archive=[IO.Compression.ZipFile]::OpenRead($zip)
$checked=0
try{
  foreach($entry in $archive.Entries){
    if($entry.FullName.EndsWith('/')){continue}
    $path=[IO.Path]::GetFullPath((Join-Path $candidate $entry.FullName))
    if(-not $path.StartsWith($candidate+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Archive path escape'}
    $stream=$entry.Open()
    $sha=[Security.Cryptography.SHA256]::Create()
    try{$hash=[Convert]::ToHexString($sha.ComputeHash($stream))}finally{$sha.Dispose();$stream.Dispose()}
    if($hash -cne (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash){throw 'Archived bytes differ from candidate'}
    ++$checked
  }
}finally{$archive.Dispose()}
$expected=@(Get-ChildItem -LiteralPath $candidate -File -Recurse).Count
if($checked -ne $expected){throw 'Archive file count differs from candidate'}
$result=[ordered]@{Status='ARCHIVE_BYTES_VERIFIED';Archive=$zip;Files=$checked;Bytes=(Get-Item -LiteralPath $zip).Length;SHA256=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash;LiveIntegrationTested=$false}
$verificationName=if($CandidateName -eq 'Candidate'){'package-verification.json'}else{$CandidateName+'-package-verification.json'}
[IO.File]::WriteAllText((Join-Path $base $verificationName),($result|ConvertTo-Json),(New-Object Text.UTF8Encoding($false)))
$result | ConvertTo-Json

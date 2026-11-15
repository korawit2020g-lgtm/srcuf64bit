Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$base='F:\srcuf64bit'
$tree=$base
if([IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\') -ne $base){throw 'F-only verification entry'}
$stage=Get-Content -LiteralPath (Join-Path $base 'stage-manifest.json') -Raw | ConvertFrom-Json
$proofs=@($stage.SourceEvidenceChecks | Where-Object {$_.ExistedBeforeCopy -and $_.Before})
$proofResults=@(foreach($proof in $proofs){
  $item=Get-Item -LiteralPath $proof.SourcePath
  $hash=(Get-FileHash -LiteralPath $proof.SourcePath -Algorithm SHA256).Hash
  [pscustomobject]@{RelativePath=$proof.RelativePath;Bytes=$item.Length;SHA256=$hash;Unchanged=($item.Length -eq $proof.Before.Bytes -and $hash -ceq $proof.Before.SHA256)}
})
if(@($proofResults | Where-Object {-not $_.Unchanged}).Count){throw 'A recorded D: source proof has changed; review before handoff'}
$candidate=Join-Path $base 'Candidate'
$manifest=Get-Content -LiteralPath (Join-Path $candidate 'candidate-manifest.json') -Raw | ConvertFrom-Json
if($manifest.Status -ne 'CANDIDATE_STATIC_IMPORTS_ONLY' -or @($manifest.Missing).Count){throw 'Candidate is not complete for static import checks'}
$verified=@(foreach($file in $manifest.Files){
  $path=Join-Path (Join-Path $candidate $file.Group) $file.Name
  $hash=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
  if($hash -cne $file.SHA256){throw "Candidate file changed: $path"}
  [pscustomobject]@{Group=$file.Group;Name=$file.Name;Architecture=$file.Architecture;SHA256=$hash;Bytes=$file.Bytes}
})
$exe=@($verified | Where-Object {$_.Name -like '*.exe'})
if($exe.Count -ne 5){throw 'Expected four servers plus MiniA'}
$serverLog=Join-Path $base 'build-logs\verified-entry-20261024T0329128433013Z\build-results.json'
$clientLog=Join-Path $base 'build-logs\verified-entry-20261024T0329230415747Z\build-results.json'
$builds=@((Get-Content -LiteralPath $serverLog -Raw | ConvertFrom-Json),(Get-Content -LiteralPath $clientLog -Raw | ConvertFrom-Json))
if(@($builds | Where-Object {$_.ExitCode -ne 0}).Count){throw 'Final build exit code not zero'}
$dumpbin='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717\bin\Hostx64\x64\dumpbin.exe'
$library=Join-Path $tree '_Build\x64\Release\Lib_Network\Lib_Network.lib'
$badGG=@(& $dumpbin /symbols $library | Select-String -Pattern 'UNDEF.*CCSAuth2')
if($LASTEXITCODE -ne 0 -or $badGG.Count){throw 'Unexpected legacy x86 GameGuard class reference in x64 Network library'}
$report=[ordered]@{
  Status='RECONSTRUCTED_BUILD_AND_STATIC_CANDIDATE_VERIFIED_NOT_LIVE_TESTED'
  VerifiedUTC=[DateTime]::UtcNow.ToString('o',[Globalization.CultureInfo]::InvariantCulture)
  SourceTree=$tree;Candidate=$candidate;Builds=$builds
  RecordedSourceDProofCount=$proofResults.Count;RecordedSourceDProofsAllUnchanged=$true;SourceDProofs=$proofResults
  CandidateFileCount=$verified.Count;CandidateFiles=$verified;ExecutableCount=$exe.Count
  StaticImportEdges=@($manifest.DependencyEdges).Count;MissingStaticImports=@($manifest.Missing).Count
  X64NetworkUndefinedCCSAuth2=0
  IndependentHistoricalBodyAndMirrorVerified=$false;DeletedOriginalTreeComplete=$false
  LiveGameTested=$false;LiveSQLTested=$false;DeploymentPerformed=$false;WinFRInterrupted=$false
}
$out=Join-Path $base 'handoff-verification.json'
[IO.File]::WriteAllText($out,($report | ConvertTo-Json -Depth 10),(New-Object Text.UTF8Encoding($false)))
Write-Output "HANDOFF_VERIFIED EXE=$($exe.Count) FILES=$($verified.Count) D_PROOFS=$($proofResults.Count) MISSING_IMPORTS=0 UNDEFINED_X64_CCSAUTH2=0"
Write-Output $out

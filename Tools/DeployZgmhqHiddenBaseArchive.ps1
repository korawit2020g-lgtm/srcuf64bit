param([string]$PackageRoot='D:\srcuf\_Package\ZgmhqHiddenBase-20261015')
$ErrorActionPreference='Stop'
$report=Get-Content -LiteralPath (Join-Path $PackageRoot 'QA\archive-validation.json') -Raw | ConvertFrom-Json
foreach($pair in @(@($report.Source,$report.BeforeSHA256),@($report.Backup,$report.BeforeSHA256),@($report.Target,$report.AfterSHA256))) {
    if((Get-FileHash -LiteralPath $pair[0]).Hash -ne $pair[1]){throw ('Archive changed: '+$pair[0])}
}
$stream=[IO.File]::Open($report.Source,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
$writing=$false
try {
    $sha=[Security.Cryptography.SHA256]::Create()
    try{$hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','')}finally{$sha.Dispose()}
    if($hash -ne $report.BeforeSHA256){throw 'Locked archive changed'}
    $bytes=[IO.File]::ReadAllBytes($report.Target)
    $writing=$true
    $stream.Position=0
    $stream.Write($bytes,0,$bytes.Length)
    $stream.SetLength($bytes.Length)
    $stream.Flush($true)
    $stream.Position=0
    $sha=[Security.Cryptography.SHA256]::Create()
    try{$hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','')}finally{$sha.Dispose()}
    if($hash -ne $report.AfterSHA256){throw 'Installed archive readback mismatch'}
} catch {
    if($writing) {
        $bytes=[IO.File]::ReadAllBytes($report.Backup)
        $stream.Position=0
        $stream.Write($bytes,0,$bytes.Length)
        $stream.SetLength($bytes.Length)
        $stream.Flush($true)
    }
    throw
} finally {$stream.Dispose()}
[IO.File]::SetLastWriteTime($report.Source,[DateTime]::Now)
$manifestPath=Join-Path $PackageRoot 'deployment.json'
$manifest=Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$manifest.Targets += [pscustomobject]@{Target=$report.Source;Source=$report.Target;Backup=$report.Backup;BeforeSHA256=$report.BeforeSHA256;AfterSHA256=$report.AfterSHA256}
$manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $manifestPath -Encoding utf8
Write-Output ('INSTALLED AND VERIFIED: '+$report.Source)

param([string]$PackageRoot='D:\srcuf\_Package\ZgmhqHiddenBase-20261015')
$ErrorActionPreference='Stop'
$gameRoot='F:\Ran Refresh\Refresh Ran 150'
$buildLog=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build-MiniA.log'))
if($buildLog -notmatch '0 Error\(s\)' -or $buildLog -notmatch 'Build succeeded\.') { throw 'Successful client build not confirmed' }
$asset=Get-Content -LiteralPath (Join-Path $PackageRoot 'QA\asset-validation.json') -Raw | ConvertFrom-Json
$plan=@()
foreach($relative in @('MiniA.exe','Data\Skinobject\ryg_eff_zgmhq.aps')) {
    $target=Join-Path $gameRoot $relative
    $source=Join-Path $PackageRoot ('Client\'+$relative)
    $backup=Join-Path $PackageRoot ('Before\Deployment\'+$relative)
    if(Test-Path -LiteralPath $backup){throw 'Deployment backup already exists'}
    if(-not(Test-Path -LiteralPath $source)){throw ('Missing staged file: '+$source)}
    $before=(Get-FileHash -LiteralPath $target).Hash
    if($relative -like '*.aps' -and $before -ne $asset.Before.NativeSHA256){throw 'Live APS changed after inspection'}
    New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
    Copy-Item -LiteralPath $target -Destination $backup
    if((Get-FileHash -LiteralPath $backup).Hash -ne $before){throw 'Backup hash mismatch'}
    $plan += [pscustomobject]@{Target=$target;Source=$source;Backup=$backup;BeforeSHA256=$before;AfterSHA256=(Get-FileHash -LiteralPath $source).Hash}
}
foreach($name in @('m_ryg_eff_zgmhq.abl','w_ryg_eff_zgmhq.abl','ryg_eff_zgmhq.abf')) {
    if((Get-FileHash -LiteralPath (Join-Path $gameRoot ('Data\Skinobject\'+$name))).Hash -ne
       (Get-FileHash -LiteralPath (Join-Path $PackageRoot ('Before\Data\'+$name))).Hash){throw ('Attachment data changed: '+$name)}
}
$streams=@()
$writing=$false
try {
    # Exclusive handles reject an in-use client or asset. Never stop a process.
    foreach($item in $plan){$streams += [IO.File]::Open($item.Target,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)}
    for($i=0;$i -lt $streams.Count;$i++) {
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($streams[$i])).Replace('-','')}finally{$sha.Dispose()}
        if($hash -ne $plan[$i].BeforeSHA256){throw 'Locked file changed before deployment'}
    }
    $writing=$true
    for($i=0;$i -lt $streams.Count;$i++) {
        $bytes=[IO.File]::ReadAllBytes($plan[$i].Source)
        $streams[$i].Position=0
        $streams[$i].Write($bytes,0,$bytes.Length)
        $streams[$i].SetLength($bytes.Length)
        $streams[$i].Flush($true)
        $streams[$i].Position=0
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($streams[$i])).Replace('-','')}finally{$sha.Dispose()}
        if($hash -ne $plan[$i].AfterSHA256){throw 'Installed file readback mismatch'}
    }
} catch {
    if($writing) {
        for($i=0;$i -lt $streams.Count;$i++) {
            $bytes=[IO.File]::ReadAllBytes($plan[$i].Backup)
            $streams[$i].Position=0
            $streams[$i].Write($bytes,0,$bytes.Length)
            $streams[$i].SetLength($bytes.Length)
            $streams[$i].Flush($true)
        }
    }
    throw
} finally {foreach($stream in $streams){$stream.Dispose()}}
foreach($item in $plan){[IO.File]::SetLastWriteTime($item.Target,[DateTime]::Now)}
[pscustomobject]@{Status='installed-verified';Targets=$plan;ABLandABFModified=$false;RuntimeVisualTested=$false;ServerModified=$false} |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $PackageRoot 'deployment.json') -Encoding utf8
$plan | Select-Object Target,AfterSHA256 | Format-List

param([string]$PackageRoot='D:\srcuf\_Package\Aura53HiddenBaseV2-20261013')
$ErrorActionPreference='Stop'
$build=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build-MiniA-scoped.log'))
if($build -notmatch '7 succeeded, 0 failed' -or $build -match ' : (fatal )?error [A-Z]+\d+'){throw 'Scoped release build not confirmed'}
$processes=@(Get-CimInstance Win32_Process -Filter "Name='MiniA.exe' OR Name LIKE 'EditorSkin%' OR Name LIKE 'EditorEff%'")
if($processes.Count){$processes | Select-Object Name,ProcessId;throw 'Close game/editors first; no process stopped'}
$assets=Get-Content -LiteralPath (Join-Path $PackageRoot 'Assets\report.json') -Raw | ConvertFrom-Json
if($assets.Status -ne 'staged-not-installed' -or -not $assets.OriginalEffectPreserved -or -not $assets.ArchiveCRCTestPassed -or $assets.AfterPiece.Flag -ne 3){throw 'Asset stage not confirmed'}
$oldClientHash='4EB24334D32E8C1BC8AFC2E12C503646D437CE0FB9A4867BAB3E4D1DEE16C505'
$client=Join-Path $PackageRoot 'Client\MiniA.exe'
$clientHash=(Get-FileHash -LiteralPath $client).Hash
if($clientHash -eq $oldClientHash){throw 'Client not rebuilt'}
$expectedTargets=@(
    'F:\Ran Refresh\Refresh Ran 150\Data\Skinobject\jv_ran_aura53.aps',
    'F:\Ran Refresh\RAN REFRESH\Data\Skinobject\skinobject.rcc',
    'F:\Ran Refresh\Refresh Ran 150\MiniA.exe',
    'F:\Ran Refresh\RAN REFRESH\MiniA.exe'
)
$plan=@($assets.Files)
foreach($root in @('F:\Ran Refresh\Refresh Ran 150','F:\Ran Refresh\RAN REFRESH')){
    $target=Join-Path $root 'MiniA.exe'
    if((Get-FileHash -LiteralPath $target).Hash -ne $oldClientHash){throw 'Existing EXE differs from inspected version'}
    $backup=Join-Path $PackageRoot ('Before\Deployment\'+(Split-Path -Leaf $root)+'\MiniA.exe')
    if(Test-Path -LiteralPath $backup){throw 'EXE backup already exists'}
    New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
    [IO.File]::Copy($target,$backup,$false)
    $plan += [pscustomobject]@{Target=$target;Backup=$backup;Stage=$client;BeforeSHA256=$oldClientHash;AfterSHA256=$clientHash}
}
if($plan.Count -ne 4){throw 'Unexpected deployment count'}
$streams=@()
$writing=$false
try{
    for($index=0;$index -lt $plan.Count;$index++){
        $item=$plan[$index]
        if($item.Target -cne $expectedTargets[$index] -or (Get-Item -LiteralPath $item.Target).FullName -cne $expectedTargets[$index]){throw 'Unexpected resolved target'}
        if((Get-FileHash -LiteralPath $item.Target).Hash -ne $item.BeforeSHA256 -or (Get-FileHash -LiteralPath $item.Backup).Hash -ne $item.BeforeSHA256 -or (Get-FileHash -LiteralPath $item.Stage).Hash -ne $item.AfterSHA256){throw 'Source/backup/stage changed'}
        $streams += [IO.File]::Open($item.Target,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    }
    for($index=0;$index -lt $plan.Count;$index++){
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$lockedHash=[BitConverter]::ToString($sha.ComputeHash($streams[$index])).Replace('-','')}finally{$sha.Dispose()}
        if($lockedHash -ne $plan[$index].BeforeSHA256){throw 'Locked source changed'}
    }
    $writing=$true
    for($index=0;$index -lt $plan.Count;$index++){
        $bytes=[IO.File]::ReadAllBytes($plan[$index].Stage)
        $streams[$index].Position=0
        $streams[$index].Write($bytes,0,$bytes.Length)
        $streams[$index].SetLength($bytes.Length)
        $streams[$index].Flush($true)
        $streams[$index].Position=0
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$installedHash=[BitConverter]::ToString($sha.ComputeHash($streams[$index])).Replace('-','')}finally{$sha.Dispose()}
        if($installedHash -ne $plan[$index].AfterSHA256){throw 'Installed readback hash mismatch'}
    }
}catch{
    if($writing){
        for($index=0;$index -lt $streams.Count;$index++){
            $bytes=[IO.File]::ReadAllBytes($plan[$index].Backup)
            $streams[$index].Position=0
            $streams[$index].Write($bytes,0,$bytes.Length)
            $streams[$index].SetLength($bytes.Length)
            $streams[$index].Flush($true)
        }
        Write-Output 'Restored all targets from backups after installation failure.'
    }
    throw
}finally{foreach($stream in $streams){$stream.Dispose()}}
foreach($item in $plan){Write-Output ('INSTALLED AND VERIFIED: '+$item.Target)}
[pscustomobject]@{Status='installed-verified';ClientSHA256=$clientHash;Files=$plan;AssetReport=$assets;GameLaunched=$false;EditorBuilt=$false;DatabaseChanged=$false} |
    ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $PackageRoot 'deployment.json') -Encoding utf8

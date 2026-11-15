param([string]$PackageRoot='D:\srcuf\_Package\RefreshBrandMTF-20261013')
$ErrorActionPreference='Stop'
$report=Get-Content -LiteralPath (Join-Path $PackageRoot 'report.json') -Raw | ConvertFrom-Json
$qa=Get-Content -LiteralPath (Join-Path $PackageRoot 'QA\validation.json') -Raw | ConvertFrom-Json
if($report.Encoded -ne 13 -or $report.Mapped -ne 10 -or $qa.Status -ne 'passed' -or $qa.Files -ne 13 -or -not $qa.ProductionDecrypt){throw 'MTF staging/QA not confirmed'}
if(@(Get-CimInstance Win32_Process -Filter "Name='MiniA.exe'").Count){throw 'Close MiniA first; no process stopped'}
$folder='F:\Ran Refresh\RAN REFRESH\Textures\Gui'
$allowed=@('telporta.mtf','telportb.mtf','telportc.mtf','telportd.mtf','telporte.mtf','telportf.mtf','telportg.mtf','telporth.mtf','streamerm.mtf','streamerw.mtf')
$plan=@($report.Files | Where-Object Target)
if($plan.Count -ne 10 -or (@($plan.Target | Select-Object -Unique)).Count -ne 10){throw 'Unexpected target count'}
$streams=@()
$writing=$false
try{
    foreach($row in $plan){
        $name=Split-Path -Leaf $row.Target
        $expected=Join-Path $folder $name
        if($name -notin $allowed -or $row.Target -cne $expected -or (Get-Item -LiteralPath $row.Target).FullName -cne $expected){throw 'Unexpected resolved target'}
        if((Get-FileHash -LiteralPath $row.Target).Hash -ne $row.BeforeSHA256 -or (Get-FileHash -LiteralPath $row.Backup).Hash -ne $row.BeforeSHA256 -or (Get-FileHash -LiteralPath $row.Stage).Hash -ne $row.AfterSHA256){throw 'Source/backup/stage changed'}
        $streams += [IO.File]::Open($row.Target,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    }
    for($index=0;$index -lt $plan.Count;$index++){
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($streams[$index])).Replace('-','')}finally{$sha.Dispose()}
        if($hash -ne $plan[$index].BeforeSHA256){throw 'Locked source changed'}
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
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($streams[$index])).Replace('-','')}finally{$sha.Dispose()}
        if($hash -ne $plan[$index].AfterSHA256){throw 'Installed readback mismatch'}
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
        Write-Output 'Restored all texture targets from backups after failure.'
    }
    throw
}finally{foreach($stream in $streams){$stream.Dispose()}}
foreach($row in $plan){Write-Output ('INSTALLED AND VERIFIED: '+$row.Target)}
[pscustomobject]@{Status='10-installed-3-awaiting-filenames';GameRoot=$report.GameRoot;Installed=10;Pending=3;Targets=$plan;Unmapped=@($report.Files | Where-Object {-not $_.Target});OriginalBackupsVerified=$true;ExeModified=$false;RCCModified=$false;GameLaunched=$false;VisualGameTested=$false} |
    ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $PackageRoot 'deployment.json') -Encoding utf8

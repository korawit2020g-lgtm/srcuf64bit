param([string]$PackageRoot='D:\srcuf\_Package\Aura53HiddenBase-20261013')
$ErrorActionPreference='Stop'
$report=Get-Content -LiteralPath (Join-Path $PackageRoot 'report.json') -Raw | ConvertFrom-Json
if($report.Status -ne 'staged-not-installed' -or -not $report.ArchiveCRCTestPassed -or -not $report.OriginalEffectPreserved){throw 'Stage not verified'}
$taskProcesses=@(Get-CimInstance Win32_Process -Filter "Name='MiniA.exe' OR Name LIKE 'EditorSkin%' OR Name LIKE 'EditorEff%'")
if($taskProcesses.Count){$taskProcesses | Select-Object Name,ProcessId;throw 'Close game/asset editors first; no process stopped'}
$expectedTargets=@(
    'F:\Ran Refresh\Refresh Ran 150\Data\Skinobject\jv_ran_aura53.aps',
    'F:\Ran Refresh\RAN REFRESH\Data\Skinobject\skinobject.rcc'
)
if($report.Files.Count -ne 2){throw 'Unexpected target count'}
$streams=@()
try{
    for($index=0;$index -lt 2;$index++){
        $file=$report.Files[$index]
        if($file.Target -cne $expectedTargets[$index] -or (Get-Item -LiteralPath $file.Target).FullName -cne $expectedTargets[$index]){throw 'Unexpected resolved target'}
        if((Get-FileHash -LiteralPath $file.Target).Hash -ne $file.BeforeSHA256 -or (Get-FileHash -LiteralPath $file.Backup).Hash -ne $file.BeforeSHA256 -or (Get-FileHash -LiteralPath $file.Stage).Hash -ne $file.AfterSHA256){throw 'Source/backup/stage hash changed'}
        $streams += [IO.File]::Open($file.Target,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    }
    # Both targets are exclusively locked before either is changed.
    for($index=0;$index -lt 2;$index++){
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$lockedHash=[BitConverter]::ToString($sha.ComputeHash($streams[$index])).Replace('-','')}finally{$sha.Dispose()}
        if($lockedHash -ne $report.Files[$index].BeforeSHA256){throw 'Locked source changed'}
    }
    for($index=0;$index -lt 2;$index++){
        $bytes=[IO.File]::ReadAllBytes($report.Files[$index].Stage)
        $streams[$index].Position=0
        $streams[$index].Write($bytes,0,$bytes.Length)
        $streams[$index].SetLength($bytes.Length)
        $streams[$index].Flush($true)
    }
}finally{foreach($stream in $streams){$stream.Dispose()}}
foreach($file in $report.Files){
    if((Get-FileHash -LiteralPath $file.Target).Hash -ne $file.AfterSHA256){throw 'Installed hash mismatch'}
    Write-Output ('VERIFIED INSTALLED: '+$file.Target)
}
$report.Status='installed-verified'
$report | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $PackageRoot 'deployment.json') -Encoding utf8

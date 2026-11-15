param([string]$PackageRoot='D:\srcuf\_Package\DataErrorLogging-20261012', [string]$BuildLogName='build-MiniA-retry.log')
# Explicitly authorized by the user for these two MiniA locations only.
$ErrorActionPreference='Stop'
$built='D:\srcuf\_Bin\Release\MiniA.exe'
$buildLog=Join-Path $PackageRoot $BuildLogName
$build=[IO.File]::ReadAllText($buildLog)
if($build -notmatch '7 succeeded, 0 failed' -or $build -match ' : (fatal )?error [A-Z]+\d+'){
    throw 'Full MiniA release build success has not been confirmed.'
}
$roots=@('F:\Ran Refresh\Refresh Ran 150','F:\Ran Refresh\RAN REFRESH')
$oldHash='5E2C2ED021E486AAAF0C722BECE6BF76BBA5209C4BD6C90828D6D06D076D06C4'
$newHash=(Get-FileHash -LiteralPath $built -Algorithm SHA256).Hash
if($newHash -eq $oldHash){throw 'Built EXE has not changed'}
$client=Join-Path $PackageRoot 'Client\MiniA.exe'
if(Test-Path -LiteralPath $client){throw 'Packaged client already exists'}
New-Item -ItemType Directory -Path (Split-Path -Parent $client) -Force | Out-Null
[IO.File]::Copy($built,$client,$false)
$targets=@()
foreach($root in $roots){
    $resolved=(Get-Item -LiteralPath $root).FullName
    if($resolved -cne $root){throw 'Resolved deployment root differs from authorized path'}
    $target=Join-Path $resolved 'MiniA.exe'
    if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $oldHash){
        throw "Target EXE changed since inspection: $target"
    }
    $label=if($root.EndsWith('Refresh Ran 150')){'RefreshRan150'}else{'RANREFRESH'}
    $backup=Join-Path $PackageRoot "Before\Deployment\$label\MiniA.exe"
    if(Test-Path -LiteralPath $backup){throw "Deployment backup already exists: $backup"}
    $targets += [pscustomobject]@{Root=$resolved;Target=$target;Backup=$backup;Label=$label}
}
# Stop before either replacement if a MiniA is running; never terminate games.
$running=@(Get-CimInstance Win32_Process -Filter "Name='MiniA.exe' OR Name='minia.exe'")
if($running.Count){throw 'MiniA is running. Close the game before deployment; no process was stopped.'}
foreach($item in $targets){
    New-Item -ItemType Directory -Path (Split-Path -Parent $item.Backup) -Force | Out-Null
    [IO.File]::Copy($item.Target,$item.Backup,$false)
    if((Get-FileHash -LiteralPath $item.Backup -Algorithm SHA256).Hash -ne $oldHash){throw 'Backup hash mismatch'}
}
$records=@()
$taskLocks=@()
try{
    # Acquire both EXE locks before modifying either file. Never stop processes.
    foreach($item in $targets){
        $taskLocks += [IO.File]::Open($item.Target,[IO.FileMode]::Open,[IO.FileAccess]::Write,[IO.FileShare]::None)
    }
    for($taskIndex=0;$taskIndex -lt $targets.Count;$taskIndex++){
        $taskDestination=$taskLocks[$taskIndex]
        $taskSourceStream=[IO.File]::OpenRead($client)
        try{$taskSourceStream.CopyTo($taskDestination);$taskDestination.SetLength($taskSourceStream.Length);$taskDestination.Flush($true)}
        finally{$taskSourceStream.Dispose()}
    }
}finally{
    foreach($taskLock in $taskLocks){$taskLock.Dispose()}
}
foreach($item in $targets){
    if((Get-FileHash -LiteralPath $item.Target -Algorithm SHA256).Hash -ne $newHash){throw 'Deployed EXE hash mismatch'}
    $logs=Join-Path $item.Root 'Data\ErrorLog'
    New-Item -ItemType Directory -Path $logs -Force | Out-Null
    $records += [pscustomobject]@{Target=$item.Target;Backup=$item.Backup;BeforeSHA256=$oldHash;AfterSHA256=$newHash;LogDirectory=$logs}
    Write-Output "DEPLOYED: $($item.Target)"
    Write-Output "ERROR LOGS: $logs"
}
$manifest=[pscustomobject]@{Client=$client;SHA256=$newHash;Deployed=$records;GameLaunched=$false;CrashSimulated=$false}
$manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $PackageRoot 'deployment.json') -Encoding utf8

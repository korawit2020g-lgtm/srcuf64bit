param([string]$PackageRoot='D:\srcuf\_Package\DocumentsTwoLogs-20261012')
# Continuation of the user's authorized deployment to both MiniA roots.
$ErrorActionPreference='Stop'
$build=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build-MiniA.log'))
if($build -notmatch '7 succeeded, 0 failed' -or $build -match ' : (fatal )?error [A-Z]+\d+'){throw 'Build not confirmed'}
$oldHash='B9CF17C33E973FC412EF3F5A571A5D0ECF7E27D85BD034E9ACE7132C839E73A8'
$client=Join-Path $PackageRoot 'Client\MiniA.exe'
$hash=(Get-FileHash -LiteralPath $client -Algorithm SHA256).Hash
if($hash -eq $oldHash){throw 'New client equals previous build'}
if(@(Get-CimInstance Win32_Process -Filter "Name='MiniA.exe' OR Name='minia.exe'").Count){
    throw 'Close every MiniA first. No process was stopped or EXE replaced.'
}
$documents=[Environment]::GetFolderPath([Environment+SpecialFolder]::MyDocuments)
if(-not $documents -or -not(Test-Path -LiteralPath $documents -PathType Container)){throw 'Documents unavailable'}
$roots=@('F:\Ran Refresh\Refresh Ran 150','F:\Ran Refresh\RAN REFRESH')
$plan=@()
foreach($root in $roots){
    if((Get-Item -LiteralPath $root).FullName -cne $root){throw 'Unexpected resolved target root'}
    $target=Join-Path $root 'MiniA.exe'
    if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $oldHash){throw 'Target changed since inspection'}
    $name=Split-Path -Leaf $root
    $backup=Join-Path $PackageRoot "Before\Deployment\$name\MiniA.exe"
    if(Test-Path -LiteralPath $backup){throw 'Backup already exists'}
    $logs=Join-Path (Join-Path $documents $name) 'ErrorLog'
    New-Item -ItemType Directory -Path $logs -Force | Out-Null
    New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
    [IO.File]::Copy($target,$backup,$false)
    if((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $oldHash){throw 'Backup hash mismatch'}
    $plan += [pscustomobject]@{Root=$root;Target=$target;Backup=$backup;DocumentsLogs=$logs;Name=$name}
}
$locks=@()
try{
    foreach($item in $plan){$locks += [IO.File]::Open($item.Target,[IO.FileMode]::Open,[IO.FileAccess]::Write,[IO.FileShare]::None)}
    for($index=0;$index -lt $plan.Count;$index++){
        $taskSourceStream=[IO.File]::OpenRead($client)
        try{$taskSourceStream.CopyTo($locks[$index]);$locks[$index].SetLength($taskSourceStream.Length);$locks[$index].Flush($true)}
        finally{$taskSourceStream.Dispose()}
    }
}finally{foreach($lock in $locks){$lock.Dispose()}}
$migrations=@()
foreach($item in $plan){
    if((Get-FileHash -LiteralPath $item.Target -Algorithm SHA256).Hash -ne $hash){throw 'Deployed hash mismatch'}
    foreach($mapping in @(
        @('ErrorCode.txt','ErrorCode.txt'),@('DebugSetErrorCode.txt','ErrorCode.txt'),
        @('ErrorFile.txt','ErrorFile.txt'),@('DebugSetErrorFile.txt','ErrorFile.txt')
    )){
        $source=Join-Path (Join-Path $item.Root 'Data\ErrorLog') $mapping[0]
        if(-not(Test-Path -LiteralPath $source -PathType Leaf)){continue}
        $bytes=[IO.File]::ReadAllBytes($source)
        if(-not $bytes.Length){continue}
        $destination=Join-Path $item.DocumentsLogs $mapping[1]
        $before=[byte[]]@()
        if(Test-Path -LiteralPath $destination){$before=[IO.File]::ReadAllBytes($destination)}
        # Do not duplicate a complete Data log already present in Documents.
        $enc=[Text.Encoding]::GetEncoding(28591)
        if($enc.GetString($before).Contains($enc.GetString($bytes))){continue}
        $backup=Join-Path $PackageRoot "Before\DocumentsLogs\$($item.Name)\$($mapping[1])"
        if(-not(Test-Path -LiteralPath $backup)){
            New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
            [IO.File]::WriteAllBytes($backup,$before)
        }
        $stream=[IO.File]::Open($destination,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read)
        try{
            $separator=[Text.Encoding]::ASCII.GetBytes([Environment]::NewLine+'--- Imported existing Data log: '+$mapping[0]+' ---'+[Environment]::NewLine)
            $stream.Write($separator,0,$separator.Length)
            $stream.Write($bytes,0,$bytes.Length)
            $stream.Flush($true)
        }finally{$stream.Dispose()}
        if(-not $enc.GetString([IO.File]::ReadAllBytes($destination)).Contains($enc.GetString($bytes))){throw 'Imported bytes missing'}
        $migrations += [pscustomobject]@{Source=$source;Destination=$destination;Bytes=$bytes.Length;OriginalRetained=$true}
    }
    Write-Output "DEPLOYED: $($item.Target)"
    Write-Output "TWO LOGS IN DOCUMENTS: $($item.DocumentsLogs)"
}
[pscustomobject]@{SHA256=$hash;Targets=$plan;ImportedLogs=$migrations;GameLaunched=$false;OldLogsDeleted=$false} |
    ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $PackageRoot 'deployment.json') -Encoding utf8

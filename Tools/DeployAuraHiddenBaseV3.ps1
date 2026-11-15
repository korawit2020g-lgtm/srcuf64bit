param([string]$PackageRoot='D:\srcuf\_Package\Aura53HiddenBaseV3-20261013')
$ErrorActionPreference='Stop'
$build=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build-MiniA.log'))
if($build -notmatch '7 succeeded, 0 failed' -or $build -match ' : (fatal )?error [A-Z]+\d+'){throw 'Release build not confirmed'}
if(@(Get-CimInstance Win32_Process -Filter "Name='MiniA.exe'").Count){throw 'Close MiniA first; no process stopped'}
$loose='F:\Ran Refresh\Refresh Ran 150\Data\Skinobject\jv_ran_aura53.aps'
$archive='F:\Ran Refresh\RAN REFRESH\Data\Skinobject\skinobject.rcc'
$assetHash='BF7135C26FDA404F2349B500A0BDF1D2DEB6D14D64F562CE266BCD330FC6AD11'
if((Get-FileHash -LiteralPath $loose).Hash -ne $assetHash){throw 'Current loose aura data differs from inspected V2'}
$archiveBefore=(Get-FileHash -LiteralPath $archive).Hash
& 'C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe' -c "import sys,zipfile;sys.path.insert(0,r'D:\srcuf\Tools');from InspectAuraPiece import inspect;data=zipfile.ZipFile(r'F:\Ran Refresh\RAN REFRESH\Data\Skinobject\skinobject.rcc').read('jv_ran_aura53.aps');result=inspect(data);assert result['NativeSHA256']=='BF7135C26FDA404F2349B500A0BDF1D2DEB6D14D64F562CE266BCD330FC6AD11' and result['Flag']==3;print('PASS current packed aura flag/name/body')"
if($LASTEXITCODE -ne 0){throw 'Current packed aura does not match V2'}
$expectedOld='F63CB016950B3A4FFAD30ED54309A4C5D277A759F22DECA5652F38B43C711154'
$client=Join-Path $PackageRoot 'Client\MiniA.exe'
$newHash=(Get-FileHash -LiteralPath $client).Hash
if($newHash -eq $expectedOld){throw 'New client equals prior release'}
$targets=@('F:\Ran Refresh\Refresh Ran 150\MiniA.exe','F:\Ran Refresh\RAN REFRESH\MiniA.exe')
$plan=@()
foreach($target in $targets){
    if((Get-Item -LiteralPath $target).FullName -cne $target -or (Get-FileHash -LiteralPath $target).Hash -ne $expectedOld){throw 'Existing client changed'}
    $name=Split-Path -Leaf (Split-Path -Parent $target)
    $backup=Join-Path $PackageRoot ('Before\Deployment\'+$name+'\MiniA.exe')
    if(Test-Path -LiteralPath $backup){throw 'Backup exists'}
    New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
    [IO.File]::Copy($target,$backup,$false)
    if((Get-FileHash -LiteralPath $backup).Hash -ne $expectedOld){throw 'Backup mismatch'}
    $plan += [pscustomobject]@{Target=$target;Backup=$backup;BeforeSHA256=$expectedOld;AfterSHA256=$newHash}
}
$streams=@()
$writing=$false
try{
    foreach($item in $plan){$streams += [IO.File]::Open($item.Target,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)}
    for($index=0;$index -lt 2;$index++){
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($streams[$index])).Replace('-','')}finally{$sha.Dispose()}
        if($hash -ne $expectedOld){throw 'Locked client changed'}
    }
    $writing=$true
    $bytes=[IO.File]::ReadAllBytes($client)
    for($index=0;$index -lt 2;$index++){
        $streams[$index].Position=0
        $streams[$index].Write($bytes,0,$bytes.Length)
        $streams[$index].SetLength($bytes.Length)
        $streams[$index].Flush($true)
        $streams[$index].Position=0
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($streams[$index])).Replace('-','')}finally{$sha.Dispose()}
        if($hash -ne $newHash){throw 'Installed readback mismatch'}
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
        Write-Output 'Restored both EXEs from backups after failure.'
    }
    throw
}finally{foreach($stream in $streams){$stream.Dispose()}}
if((Get-FileHash -LiteralPath $loose).Hash -ne $assetHash -or (Get-FileHash -LiteralPath $archive).Hash -ne $archiveBefore){throw 'Data changed externally during installation'}
foreach($item in $plan){Write-Output ('INSTALLED AND VERIFIED: '+$item.Target)}
[pscustomobject]@{Status='installed-verified';ClientSHA256=$newHash;Targets=$plan;LooseAuraSHA256=$assetHash;ArchiveSHA256=$archiveBefore;DataModified=$false;GameLaunched=$false;EditorBuilt=$false;DatabaseChanged=$false} |
    ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $PackageRoot 'deployment.json') -Encoding utf8

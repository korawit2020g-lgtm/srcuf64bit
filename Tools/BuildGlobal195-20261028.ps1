$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$logs=Join-Path $root 'build-logs\Global195-20261028-01'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
$oldTemp=$env:TEMP; $oldTmp=$env:TMP
$oldOptions=@{}
foreach($name in @('CL','_CL_','LINK','_LINK_')){
    $oldOptions[$name]=[Environment]::GetEnvironmentVariable($name,'Process')
    [Environment]::SetEnvironmentVariable($name,$null,'Process')
}
$results=@()
try{
    $env:TEMP=Join-Path $root 'build-temp'
    $env:TMP=$env:TEMP
    foreach($name in @('GameClient','ServerField','ServerAgent','ServerLogin','ServerSession')){
        $project=Join-Path $root ($name+'\'+$name+'.vcxproj')
        $log=Join-Path $logs ($name+'-Win32.log')
        & $msbuild $project /t:Build /p:Configuration=Release /p:Platform=Win32 ("/p:SolutionDir="+$root+'\') /p:VCToolsVersion=14.50.35717 ("/p:ForceImportBeforeCppTargets="+(Join-Path $root 'Tools\Global195LegacyWin32.targets')) /m:1 /nologo /verbosity:minimal *> $log
        $code=$LASTEXITCODE
        $results+=[pscustomobject]@{Target=$name;Platform='Win32';ExitCode=$code;Log=$log}
        if($code -ne 0){& rg -n -m 12 ': (fatal )?error ' $log;throw ('Failed '+$name)}
        Write-Output ('PASS '+$name+' Win32')
    }
}finally{
    $env:TEMP=$oldTemp; $env:TMP=$oldTmp
    foreach($name in $oldOptions.Keys){[Environment]::SetEnvironmentVariable($name,$oldOptions[$name],'Process')}
    [IO.File]::WriteAllText((Join-Path $logs 'results.json'),(ConvertTo-Json -InputObject @($results) -Depth 4),[Text.UTF8Encoding]::new($false))
}

param([ValidateSet('Client','Server')][string]$Target,[switch]$Incremental)
$ErrorActionPreference='Stop'
$base='F:\srcuf64bit'
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$logs=Join-Path $base 'build-logs\DungeonPort-20261101-01'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
$job=if($Target -eq 'Client'){
    @{Name='MiniA-x86';Project=(Join-Path $base 'GameClient\GameClient.vcxproj');Platform='Win32'}
}else{
    @{Name='Servers-x64';Project=(Join-Path $base 'RanOnline-Server-x64.sln');Platform='x64'}
}
$log=Join-Path $logs ($job.Name+'.log')
$oldTemp=$env:TEMP
$oldTmp=$env:TMP
$oldOptions=@{}
foreach($name in @('CL','_CL_','LINK','_LINK_')){
    $oldOptions[$name]=[Environment]::GetEnvironmentVariable($name,'Process')
}
$started=[DateTime]::UtcNow.ToString('o')
$code=-1
$buildTarget=if($Incremental){'Build'}else{'Rebuild'}
try{
    $env:TEMP=Join-Path $base 'build-temp'
    $env:TMP=$env:TEMP
    foreach($name in $oldOptions.Keys){[Environment]::SetEnvironmentVariable($name,$null,'Process')}
    $extra=@()
    if($Target -eq 'Client'){$extra+='/p:ForceImportBeforeCppTargets='+$base+'\Tools\Global195LegacyWin32.targets'}
    & $msbuild $job.Project ("/t:"+$buildTarget) /p:Configuration=Release ("/p:Platform="+$job.Platform) ("/p:SolutionDir="+$base+'\') /p:VCToolsVersion=14.50.35717 /m:1 /nologo /verbosity:minimal @extra *> $log
    $code=$LASTEXITCODE
    if($code -ne 0){
        & rg -n -m 24 ': (fatal )?error ' $log
        throw "Build failed: $($job.Name), log=$log"
    }
    Write-Output "PASS $($job.Name) $log"
}finally{
    $env:TEMP=$oldTemp
    $env:TMP=$oldTmp
    foreach($name in $oldOptions.Keys){[Environment]::SetEnvironmentVariable($name,$oldOptions[$name],'Process')}
    $result=[pscustomobject]@{Target=$job.Name;Project=$job.Project;Platform=$job.Platform;Configuration='Release';BuildTarget=$buildTarget;ExitCode=$code;StartedUTC=$started;FinishedUTC=[DateTime]::UtcNow.ToString('o');Log=$log;ServerOrSQLStarted=$false}
    [IO.File]::WriteAllText((Join-Path $logs ($job.Name+'-results.json')),($result|ConvertTo-Json -Depth 4),[Text.UTF8Encoding]::new($false))
}

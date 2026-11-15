$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$buildLogDir=Join-Path $taskRoot 'build-logs\DungeonNames-20261102-01'
if(Test-Path -LiteralPath (Join-Path $buildLogDir 'MiniA-x86-results.json')){throw 'Preserve existing build results'}
New-Item -ItemType Directory -Path $buildLogDir -Force | Out-Null
$logPath=Join-Path $buildLogDir 'MiniA-x86.log'
$buildTool='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$oldTaskTemp=$env:TEMP; $oldTaskTmp=$env:TMP; $savedOptions=@{}
foreach($optionName in @('CL','_CL_','LINK','_LINK_')){$savedOptions[$optionName]=[Environment]::GetEnvironmentVariable($optionName,'Process')}
$started=[DateTime]::UtcNow.ToString('o');$buildCode=-1
try{
    $env:TEMP=Join-Path $taskRoot 'build-temp';$env:TMP=$env:TEMP
    foreach($optionName in $savedOptions.Keys){[Environment]::SetEnvironmentVariable($optionName,$null,'Process')}
    & $buildTool (Join-Path $taskRoot 'GameClient\GameClient.vcxproj') /t:Build /p:Configuration=Release /p:Platform=Win32 ("/p:SolutionDir="+$taskRoot+'\') /p:VCToolsVersion=14.50.35717 ("/p:ForceImportBeforeCppTargets="+$taskRoot+'\Tools\Global195LegacyWin32.targets') /m:1 /nologo /verbosity:minimal *> $logPath
    $buildCode=$LASTEXITCODE
    if($buildCode -ne 0){& rg -n -m 12 ': (fatal )?error ' $logPath;throw 'MiniA build failed'}
    Write-Output ('PASS MiniA x86: '+$logPath)
}finally{
    $env:TEMP=$oldTaskTemp;$env:TMP=$oldTaskTmp
    foreach($optionName in $savedOptions.Keys){[Environment]::SetEnvironmentVariable($optionName,$savedOptions[$optionName],'Process')}
    $result=[pscustomobject]@{Target='MiniA-x86';ExitCode=$buildCode;StartedUTC=$started;FinishedUTC=[DateTime]::UtcNow.ToString('o');Log=$logPath;ServerOrSQLStarted=$false}
    [IO.File]::WriteAllText((Join-Path $buildLogDir 'MiniA-x86-results.json'),($result|ConvertTo-Json),[Text.UTF8Encoding]::new($false))
}

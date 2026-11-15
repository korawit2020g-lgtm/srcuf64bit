param(
    [Parameter(Mandatory=$true)][ValidateSet('Win32','Server')][string]$Lane,
    [ValidatePattern('^[0-9]+$')][string]$Attempt='01',
    [string[]]$Only
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$logDirectory=Join-Path $root ("build-logs\SaleRelease-20261103-01\$Lane-$Attempt")
if(Test-Path -LiteralPath $logDirectory){throw 'Use a fresh build attempt number.'}
New-Item -ItemType Directory -Path $logDirectory | Out-Null
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$toolNames=@('EditorItem','EditorSkill','EditorMobNpc','EditorNpcAction','EditorQuest','EditorLevel',
    'EditorMapsList','EditorSkinChar','EditorSkinPiece','EditorItemMix','EditorTaxi','EditorActivity',
    'EditorCodex','EditorText','EditGenItem','CryptionRCC','FileCrypt','GameViewer','GMTool','GameEmulator')
$jobs=@()
if($Lane -eq 'Server'){
    $jobs+=@{Name='Servers-x64';Project='RanOnline-Server-x64.sln';Platform='x64';Dependencies=$true;
        Outputs=@('ServerAgent','ServerField','ServerLogin','ServerSession')}
}else{
    $jobs+=@{Name='MiniA';Project='GameClient\GameClient.vcxproj';Platform='Win32';Dependencies=$true;Outputs=@('MiniA')}
    foreach($name in $toolNames){
        $jobs+=@{Name=$name;Project="$name\$name.vcxproj";Platform='Win32';Dependencies=$false;Outputs=@($name)}
    }
}
if($Only){
    $selected=@($jobs | Where-Object {$_.Name -in $Only})
    if($selected.Count -ne $Only.Count){throw 'Unknown or duplicate target.'}
    $jobs=$selected
}
$savedOptions=@{}
foreach($name in @('TEMP','TMP','CL','_CL_','LINK','_LINK_')){
    $savedOptions[$name]=[Environment]::GetEnvironmentVariable($name,'Process')
}
$results=New-Object 'Collections.Generic.List[object]'
try{
    foreach($name in $savedOptions.Keys){[Environment]::SetEnvironmentVariable($name,$null,'Process')}
    $env:TEMP=Join-Path $root 'build-temp';$env:TMP=$env:TEMP
    foreach($job in $jobs){
        $started=[DateTime]::UtcNow
        $log=Join-Path $logDirectory ($job.Name+'.log')
        $options=@()
        if($job.Platform -eq 'Win32'){
            $options+=('/p:ForceImportBeforeCppTargets='+$root+'\Tools\Global195LegacyWin32.targets')
        }
        if(!$job.Dependencies){$options+='/p:BuildProjectReferences=false'}
        Write-Output ('BUILD '+$job.Name)
        & $msbuild (Join-Path $root $job.Project) /t:Rebuild /p:Configuration=Release `
            ("/p:Platform="+$job.Platform) ("/p:SolutionDir="+$root+'\') /p:VCToolsVersion=14.50.35717 `
            /m:1 /nologo /verbosity:minimal @options *> $log
        $code=$LASTEXITCODE
        $outputs=@()
        if($code -eq 0){
            $binDirectory=if($job.Platform -eq 'x64'){'_Bin\x64\Release'}else{'_Bin\Release'}
            foreach($name in $job.Outputs){
                $file=Join-Path (Join-Path $root $binDirectory) ($name+'.exe')
                $item=Get-Item -LiteralPath $file -ErrorAction SilentlyContinue
                if(!$item -or $item.LastWriteTimeUtc -lt $started){
                    $code=-2;Write-Output ('Fresh output not found '+$file);continue
                }
                $outputs+=[pscustomobject]@{Name=$name;Path=$file;Bytes=$item.Length;SHA256=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash}
            }
        }
        $results.Add([pscustomobject]@{Target=$job.Name;Platform=$job.Platform;ExitCode=$code;Log=$log;
            StartedUTC=$started.ToString('o');FinishedUTC=[DateTime]::UtcNow.ToString('o');Outputs=$outputs})
        [IO.File]::WriteAllText((Join-Path $logDirectory 'Results.json'),(ConvertTo-Json -InputObject @($results.ToArray()) -Depth 6),[Text.UTF8Encoding]::new($false))
        if($code -eq 0){Write-Output ('PASS '+$job.Name)}else{
            Write-Output ("FAIL "+$job.Name+" ("+$code+") "+$log)
            & rg -n -m 8 ': (fatal )?error ' $log
            if($job.Name -eq 'MiniA'){break}
        }
    }
}finally{
    foreach($name in $savedOptions.Keys){[Environment]::SetEnvironmentVariable($name,$savedOptions[$name],'Process')}
}
if(@($results | Where-Object {$_.ExitCode -ne 0}).Count){exit 1}

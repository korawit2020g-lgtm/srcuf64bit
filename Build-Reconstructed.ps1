param([ValidateSet('Both','Server','Client')][string]$Target='Both',[switch]$ForceCompile)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$base='F:\srcuf64bit'
$root=$base
$msbuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$compiler='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717\bin\Hostx64\x64\cl.exe'
if([IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\') -ne $base){throw 'This entry point is fixed to the F: reconstruction directory.'}
foreach($path in @($base,$root,$msbuild,$compiler)){
  $item=Get-Item -LiteralPath $path -ErrorAction Stop
  if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Reparse points are not allowed: $path"}
}
$stamp=[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture)
$logs=Join-Path $base ('build-logs\verified-entry-'+$stamp)
$temp=Join-Path $base 'build-temp'
New-Item -ItemType Directory -Path $logs,$temp -Force | Out-Null
$oldTemp=$env:TEMP
$oldTmp=$env:TMP
$oldCompilerOptions=@{}
foreach($name in @('CL','_CL_','LINK','_LINK_')){$oldCompilerOptions[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
$results=New-Object Collections.Generic.List[object]
try{
  $env:TEMP=$temp
  $env:TMP=$temp
  foreach($name in $oldCompilerOptions.Keys){[Environment]::SetEnvironmentVariable($name,$null,'Process')}
  $jobs=@()
  if($Target -in @('Both','Server')){$jobs+=@{Name='Server-x64';Project=(Join-Path $root 'RanOnline-Server-x64.sln');Platform='x64'}}
  if($Target -in @('Both','Client')){$jobs+=@{Name='MiniA-x86';Project=(Join-Path $root 'GameClient\GameClient.vcxproj');Platform='Win32'}}
  foreach($job in $jobs){
    $log=Join-Path $logs ($job.Name+'.log')
    $extra=@()
    if($ForceCompile){$extra+='/p:ForceRebuild=true'}
    & $msbuild $job.Project /t:Build /p:Configuration=Release ("/p:Platform="+$job.Platform) ("/p:SolutionDir="+$root+'\') /p:VCToolsVersion=14.50.35717 /m:1 /nologo /verbosity:minimal @extra *> $log
    $code=$LASTEXITCODE
    $results.Add([pscustomobject]@{Target=$job.Name;ExitCode=$code;Log=$log;FinishedUTC=[DateTime]::UtcNow.ToString('o')})
    if($code -ne 0){
      & rg -n -m 16 ': (fatal )?error ' $log
      throw "Build failed: $($job.Name); inspect $log"
    }
    Write-Output "PASS $($job.Name) $log"
  }
}finally{
  $env:TEMP=$oldTemp
  $env:TMP=$oldTmp
  foreach($name in $oldCompilerOptions.Keys){[Environment]::SetEnvironmentVariable($name,$oldCompilerOptions[$name],'Process')}
  [IO.File]::WriteAllText((Join-Path $logs 'build-results.json'),(ConvertTo-Json -InputObject @($results.ToArray()) -Depth 5),(New-Object Text.UTF8Encoding($false)))
}
Write-Output 'Build only. No game/server execution, SQL, deployment, cleanup or recovery-job changes.'

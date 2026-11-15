param([ValidateSet('both','x86','x64')][string]$Architecture='both')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only test runner'}
$taskOutput=Join-Path $taskRoot ('test-results\ExactMap-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskSourcePath=Join-Path $taskRoot 'Lib_Network\s_CAgentServerMsg.cpp'
$taskSource=[IO.File]::ReadAllText($taskSourcePath)
function Get-ExactMapBlock([string]$text,[string]$needle){
    $taskStart=$text.IndexOf($needle,[StringComparison]::Ordinal)
    if($taskStart -lt 0){throw ('Missing production block '+$needle)}
    $taskBrace=$text.IndexOf('{',$taskStart);$taskDepth=0
    for($taskAt=$taskBrace;$taskAt -lt $text.Length;++$taskAt){
        if($text[$taskAt] -eq '{'){$taskDepth++}
        elseif($text[$taskAt] -eq '}'){$taskDepth--;if(!$taskDepth){return $text.Substring($taskStart,$taskAt-$taskStart+1)}}
    }
    throw 'Unbalanced production block'
}
$taskHelper=Get-ExactMapBlock $taskSource 'bool RanLifeExactMapMatches('
$taskRestore=Get-ExactMapBlock $taskSource 'if (desired.bActive && !RanLifeExactMapMatches('
$taskStart=Get-ExactMapBlock $taskSource 'if (!RanLifeExactMapMatches(GLAgentServer::GetInstance(),request->dwTemplateCharID,targetField))'
if($taskHelper -notmatch 'GetByMapID\(exactMap\)!=NULL\s*&&\s*server.GetFieldServer\(exactMap\)==fieldID'){throw 'Exact land plus Field ownership must both be checked'}
if($taskRestore -notmatch 'RanLifeVirtualTeardown\(key,false\)' -or $taskRestore -notmatch 'continue;' -or
    $taskRestore -match '(UnloadRanLife|StopRanLifeDesired|SetRanLifeDesired)\w*\s*\('){throw 'Invalid Agent map may only drop its own shadow and retain intent/Field'}
$taskFresh=$taskSource.IndexOf('db->GetRanLifeDesiredState(cached.dwUserNum,desired)')
$taskRestoreAt=$taskSource.IndexOf('if (desired.bActive && !RanLifeExactMapMatches(')
$taskCreate=$taskSource.IndexOf('RanLifeVirtualOnlineRange(user,1,desired.dwFieldServerID')
if($taskFresh -lt 0 -or $taskFresh -ge $taskRestoreAt -or $taskRestoreAt -ge $taskCreate){throw 'Restore exact-map guard must follow fresh SQL and precede shadow creation'}
$taskScopedStart=$taskSource.IndexOf('if (scopedStart)')
$taskGuardAt=$taskSource.IndexOf('if (!RanLifeExactMapMatches(GLAgentServer::GetInstance(),request->dwTemplateCharID,targetField))')
$taskSqlStart=$taskSource.IndexOf('db->SetRanLifeDesiredHunt(request->dwCount,request->dwTemplateCharID')
$taskSqlStop=$taskSource.IndexOf('else if (!COdbcManager::GetInstance()->StopRanLifeDesiredStates(',$taskScopedStart)
if($taskScopedStart -lt 0 -or $taskGuardAt -le $taskScopedStart -or $taskGuardAt -ge $taskSqlStart -or $taskSqlStop -le $taskSqlStart){throw 'Scoped start must reject before SQL; scoped stop must remain separate'}
if(([regex]::Matches($taskSource,'RanLifeExactMapMatches\(')).Count -ne 3){throw 'Unexpected exact-map guard wiring count'}
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'ExactMapHelperUnderTest.inc'),$taskHelper,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'ExactMapRestoreGuardUnderTest.inc'),$taskRestore,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'ExactMapStartGuardUnderTest.inc'),$taskStart,[Text.Encoding]::UTF8)
    $taskTest=Join-Path $taskRoot 'Tests\RanLifeExactMapTests.cpp';$taskExe=Join-Path $taskDir 'RanLifeExactMapTests.exe'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVC,$taskArch,$taskDir,$taskTest,(Join-Path $taskDir 'tests.obj'),$taskExe
    & cmd /d /s /c $taskCommand 2>&1 | Tee-Object -FilePath (Join-Path $taskDir 'compile.log')
    if($LASTEXITCODE -ne 0){throw ('Exact-map fixture compile failed '+$taskArch)}
    & $taskExe | Tee-Object -FilePath (Join-Path $taskDir 'tests.log')
    if($LASTEXITCODE -ne 0){throw ('Exact-map regression failed '+$taskArch)}
}
'PASS source contracts: fresh desired-state guard, Agent-only teardown, reject scoped start before SQL, preserve scoped stop.'
'Agent source SHA256='+(Get-FileHash -LiteralPath $taskSourcePath).Hash
'Scope: actual extracted helper/guards; fake legacy submap metadata, Agent sessions and SQL. No server/full build/live DB.'
@('PASS x86/x64 selected architectures and source guard contracts',
    'Agent source SHA256='+(Get-FileHash -LiteralPath $taskSourcePath).Hash,
    'No server/full build/live DB; fake Agent/topology/SQL boundary.') | Set-Content -LiteralPath (Join-Path $taskOutput 'result.txt') -Encoding utf8
'Output='+$taskOutput

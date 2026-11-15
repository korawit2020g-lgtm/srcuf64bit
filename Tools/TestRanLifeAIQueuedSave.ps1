param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only test required'}
$taskOutput=Join-Path $taskRoot ('test-results\AIQueuedSave-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskPath=Join-Path $taskRoot 'Lib_Client\G-Logic\GLGaeaServer.cpp';$taskSource=[IO.File]::ReadAllText($taskPath)
$taskAt=$taskSource.IndexOf('BOOL GLGaeaServer::SaveCharDB (')
if($taskAt -lt 0){throw 'Missing actual SaveCharDB'}
$taskOpen=$taskSource.IndexOf('{',$taskAt);$taskDepth=0;$taskEnd=-1
for($taskN=$taskOpen;$taskN -lt $taskSource.Length;++$taskN){
    if($taskSource[$taskN] -eq '{'){++$taskDepth}
    elseif($taskSource[$taskN] -eq '}'){--$taskDepth;if(!$taskDepth){$taskEnd=$taskN+1;break}}
}
if($taskEnd -lt 0){throw 'Unclosed actual save function'}
$taskSave=$taskSource.Substring($taskAt,$taskEnd-$taskAt)
$taskReservedAt=$taskSource.IndexOf('BOOL GLGaeaServer::ClearReservedDropOutPC ()')
$taskReserved=$taskSource.Substring($taskReservedAt)
$taskBranch=[regex]::Match($taskReserved,'(?s)if \(!pChar->IsServerAI\(\)\)\s*\{\s*CDbActSaveChar \*pSaveDB = new CDbActSaveChar;.*?m_pDBMan->AddJob \( pSaveDB \);\s*\}\s*else if \(pChar->IsRanLifePersistent\(\)\)\s*SaveRanLifePersistentAI\(pChar->GetRanLifeUserNum\(\)\);')
if(!$taskBranch.Success){throw 'Missing human-only reserved queued-save branch'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'AISaveCharUnderTest.inc'),$taskSave,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDir 'AIReservedSaveUnderTest.inc'),$taskBranch.Value,[Text.Encoding]::UTF8)
    $taskSourcePath=Join-Path $taskRoot 'Tests\RanLifeAIQueuedSaveTests.cpp';$taskExe=Join-Path $taskDir 'AIQueuedSaveTests.exe'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /I"{2}" "{3}" /Fo"{4}" /Fe"{5}"' -f $taskVc,$taskArch,$taskDir,$taskSourcePath,(Join-Path $taskDir 'tests.obj'),$taskExe
    $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
    $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Queued-save fixture compile failed '+$taskArch)}
    $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
    $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw ('Queued-save fixture tests failed '+$taskArch)}
}
'Scope: actual SaveCharDB+reserved save branch with fake actors, sync save and queue; no real DB or server execution.'
'Source SHA256='+(Get-FileHash -LiteralPath $taskPath).Hash
'Output='+$taskOutput

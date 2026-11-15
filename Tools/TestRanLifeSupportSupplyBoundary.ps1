param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only test'}
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
$taskAt=$taskSource.IndexOf('bool TryHunterSupplyBeforeSupport(')
if($taskAt -lt 0){throw 'Actual ammo/support boundary helper missing'}
$taskOpen=$taskSource.IndexOf('{',$taskAt);$taskDepth=0;$taskActual=$null
for($taskN=$taskOpen;$taskN -lt $taskSource.Length;++$taskN){
 if($taskSource[$taskN] -eq '{'){++$taskDepth}elseif($taskSource[$taskN] -eq '}'){
 --$taskDepth;if(!$taskDepth){$taskActual=$taskSource.Substring($taskAt,$taskN-$taskAt+1);break}}
}
if(!$taskActual){throw 'Unclosed actual boundary helper'}
if($taskSource -notmatch '(?s)void MaintainActor.*?HasHunterMobSkillPendingEffects\(field,actor\).*?MaintainActiveHunterSupply\(field,actor,now\).*?MaintainHunterPotions\(field,actor,now\).*?TryHunterSupplyBeforeSupport\(field,actor,now\).*?TryHunterPartySupport\(field,actor,now\)'){
 throw 'Fresh ammo must follow active/native/potion ownership and precede optional support'
}
$taskOutput=Join-Path $taskRoot ('test-results\SupportSupplyBoundary-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
 $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
 [IO.File]::WriteAllText((Join-Path $taskDir 'SupportSupplyBoundaryActual.inc'),$taskActual,[Text.UTF8Encoding]::new($false))
 $taskExe=Join-Path $taskDir 'Test.exe';$taskTest=Join-Path $taskRoot 'Tests\RanLifeSupportSupplyBoundaryTests.cpp'
 $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MD /I"{2}" "{3}" /Fo"{2}\Test.obj" /Fe"{4}"' -f $taskVc,$taskArch,$taskDir,$taskTest,$taskExe
 $taskCompile=& $env:ComSpec /d /s /c $taskCommand 2>&1;$taskExit=$LASTEXITCODE
 $taskCompile|Set-Content -LiteralPath (Join-Path $taskDir 'compile.log') -Encoding utf8;$taskCompile|ForEach-Object{Write-Output $_}
 if($taskExit -ne 0){throw ('Boundary compile failed '+$taskArch)}
 $taskResult=& $taskExe 2>&1;$taskExit=$LASTEXITCODE
 $taskResult|Set-Content -LiteralPath (Join-Path $taskDir 'tests.log') -Encoding utf8;$taskResult|ForEach-Object{Write-Output $_}
 if($taskExit -ne 0){throw ('Boundary regression failed '+$taskArch)}
}
'PASS actual MaintainActor source ordering'
'Integrated source SHA256='+(Get-FileHash -LiteralPath (Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp')).Hash
'Scope: actual idle boundary helper; native NPC/supply operation is mocked, no game/server/SQL execution'
'Output='+$taskOutput

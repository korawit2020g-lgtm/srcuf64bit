param([string]$Stage='D:\srcuf\_Package\OfflinePlayer-P2-ClientStart-20261021-01')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskOutput=Join-Path $Stage 'QA\ClientStart-tests'
New-Item -ItemType Directory -Force -Path $taskOutput | Out-Null
$taskCommand=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\dxincommand.cpp'))
$taskMirror=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_Client\dxincommand.cpp')
if($taskCommand -cne $taskMirror){throw 'Command source mirrors differ'}
$taskRoutingCommand=[IO.File]::ReadAllText('D:\srcuf\_Package\OfflinePlayer-P2-ClientStart-FieldRoute-20261021-01\Before\Root\dxincommand.cpp')
$taskLegacyCommand=[IO.File]::ReadAllText('D:\srcuf\_Package\OfflinePlayer-P2-ClientStart-20261021-01\Before\Root\dxincommand.cpp')
$taskReq=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharactorReq.cpp'))
$taskMirrorReq=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_Client\G-Logic\GLCharactorReq.cpp')
$taskBefore=Get-Content -LiteralPath 'D:\srcuf\_Package\OfflinePlayer-P2-ClientStart-20261021-01\QA\root-before-files.json' -Raw | ConvertFrom-Json
foreach($taskFile in $taskBefore){
 if($taskFile.Path.EndsWith('GLCharactorReq.cpp') -and (Get-FileHash -LiteralPath $taskFile.Path).Hash -ne $taskFile.BeforeSHA256){throw 'Existing producer file/encoding must remain untouched'}
}
function Get-TaskBetween([string]$Source,[string]$First,[string]$Next){
 $taskAt=$Source.IndexOf($First,[StringComparison]::Ordinal)
 $taskEnd=$Source.IndexOf($Next,$taskAt,[StringComparison]::Ordinal)
 if($taskAt -lt 0 -or $taskEnd -le $taskAt){throw "Function not found: $First"}
 return $Source.Substring($taskAt,$taskEnd-$taskAt)
}
function Get-TaskCommand([string]$Source,[string]$Name){
 $taskAt=$Source.IndexOf('if (strCOMMAND=="/offline_bot" || strCOMMAND=="/offline_afk")',[StringComparison]::Ordinal)
 if($taskAt -lt 0){throw 'Actual Offline command block not found'}
 $taskOpen=$Source.IndexOf('{',$taskAt);$taskDepth=0;$taskEnd=-1
 for($taskI=$taskOpen;$taskI -lt $Source.Length;$taskI++){
  if($Source[$taskI] -eq '{'){$taskDepth++}
  if($Source[$taskI] -eq '}'){$taskDepth--;if($taskDepth -eq 0){$taskEnd=$taskI+1;break}}
 }
 if($taskEnd -le $taskOpen){throw 'Unbalanced command block'}
 return "static bool $Name(const std::string& strCOMMAND,const Args& strArray){`n"+$Source.Substring($taskAt,$taskEnd-$taskAt)+"`nreturn false;}`n"
}
$taskApply=Get-TaskBetween $taskReq 'void GLCharacter::ReqApplyBotSystem(' 'void GLCharacter::ReqStopBotSystem('
$taskMirrorApply=Get-TaskBetween $taskMirrorReq 'void GLCharacter::ReqApplyBotSystem(' 'void GLCharacter::ReqStopBotSystem('
if($taskApply -cne $taskMirrorApply){throw 'Actual reapply code differs between roots; review each producer'}
$taskStop=Get-TaskBetween $taskReq 'void GLCharacter::ReqStopBotSystem(' 'void GLCharacter::ToggleBotSystem('
$taskActive=Get-TaskBetween $taskReq 'bool GLCharacter::IsBotAutomationActive() const' 'void GLCharacter::ReqBotTimeQuery('
$taskOffline=Get-TaskBetween $taskCommand 'bool RequestOfflinePlayer (' 'bool command ('
$taskBotHeader=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLBotSystem\GLBotSystem.h'))
$taskBotHeader=$taskBotHeader.Replace('#include "../Lib_Engine/G-Logic/GLDefine.h"','// ABI primitives supplied by the Windows test harness')
$taskBotCpp=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLBotSystem\GLBotSystem.cpp'))
$taskBotCpp=$taskBotCpp.Substring($taskBotCpp.IndexOf('SBOT_SKILL_CFG::SBOT_SKILL_CFG()'))
[IO.File]::WriteAllText((Join-Path $taskOutput 'ClientStartBotTypes.generated.h'),$taskBotHeader,[Text.Encoding]::ASCII)
[IO.File]::WriteAllText((Join-Path $taskOutput 'ClientStartActual.generated.h'),
 ($taskBotCpp+"`n"+$taskApply+"`n"+$taskStop+"`n"+$taskActive+"`n"+$taskOffline+"`n"+
 (Get-TaskCommand $taskLegacyCommand 'PreviousCommand')+
 (Get-TaskCommand $taskRoutingCommand 'PreviousRoutingCommand')+
 (Get-TaskCommand $taskCommand 'ActualCommand')),[Text.Encoding]::ASCII)
Start-Transcript -Path (Join-Path $taskOutput 'results.log') -Force | Out-Null
try{
 'Producer bytes/legacy encodings unchanged; actual root/mirror Apply function equality PASS'
 $taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
 foreach($taskArch in @('x86','x64')){
  $taskDir=Join-Path $taskOutput $taskArch
  New-Item -ItemType Directory -Force -Path $taskDir | Out-Null
  $taskExe=Join-Path $taskDir 'OfflinePlayerClientStartTests.exe'
  $taskTest=Join-Path $taskRoot 'Tests\OfflinePlayerClientStartTests.cpp'
  $taskLine='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}\Lib_Client\G-Logic\GLBotSystem" "{4}" /Fo"{5}\test.obj" /Fe"{6}" && "{6}"' -f $taskVC,$taskArch,$taskOutput,$taskRoot,$taskTest,$taskDir,$taskExe
  $taskNative=@(& cmd /d /s /c $taskLine)
  $taskNative | ForEach-Object {Write-Output $_}
  if($LASTEXITCODE -ne 0){throw "Actual-source $taskArch regression failed"}
 }
 'Original command bug reproduced and fixed actual dispatcher passed; both architectures compile actual source-extracted functions with Windows types and mocked engine/network/approval. No live game/login tested.'
}finally{Stop-Transcript | Out-Null}

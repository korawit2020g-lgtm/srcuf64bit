param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop';$taskRoot='F:\srcuf64bit'
$taskOutput=Join-Path $taskRoot ('test-results\SupplyPurchaseField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskInven=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharInvenMsg.cpp'))
$taskStart=$taskInven.IndexOf('HRESULT GLChar::MsgReqBuyFromNpc (')
$taskEnd=$taskInven.IndexOf('SITEMCUSTOM sDB_ITEM(sNID);',$taskStart)
if($taskStart -lt 0 -or $taskEnd -lt 0){throw 'Native purchase prefix boundary missing'}
$taskNative=$taskInven.Substring($taskStart,$taskEnd-$taskStart).Replace('GLChar::MsgReqBuyFromNpc','GLChar::NativeBuyPreflight')+"`r`n return S_OK; } return S_FALSE; }"
$taskInventory=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLInventory.cpp'))
$taskStart=$taskInventory.IndexOf('BOOL GLInventory::ValidPileInsrt (');$taskOpen=$taskInventory.IndexOf('{',$taskStart);$taskDepth=0;$taskFinish=-1
for($taskIndex=$taskOpen;$taskIndex -lt $taskInventory.Length;++$taskIndex){if($taskInventory[$taskIndex] -eq '{'){++$taskDepth}elseif($taskInventory[$taskIndex] -eq '}'){--$taskDepth;if(!$taskDepth){$taskFinish=$taskIndex+1;break}}}
if($taskFinish -lt 0){throw 'Native pile insertion block missing'}
$taskNative=$taskInventory.Substring($taskStart,$taskFinish-$taskStart)+"`r`n"+$taskNative
$taskAdapter=[regex]::Replace([IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSupplyPurchaseField.inl')),'(?m)^#include[^\r\n]*','')
$taskDispatch=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharMsg.cpp'))
if($taskDispatch -notmatch 'case NET_MSG_GCTRL_REQ_BUY_FROM_NPC:\s*MsgReqBuyFromNpc\(nmg\);\s*break;'){throw 'Canonical buy dispatch changed; review actual path'}
New-Item -ItemType Directory -Path $taskOutput|Out-Null
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskArchs=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($taskArch in $taskArchs){
 $taskDir=Join-Path $taskOutput $taskArch;New-Item -ItemType Directory -Path $taskDir|Out-Null
 [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeSupplyPurchaseNativePrefix.inc'),$taskNative,[Text.Encoding]::UTF8)
 [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeSupplyPurchaseAdapter.inc'),$taskAdapter,[Text.Encoding]::UTF8)
 $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /wd4189 /wd4238 /MT /Gm- /D_CRT_SECURE_NO_WARNINGS /I"{2}" /Fo"{3}" /Fe"{4}" "{5}"' -f $taskVc,$taskArch,$taskDir,(Join-Path $taskDir 'Test.obj'),(Join-Path $taskDir 'Test.exe'),(Join-Path $taskRoot 'Tests\RanLifeSupplyPurchaseFieldTests.cpp')
 & $env:ComSpec /d /s /c $taskCommand
 if($LASTEXITCODE -ne 0){throw ('Compile failed '+$taskArch)}
 & (Join-Path $taskDir 'Test.exe')
 if($LASTEXITCODE -ne 0){throw ('Tests failed '+$taskArch)}
}
'Output: '+$taskOutput
'Actual native MsgReqBuyFromNpc pre-mutation rejection prefix plus actual ValidPileInsrt extracted. No native purchase commit, server, DB or deployment execution.'

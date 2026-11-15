param([ValidateSet('both','x86','x64')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHunterLootField.inl'))
$taskOutput=Join-Path $taskRoot ('test-results\HunterLootField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
function Block([string]$marker,[bool]$structure=$false){
 $start=$taskSource.IndexOf($marker,[StringComparison]::Ordinal);if($start -lt 0){throw "Missing $marker"}
 $open=$taskSource.IndexOf('{',$start);$depth=0
 for($i=$open;$i -lt $taskSource.Length;++$i){if($taskSource[$i] -eq '{'){++$depth}elseif($taskSource[$i] -eq '}'){
  --$depth;if(!$depth){return $taskSource.Substring($start,$i-$start+1)+$(if($structure){';'}else{''})}}}
 throw "Unclosed $marker"
}
$taskBlocks=@((Block 'struct Runtime' $true),'static Runtime states[450];')
foreach($name in @('bool Due','bool SamePhysical','bool Owned','bool Safe','bool HighGear','bool GrindMatches','DWORD Priority','bool ValidDrop','void StopMove','bool TakeMoney')){$taskBlocks+=Block ('inline '+$name)}
$taskBlocks+='inline bool Gear(GLChar&,const SITEMCUSTOM& custom,SITEM*& item){item=GLItemMan::GetInstance().GetItem(custom.sNativeID);return item && item->sBasicOp.emItemType==ITEM_SUIT;}'
foreach($name in @('SINVENITEM* FindPhysical','bool RestoreHold','bool Rewear','bool Recover','bool Upgrade')){$taskBlocks+=Block ('inline '+$name)}
$taskExtract='namespace RanLife { namespace HunterLootDetail {'+($taskBlocks -join "`r`n")+
 ' }'+
 (Block 'unsigned HunterJewelrySlot')+(Block 'bool MaintainHunterLoot')+'}'
foreach($contract in @('MsgReqInvenGrinding((NET_MSG_GENERIC*)&grind)','state.repair=true','SamePhysical(held,state.material)',
 'SNETPC_REQ_WEAR_TO_INVEN','SNETPC_REQ_INVEN_TO_HOLD','SNETPC_REQ_INVEN_TO_WEAR','SetInventoryDirty()',
 'state.generation!=HunterFieldStateGeneration(actor)','memcmp(&drop->sItemCustom,&state.item','GetItem(drop->dwGlobID)!=drop',
 'candidates<64U','nodes<16U','now-state.started>=5000U')){if(!$taskSource.Contains($contract)){throw "Missing native safety contract $contract"}}
if($taskSource -match '(?:\.InsertItem|\.DeleteItem|\bInsertToInven)\s*\('){throw 'Unexpected direct inventory mutation'}
if($taskSource -match '\bCItemDrop\s+\w+'){throw 'Synthetic world drop is forbidden'}
New-Item -ItemType Directory -Path $taskOutput|Out-Null
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskArchitectures=if($Architecture -eq 'both'){@('x86','x64')}else{@($Architecture)}
foreach($arch in $taskArchitectures){
 $dir=Join-Path $taskOutput $arch;New-Item -ItemType Directory -Path $dir|Out-Null
 [IO.File]::WriteAllText((Join-Path $dir 'RanLifeHunterLootAdapterUnderTest.inc'),$taskExtract,[Text.UTF8Encoding]::new($false))
 $test=Join-Path $taskRoot 'Tests\RanLifeHunterLootFieldTests.cpp';$obj=Join-Path $dir 'test.obj';$exe=Join-Path $dir 'test.exe'
 $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /Gm- /I"{2}" /Fo"{3}" /Fe"{4}" "{5}"' -f $taskVC,$arch,$dir,$obj,$exe,$test
 & cmd /d /s /c $command;if($LASTEXITCODE){throw "Compile failed $arch"}
 & $exe;if($LASTEXITCODE){throw "Tests failed $arch"}
}
'PASS 13 native grinding/identity/budget source contracts. Actual pickup/upgrade/held recovery adapters extracted; native movement, item messages, RNG and class ACCEPT are fake boundaries. No live grind or persistence claim.'
'Output: '+$taskOutput

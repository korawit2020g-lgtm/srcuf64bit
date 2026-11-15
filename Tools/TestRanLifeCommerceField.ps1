param([ValidateSet('both','x86','x64')][string]$Architecture='both')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskOutput=Join-Path $taskRoot ('test-results\CommerceField-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskSourcePath=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeCommerceField.inl'
$taskSource=[IO.File]::ReadAllText($taskSourcePath)
$taskMarket=[Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes((Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharPMarketMsg.cpp')))
if ($taskSource -match '\.(InsertItem|DeleteItem|DoTrade)\s*\(') { throw 'Adapter bypasses canonical trade inventory path.' }
foreach ($taskCall in @('RequestTrade','RequestTradeTarAns','RequestTradeItemResist','RequestTradeLock','RequestTradeAgree','RequestTradeCancel')) {
    if (!$taskSource.Contains('field.'+$taskCall+'(')) { throw ('Canonical call missing: '+$taskCall) }
}
foreach ($taskContract in @('if ( !pINVENITEM && !ranLifeShopPermit )','if ( !ranLifeShopPermit && CheckCoolTime(',
    'if ( !pITEM && !ranLifeShopPermit )','if ( !ranLifeShopPermit && pITEM->sBasicOp.emItemType!=ITEM_PRIVATEMARKET )',
    'if (!ranLifeShopPermit) DoDrugInvenItem','GetUserID()==GetRanLifeUserNum()','GetRanLifeUserNum()<=20024U',
    'GetCharID(m_dwCharID)==this','GetChar(m_dwGaeaID)==this','CommerceListingValid(*this',
    'CommerceListingValid(*pCHAR,*pSALEITEM,dwNum)','m_sTrade.Valid() || VALID_HOLD_ITEM()')) {
    if (!$taskMarket.Contains($taskContract)) { throw ('Normal-player/AI-permit source contract missing: '+$taskContract) }
}
if($taskMarket.IndexOf('CommerceListingValid(*pCHAR,*pSALEITEM,dwNum)') -gt $taskMarket.IndexOf('bSALE = pCHAR->m_sPMarket.DoSale')){throw 'AI BUY proof occurs after sale mutation.'}
function Extract-Block([string]$marker,[bool]$struct=$false) {
    $taskStart=$taskSource.IndexOf($marker,[StringComparison]::Ordinal)
    if ($taskStart -lt 0) { throw ('Adapter block missing: '+$marker) }
    $taskOpen=$taskSource.IndexOf('{',$taskStart)
    $taskDepth=0
    for($taskIndex=$taskOpen;$taskIndex -lt $taskSource.Length;++$taskIndex) {
        if($taskSource[$taskIndex] -eq '{') {++$taskDepth}
        elseif($taskSource[$taskIndex] -eq '}') {
            --$taskDepth
            if($taskDepth -eq 0) { return $taskSource.Substring($taskStart,$taskIndex-$taskStart+1)+$(if($struct){';'}else{''}) }
        }
    }
    throw ('Unclosed adapter block: '+$marker)
}
$taskBlocks=@((Extract-Block 'struct Transfer' $true),(Extract-Block 'struct State' $true))
foreach ($taskName in @('State& Runtime','bool Ready','GLChar* Find','bool Shop','bool Healthy','bool Stock',
    'SINVENITEM* ExactItem','void Cancel','void End','void Advance','bool CanReceive','bool Begin','void SelectTransfer',
    'SINVENITEM* ListedStock','void Advertise','void Respond','void MaintainShop')) {
    $taskBlocks+=Extract-Block ('inline '+$taskName)
}
$taskExtract='namespace RanLife { namespace CommerceDetail {'+"`r`n"+($taskBlocks -join "`r`n")+"`r`n}"+
    (Extract-Block 'inline bool IsCommerceShop')+(Extract-Block 'bool IsCommerceBusy')+
    (Extract-Block 'inline void MaintainCommerce')+'}'
$taskBegin=Extract-Block 'inline bool Begin'
if($taskBegin.IndexOf('HasHunterPartySupportPending(field,hunter)') -lt 0 -or
 $taskBegin.IndexOf('HasHunterPartySupportPending(field,hunter)') -gt $taskBegin.IndexOf('field.StopRanLifeHunt')){throw 'Pending caster must be fenced before trade/StopCombat mutation'}
if(!(Extract-Block 'inline void SelectTransfer').Contains('HasHunterPartySupportPending(field,*hunter)')){throw 'Pending caster must not monopolize round-robin transfer selection'}
if(!(Extract-Block 'inline bool Begin').Contains('HasHunterMobSkillPendingEffects(field,hunter)') -or
 !(Extract-Block 'inline void SelectTransfer').Contains('HasHunterMobSkillPendingEffects(field,*hunter)')){throw 'Queued offensive effects must retain their caster before trade/StopCombat'}
New-Item -ItemType Directory -Path $taskOutput | Out-Null
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskArchitectures=if($Architecture -eq 'both') {@('x86','x64')} else {@($Architecture)}
foreach ($taskArch in $taskArchitectures) {
    $taskDir=Join-Path $taskOutput $taskArch
    New-Item -ItemType Directory -Path $taskDir | Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDir 'RanLifeCommerceAdapterUnderTest.inc'),$taskExtract,[Text.Encoding]::UTF8)
    $taskTest=Join-Path $taskRoot 'Tests\RanLifeCommerceFieldTests.cpp'
    $taskExe=Join-Path $taskDir 'RanLifeCommerceFieldTests.exe'
    $taskObj=Join-Path $taskDir 'RanLifeCommerceFieldTests.obj'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /W4 /WX /MT /Gm- /D_CRT_SECURE_NO_WARNINGS /I"{2}" /Fo"{3}" /Fe"{4}" "{5}"' -f $taskVC,$taskArch,$taskDir,$taskObj,$taskExe,$taskTest
    & $env:ComSpec /d /s /c $taskCommand
    if ($LASTEXITCODE -ne 0) {throw ('Extracted commerce adapter compile failed: '+$taskArch)}
    & $taskExe
    if ($LASTEXITCODE -ne 0) {throw ('Extracted commerce adapter test failed: '+$taskArch)}
}
'PASS canonical-call/real-player-permit source contracts'
'Actual production adapter extracted: '+(Get-FileHash -LiteralPath $taskSourcePath -Algorithm SHA256).Hash
'Scope: real adapter trade/market/megaphone/reply/maintenance; fake canonical trade, inventory, Field, actors and DB. Not a live trade/purchase or crash-durability proof.'
'Commerce Field output: '+$taskOutput

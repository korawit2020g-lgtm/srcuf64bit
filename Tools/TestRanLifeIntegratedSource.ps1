$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$sourcePath = Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'
$fieldPath = Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp'
$headerPath = Join-Path $root 'Lib_Client\G-Logic\GLGaeaServer.h'
$projectPath = Join-Path $root 'Lib_Client\Lib_Client.vcproj'
$inventoryPath = Join-Path $root 'Lib_Client\G-Logic\GLCharInvenMsg.cpp'

$source = Get-Content -LiteralPath $sourcePath -Raw
$field = Get-Content -LiteralPath $fieldPath -Raw
$header = Get-Content -LiteralPath $headerPath -Raw
$project = Get-Content -LiteralPath $projectPath -Raw
$inventory = Get-Content -LiteralPath $inventoryPath -Raw
$checks = 0

function Assert-Contains([string]$Text, [string]$Needle, [string]$Name) {
    if (-not $Text.Contains($Needle)) { throw "FAIL: $Name" }
    $script:checks++
}

function Assert-NotContains([string]$Text, [string]$Needle, [string]$Name) {
    if ($Text.Contains($Needle)) { throw "FAIL: $Name" }
    $script:checks++
}

Assert-Contains $header 'void FrameMoveRanLifeIntegratedMaintenance ( DWORD now );' 'server declaration'
Assert-Contains $field 'FrameMoveRanLifeIntegratedMaintenance(now);' 'persistent frame integration'
if ($field -notmatch '(?s)DWORD now = GetTickCount\(\);\s*FrameMoveRanLifeDesiredPopulation\(now\);\s*FrameMoveRanLifeIntegratedMaintenance\(now\);\s*if \(now - lastMaintenance < 1000\) return;') {
    throw 'FAIL: maintenance call must precede one-second lease/save throttle'
}
$checks++
Assert-Contains $source 'RANLIFE_MAINTENANCE_ACTOR_BUDGET = 16' 'actor budget'
Assert-Contains $source 'RANLIFE_MAINTENANCE_SLOT_BUDGET = 128' 'slot budget'
Assert-Contains $source 'slotCursor = (slotCursor + 1) % maxClients' 'round robin cursor'
Assert-Contains $source 'actor->IsRanLifePersistent()' 'persistent-only gate'
Assert-Contains $source 'SNETPC_REQ_REBIRTH' 'authoritative revive request'
Assert-Contains $source 'localFallback = actor.CheckStartMap() == FALSE' 'cross-field-safe local revive fallback'
Assert-Contains $source 'actor.m_sStartMapID = originalMap' 'temporary revive checkpoint is restored'
Assert-Contains $source 'SNETPC_REQ_INVENDRUG' 'authoritative potion request'
Assert-Contains $source 'SNETPC_REQ_FIELD_TO_INVEN' 'authoritative pickup request'
Assert-Contains $source 'IsTakeItem(actor.m_dwPartyID, actor.m_dwGaeaID)' 'pickup rights precheck'
Assert-Contains $source 'RANLIFE_PICKUP_NODE_BUDGET = 16' 'pickup node bound'
Assert-Contains $source 'RANLIFE_PICKUP_CANDIDATE_BUDGET = 32' 'pickup candidate bound'
Assert-Contains $source 'SNETPC_REQ_LEARNSKILL' 'authoritative skill-book request'
Assert-Contains $source 'SNETPC_REQ_SKILLUP' 'authoritative skill-up request'
Assert-Contains $source 'CHECKLEARNABLE_SKILL' 'normal skill validation'
Assert-Contains $source 'SNETPC_REQ_QUEST_COMPLETE' 'authoritative quest completion request'
Assert-Contains $source 'progress->CheckCOMPLETE()' 'quest completion precheck'
Assert-Contains $source 'SNET_QUEST_STEP_NPC_TALK' 'authoritative quest-step request'
Assert-Contains $source 'RANLIFE_PHASE_PROGRESS_QUEST' 'quest-step maintenance phase'
Assert-Contains $source 'SNETPC_REQ_INVEN_TO_WEAR' 'authoritative auto-equip request'
Assert-Contains $source 'CHECKSLOT_ITEM' 'normal equipment slot validation'
Assert-Contains $source 'ACCEPT_ITEM' 'normal equipment requirement validation'
Assert-Contains $source 'SNETPC_REQ_QUEST_START' 'authoritative quest acceptance request'
Assert-Contains $source 'talk->DoTEST(&actor, questIndex)' 'normal quest condition validation'
Assert-Contains $source 'SNETPC_REQ_BUY_FROM_NPC' 'authoritative npc purchase request'
Assert-Contains $source 'SNETPC_REQ_SALE_TO_NPC' 'authoritative npc sale request'
Assert-Contains $source 'SNETPC_PMARKET_REGITEM' 'authoritative private-market registration'
Assert-Contains $source 'SNETPC_PMARKET_OPEN' 'authoritative private-market open'
Assert-Contains $source 'SNETPC_PMARKET_CLOSE' 'authoritative private-market close'
Assert-Contains $source 'RANLIFE_MARKET_OPEN_TIME' 'bounded private-market duration'
Assert-Contains $source 'CountHPPotions' 'HP-only purchase inventory count'
Assert-Contains $source 'actor.IsACTION(GLAT_ATTACK)' 'equipment combat gate'
Assert-Contains $source 'actor.MsgProcess((NET_MSG_GENERIC*)&request);' 'normal message dispatcher'
Assert-NotContains $source 'LEARN_SKILL(' 'no direct skill grant'
Assert-NotContains $source 'LVLUP_SKILL(' 'no direct skill upgrade'
Assert-NotContains $source 'DoQuestProgress(' 'no direct quest reward'
Assert-NotContains $source 'DoDrugInvenItem(' 'no direct potion consumption'
Assert-NotContains $source 'actor.InsertToInven(' 'no direct pickup insertion'
Assert-NotContains $source 'm_cInventory.DeleteItem' 'no direct automated item deletion'
Assert-NotContains $source 'COdbcManager' 'no database access'

$holdStart = $inventory.IndexOf('HRESULT GLChar::MsgReqInvenToHold')
$holdEnd = $inventory.IndexOf('HRESULT GLChar::MsgReqHoldArray', $holdStart)
if ($holdStart -lt 0 -or $holdEnd -le $holdStart) { throw 'FAIL: inventory-to-hold bounds' }
$holdBody = $inventory.Substring($holdStart, $holdEnd - $holdStart)
Assert-Contains $holdBody 'SINVENITEM sInven_BackUp = *pInvenItem;' 'inventory backup before delete'
$deleteAt = $holdBody.IndexOf('m_cInventory.DeleteItem')
$afterDelete = $holdBody.Substring($deleteAt)
Assert-NotContains $afterDelete 'pInvenItem->' 'no inventory use-after-free after delete'

$projectCount = ([regex]::Matches($project,
    [regex]::Escape('.\G-Logic\RanLife\RanLifeIntegratedField.cpp'))).Count
if ($projectCount -ne 1) { throw "FAIL: project wiring count=$projectCount" }
$checks++

Write-Host "RanLife integrated maintenance source checks passed: $checks"

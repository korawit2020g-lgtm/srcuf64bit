param(
    [string]$X86Root = 'D:\srcuf',
    [string]$X64Root = 'D:\srcuf64bit'
)

$ErrorActionPreference = 'Stop'
$checks = 0

function Assert-Contains([string]$Text, [string]$Needle, [string]$Label) {
    if (-not $Text.Contains($Needle)) { throw "FAIL: $Label" }
    $script:checks++
}

function Assert-Order([string]$Text, [string]$First, [string]$Second, [string]$Label) {
    $a = $Text.IndexOf($First)
    $b = $Text.IndexOf($Second)
    if ($a -lt 0 -or $b -lt 0 -or $a -ge $b) { throw "FAIL: $Label" }
    $script:checks++
}

$relative = @(
    'Lib_Client\G-Logic\GLGaeaServer.h',
    'Lib_Client\G-Logic\RanLife\RanLifeField.cpp',
    'Lib_Network\s_CFieldServerMsg.cpp'
)

foreach ($file in $relative) {
    $x86 = Get-Content -Raw -LiteralPath (Join-Path $X86Root $file)
    $x64 = Get-Content -Raw -LiteralPath (Join-Path $X64Root $file)
    if ($x86 -cne $x64) { throw "FAIL: source mirrors differ: $file" }
    $checks++
}

$field = Get-Content -Raw -LiteralPath (Join-Path $X64Root 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp')
$command = Get-Content -Raw -LiteralPath (Join-Path $X64Root 'Lib_Network\s_CFieldServerMsg.cpp')

Assert-Contains $field 'BOOL GLGaeaServer::InstallRanLifeLoadout' 'loadout implementation'
Assert-Contains $field 'actor->IsRanLifePersistent()' 'persistent actor gate'
Assert-Contains $field 'actor-already-equipped' 'one-shot duplicate guard'
Assert-Contains $field 'slot == SLOT_VEHICLE' 'vehicle slot exclusion'
Assert-Contains $field 'item.dwPetID = 0;' 'pet identity removal'
Assert-Contains $field 'item.dwVehicleID = 0;' 'vehicle identity removal'
Assert-Contains $field 'item.lnGenNum = GLITEMLMT::GetInstance().RegItemGen' 'fresh item identity'
Assert-Contains $field 'item->sSuitOp.emAttack > ITEMATT_NEAR' 'ranged item exclusion'
Assert-Contains $field 'SaveRanLifePersistentAI(actor->GetRanLifeUserNum())' 'persistence save'
Assert-Contains $field 'SNETPC_PUTON_UPDATE_BRD update' 'nearby appearance update'
Assert-Order $field 'SaveRanLifePersistentAI(actor->GetRanLifeUserNum())' 'SNETPC_PUTON_UPDATE_BRD update' 'save before broadcast'
Assert-Contains $command 'AI_ADMIN_LIFE_LOADOUT' 'admin action'
Assert-Contains $command 'loadout <AI CharID> <template CharID>' 'operator help'
Assert-Contains $command 'field.InstallRanLifeLoadout' 'field dispatch'

Write-Host "RanLife loadout source checks passed: $checks"

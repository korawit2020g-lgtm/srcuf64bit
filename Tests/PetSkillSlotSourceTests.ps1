$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
function Read-Source([string]$relative) {
    return [IO.File]::ReadAllText((Join-Path $taskRoot $relative), [Text.Encoding]::GetEncoding(28591))
}
function Require([bool]$condition, [string]$label) {
    if (-not $condition) { throw "FAIL: $label" }
}
$net = Read-Source 'Lib_Network/s_NetGlobal.h'
$names = @('REQ_SKILLCHANGE_C','REQ_SKILLCHANGE_C_FB','REQ_SKILLCHANGE_C_BRD',
    'ADD_SKILLFACT_C','REMOVE_SKILLFACT_C','GETRIGHTOFITEM_C','GETRIGHTOFITEM_C_FB')
$seen = @()
foreach ($name in $names) {
    $match = [regex]::Match($net, "NET_MSG_PET_$name\s*=\s*\(NET_MSG_GCTRL\s*\+\s*(\d+)\)")
    Require $match.Success "packet declaration $name"
    $offset = [int]$match.Groups[1].Value
    Require ($offset -lt 2000) "packet range $name"
    Require ($seen -notcontains $offset) "unique C packet offset $name"
    $seen += $offset
    $uses = [regex]::Matches($net, "=\s*\(\s*NET_MSG_GCTRL\s*\+\s*$offset\s*\)")
    Require ($uses.Count -eq 1) "no existing packet collision $name"
}
$packets = Read-Source 'Lib_Client/G-Logic/GLContrlPetMsg.h'
$petSource = Read-Source 'Lib_Client/G-Logic/GLPet.cpp'
Require (-not [regex]::IsMatch($petSource, '(?m)^(BOOL GLPET::[^\r\n]*)\r?\n\1\r?$')) 'no duplicated pet function headers'
$structs = [regex]::Matches($packets,'\bstruct\s+(SNETPET_\w+)') | ForEach-Object { $_.Groups[1].Value }
Require (@($structs | Group-Object | Where-Object { $_.Count -gt 1 }).Count -eq 0) 'no duplicated pet structs'
foreach ($file in @('GLPetClientReq.cpp','GLPetClientMsg.cpp','GLPetClientSkill.cpp',
    'GLPetFieldMsg.cpp','GLAnyPet.cpp','GLCharPetMsg.cpp')) {
    $source = Read-Source "Lib_Client/G-Logic/$file"
    $functions = [regex]::Matches($source,'(?ms)^(?:void|HRESULT|int)[^\r\n]*::\w+_C[^\r\n]*\r?\n\{.*?^\}')
    Require ($functions.Count -gt 0) "C functions $file"
    foreach ($function in $functions) {
        Require (-not [regex]::IsMatch($function.Value, 'SNETPET_\w+_B(?:_FB|_BRD)?\b')) "C uses own packets $file"
    }
}
$routes = @{
    'Lib_Client/DxGlobalStage.cpp' = @('REQ_SKILLCHANGE_C_FB','REQ_SKILLCHANGE_C_BRD','ADD_SKILLFACT_C','REMOVE_SKILLFACT_C','GETRIGHTOFITEM_C_FB')
    'Lib_Client/G-Logic/GLGaeaClient.cpp' = @('REQ_SKILLCHANGE_C_BRD','ADD_SKILLFACT_C','REMOVE_SKILLFACT_C','GETRIGHTOFITEM_C_FB')
    'Lib_Client/G-Logic/GLGaeaServerMsg.cpp' = @('REQ_SKILLCHANGE_C','GETRIGHTOFITEM_C')
    'Lib_Client/G-Logic/GLCharMsg.cpp' = @('GETRIGHTOFITEM_C')
    'Lib_Client/G-Logic/GLPetFieldMsg.cpp' = @('REQ_SKILLCHANGE_C')
}
foreach ($path in $routes.Keys) {
    $source = Read-Source $path
    foreach ($name in $routes[$path]) {
        Require ($source.Contains("case NET_MSG_PET_${name}:")) "message route $name in $path"
    }
}
$server = Read-Source 'Lib_Client/G-Logic/GLGaeaServer.cpp'
Require ($server.Contains('SNETPET_REQ_SKILLCHANGE_C_BRD NetMsgBRD_C')) 'C effect cleanup broadcasts C'
Require ($server.Contains('m_sPETSKILLFACT_C.RESET')) 'C owner cleanup'
Require ($server.Contains('ChangePetSKill_C')) 'C restored on summon'
Require ($server.Contains('CSetPetSkill_C')) 'C save on leave'
$redeem = Read-Source 'Lib_Client/G-Logic/GLCharInvenMsg2.cpp'
$begin = $redeem.IndexOf('HRESULT' + "`t" + 'GLChar::MsgEnableDualSkill')
Require ($begin -ge 0) 'unlock handler'
$redeem = $redeem.Substring($begin)
Require ($redeem.IndexOf('UNLOCK_NONE') -lt $redeem.IndexOf('Consume exactly')) 'full slots rejected before consumption'
Require ($redeem.IndexOf('RELEASE_SLOT_ITEM(SLOT_HOLD)') -lt $redeem.IndexOf('pMyPet->m_bDualSkill = TRUE')) 'consume before unlock'
Require (-not $redeem.Substring(0,$redeem.IndexOf('/*change scale card')).Contains('FindItem ( ITEM_CARD_DUALPETSKILL )')) 'no fallback consumes an unrelated card'
$db = Read-Source 'Lib_Network/s_COdbcGamePet.cpp'
Require ($db.Contains('AS PetTripleSkill') -and $db.Contains('LEFT JOIN dbo.PetSkillSlotC')) 'load C unlock flag without changing PetInfo'
Require ($db.Contains('if (nAvailable == 3')) 'load C skill assignment'
Require ($db.Contains('sp_UpdatePetSkillC')) 'dedicated C save procedure'
$ui = Read-Source 'Lib_ClientUI/Interface/PetWindow.cpp'
Require ($ui.Contains('pTextBox->AddText ( "C" )')) 'C label'
Require ($ui.Contains('SetSkillSlotC(TRUE)')) 'C skill icon'
Require ($ui.Contains('SKILL_COMBO_ROLLOVER2')) 'C skill selector'
Require ($ui.Contains('ReqChangeActiveSkill_C( sID, TRUE )')) 'C UI request'
Write-Output 'Pet C source checks: protocol, routes, card order, persistence and UI: PASS'

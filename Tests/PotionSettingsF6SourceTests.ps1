$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
function Read-Code([string]$relative) {
    $text = [IO.File]::ReadAllText((Join-Path $taskRoot $relative), [Text.Encoding]::GetEncoding(28591))
    $text = [regex]::Replace($text, '(?s)/\*.*?\*/', '')
    return [regex]::Replace($text, '(?m)//[^\r\n]*', '')
}
function Require([bool]$condition, [string]$label) {
    if (-not $condition) { throw "FAIL: $label" }
}
$inner = Read-Code 'Lib_ClientUI/Interface/InnerInterface.cpp'
$stage = Read-Code 'Lib_Client/DxGameStage.cpp'
$legacy = Read-Code 'Lib_ClientUI/Interface/AutoSystemWindow/AutoSystemWindow.cpp'
Require ([regex]::Matches($inner + $stage + $legacy, '\bDIK_F6\b').Count -eq 1) 'one active F6 owner'
Require (-not $stage.Contains('DIK_F6')) 'F6 no longer toggles potion running from game stage'
Require (-not $legacy.Contains('DIK_F6')) 'legacy auto system cannot consume F6'
Require ($legacy.Contains('DIK_F7') -and $legacy.Contains('DIK_F8')) 'other legacy shortcuts retained'
$before = [regex]::Match($inner, '(?ms)^void CInnerInterface::UpdateShortcutBefore\s*\(\s*\).*?^\}')
Require $before.Success 'global shortcut handler exists'
Require ($before.Value.Contains('Check ( DIK_F6, DXKEY_DOWN )')) 'key-down edge, not held/repeat polling'
Require ($before.Value.Contains('m_pAutomaticPotionWindow &&')) 'settings window exists before use'
Require ($before.Value.Contains('IsVisibleGroup ( AUTOMATIC_POTION_WINDOW )')) 'visibility determines toggle'
Require ($before.Value.Contains('HideGroup ( AUTOMATIC_POTION_WINDOW )')) 'second press closes'
Require ($before.Value.Contains('ShowGroupFocus ( AUTOMATIC_POTION_WINDOW )')) 'first press opens with focus'
Require (-not $before.Value.Contains('ReqToggleRunAutoPots') -and -not $before.Value.Contains('ReqAutoPotion')) 'F6 never starts/stops potion system'
Require ($inner.Contains('if ( !bKEYBOARD_BLOCK ) UpdateShortcutBefore ();')) 'existing chat/modal keyboard block retained'
$window = Read-Code 'Lib_ClientUI/Interface/AutomaticPotionWindow.cpp'
Require ([regex]::IsMatch($window, 'LoadAutoPotionConfig\s*\(\s*\)\s*;')) 'existing settings reload retained'
Require ($window.Contains('character->ReqToggleRunAutoPots();')) 'start/stop button retained'
Write-Output 'F6 potion settings: one edge-triggered owner, open/close only, no run-state mutation: PASS (static checks)'

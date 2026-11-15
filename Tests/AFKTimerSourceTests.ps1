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
$source = Read-Code 'Lib_ClientUI/Interface/AFKTimer.cpp'
$header = Read-Code 'Lib_ClientUI/Interface/AFKTimer.h'
$creation = [regex]::Match($source, '(?ms)^void CAFKTimer::CreateSubControl\s*\(\s*\).*?^\}')
Require $creation.Success 'timer creation path exists'
Require ($creation.Value.Contains('SetWndID ( ::AFK_TIMER )')) 'missing GUI cannot leave timer registered under ID zero'
Require ($creation.Value.Contains('GetLocalPos().sizeX <= 0.0f || GetLocalPos().sizeY <= 0.0f')) 'missing/zero-size main control gets a fallback'
Require ($creation.Value.Contains('AFKTimerDisplay::Width, AFKTimerDisplay::Height')) 'main fallback uses tested nonzero geometry'
foreach ($child in @('m_pBGTimer','m_pTextTimer')) {
    Require ($creation.Value.Contains("$child->GetLocalPos().sizeX <= 0.0f")) "$child fallback geometry guard"
    Require ($creation.Value.Contains("$child->SetLocalPos ( UIRECT")) "$child fallback dimensions assigned"
}
Require ($creation.Value.Contains('m_pBGTimer->SetUseRender ( TRUE )')) 'textureless fallback background is drawable'
Require ($creation.Value.Contains('m_pBGTimer->SetDiffuse ( D3DCOLOR_ARGB')) 'fallback background has a readable dark fill'
Require ($creation.Value.Contains('m_pTextTimer->SetUseRender ( FALSE )')) 'text control cannot cover its words with a default quad'
Require ($creation.Value.Contains('const UIRECT anchor = GetGlobalPos();') -and $creation.Value.Contains('SetGlobalPos ( anchor )')) 'rectangle overload copies child sizes into global render geometry'
Require ($header.Contains('virtual void SetVisibleSingle ( BOOL bVisible )')) 'timer refreshes whenever shown'
$shown = [regex]::Match($source, '(?ms)^void CAFKTimer::SetVisibleSingle.*?^\}')
Require ($shown.Value.Contains('CUIGroup::SetVisibleSingle ( bVisible )')) 'normal visibility contract retained'
Require ($shown.Value.Contains('m_fUpdateTimer = 0.5f')) 'first update refreshes the active timer immediately'
$data = [regex]::Match($source, '(?ms)^void CAFKTimer::LoadData\(\).*?^\}')
Require ($data.Value.Contains('if ( !pCharacter->m_bIsAFK )')) 'only server-confirmed AFK state shows child controls'
Require ($data.Value.Contains('AFKTimerDisplay::TimeParts time ( pCharacter->m_fAFKTimer )')) 'timer reads actual client time, not a fabricated countdown'
Require ($data.Value.Contains('"AFK  %02u:%02u:%02u"')) 'hours do not wrap at sixty minutes; zero is readable'
Require (-not [regex]::IsMatch($data.Value, 'm_fAFKTimer\s*[-+]?=|m_bIsAFK\s*=|ReqStartAFK|ReqCancelAFK|Reward')) 'UI never alters AFK timing/reward rules'
Write-Output 'AFK timer: recovered global ID, main/child geometry, drawable fallback, immediate refresh and authoritative state/time: PASS (static checks; no live render test)'

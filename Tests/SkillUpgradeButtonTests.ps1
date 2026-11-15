$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
$source = [IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_ClientUI/Interface/SkillSlot.cpp'), [Text.Encoding]::GetEncoding(28591))
function Require([bool]$condition, [string]$label) {
    if (-not $condition) { throw "FAIL: $label" }
}
$updateStart = $source.IndexOf('void CSkillSlot::Update (')
$translateStart = $source.IndexOf('void CSkillSlot::TranslateUIMessage (')
Require ($updateStart -ge 0 -and $translateStart -gt $updateStart) 'UI handlers found'
$update = $source.Substring($updateStart, $translateStart - $updateStart)
Require ($update.IndexOf('m_bCanLearn = FALSE;') -lt $update.IndexOf('if ( pCharSkill )') -and $update.Contains('m_bCanLearn = FALSE;')) 'learn permission reset before learned/unlearned branches'
Require ($update.Contains('m_bLEVELUP_ENABLE = !bMASTER &&')) 'mastered skills never enable upgrade'
Require ($update.Contains('m_pSkillUpButton->SetVisibleMouseOver( m_bLEVELUP_ENABLE );')) 'mastered upgrade hover disabled'
$handler = $source.Substring($translateStart)
$upStart = $handler.IndexOf('case SKILL_SLOT_LEVEL_UP:')
Require ($upStart -ge 0) 'upgrade click handler'
$up = $handler.Substring($upStart)
Require ($up.IndexOf('ISMASTER_SKILL ( m_sNativeID ) ) return;') -lt $up.IndexOf('AddMessageEx') -and $up.Contains('ISMASTER_SKILL ( m_sNativeID ) ) return;')) 'fresh master guard before hint or action'
Require ($up.Contains('MODAL_SKILL_LEVEL_UP_CONFIRM') -and $up.Contains('ReqNonInvenSkill( m_sNativeID )')) 'normal upgrade and new-learning paths retained'

# Evaluate the actual C++ button expression after translating only these known
# Boolean tokens. This does not render UI or connect to a game/server.
$match = [regex]::Match($update, 'SetFlip \( (m_bLEVELUP_ENABLE \|\|[^\r\n]*) \);')
Require $match.Success 'no-scroll button expression found'
$expression = $match.Groups[1].Value
Require ($expression -eq 'm_bLEVELUP_ENABLE || ( !m_bLearnSkill && m_bCanLearn )') 'learning permission cannot enable an already learned slot'
$expression = $expression.Replace('m_bLEVELUP_ENABLE', '$regUpgrade').Replace('m_bLearnSkill', '$regLearned').Replace('m_bCanLearn', '$regCanLearn').Replace('||', '-or').Replace('&&', '-and').Replace('!', '-not ')
$buttonPolicy = [scriptblock]::Create($expression)
$cases = @(
    @{ Name='mastered with stale learn permission'; Learned=$true; Master=$true; Allowed=$false; CanLearn=$true; Expected=$false },
    @{ Name='mastered with inconsistent learnable result'; Learned=$true; Master=$true; Allowed=$true; CanLearn=$true; Expected=$false },
    @{ Name='mastered on login'; Learned=$true; Master=$true; Allowed=$false; CanLearn=$false; Expected=$false },
    @{ Name='learned below max and eligible'; Learned=$true; Master=$false; Allowed=$true; CanLearn=$false; Expected=$true },
    @{ Name='learned below max but insufficient points'; Learned=$true; Master=$false; Allowed=$false; CanLearn=$true; Expected=$false },
    @{ Name='unlearned eligible no-scroll skill'; Learned=$false; Master=$false; Allowed=$false; CanLearn=$true; Expected=$true },
    @{ Name='unlearned ineligible skill'; Learned=$false; Master=$false; Allowed=$false; CanLearn=$false; Expected=$false }
)
foreach ($case in $cases) {
    $regLearned = $case.Learned
    $regCanLearn = $case.CanLearn
    $regUpgrade = $case.Learned -and -not $case.Master -and $case.Allowed
    Require (([bool](& $buttonPolicy)) -eq $case.Expected) $case.Name
}
Write-Output 'Skill upgrade button: 7 Boolean regression cases + state reset/master click guards: PASS (not a live UI test)'

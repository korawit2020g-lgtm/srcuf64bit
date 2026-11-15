$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$checks = 0
function Has([string]$path,[string]$text,[string]$name) {
    $body = Get-Content -LiteralPath (Join-Path $root $path) -Raw
    if (-not $body.Contains($text)) { throw "FAIL: $name" }
    $script:checks++
}

Has 'Lib_Client\G-Logic\RanLife\RanLife.h' 'PERSONALITY_COMPETITIVE' 'competitive personality'
Has 'Lib_Client\G-Logic\RanLife\RanLifeHunt.h' 'PersonalityMinimumHealth' 'personality health policy'
Has 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp' 'PERSONALITY_CAUTIOUS' 'personality target selection'
Has 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp' 'personality=%s' 'personality status'
Has 'Lib_Client\G-Logic\GLCrow.cpp' '!owner->IsRanLifePersistent()' 'persistent-only AI owner'
Has 'Lib_Client\G-Logic\GLCrow.cpp' 'i->second.dwUserID != contributor->GetUserID()' 'human and AI contest attribution validation'
Has 'Lib_Network\s_COdbcGameChaCreate.cpp' 'sIdentity.dwTemplateCharNum == 0' 'auto profile marker'
Has 'Lib_Network\s_COdbcGameChaCreate.cpp' 'ordinal % GLSCHOOL_NUM' 'school distribution'
Has 'Lib_Network\s_COdbcGameChaCreate.cpp' 'GLCI_NUM_8CLASS' 'class and gender distribution'
Has 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp' 'RANLIFE_PHASE_LEVEL_UP' 'level-up phase'
Has 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp' 'RANLIFE_PHASE_ALLOCATE_STATS' 'stat phase'
Has 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp' 'RANLIFE_PHASE_AUTO_LEARN_SKILL' 'auto skill phase'
Has 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp' 'CHECKLEARNABLE_SKILL' 'skill requirements'
Has 'Lib_Client\G-Logic\GLCharSkillMsg.cpp' 'TryRanLifeAutoLearnSkill' 'server-side skill acquisition gate'
Has 'Lib_Client\G-Logic\GLCharSkillMsg.cpp' 'm_dwSkillPoint = before >= cost ? before - cost : 0' 'skill point debit'
Has 'Lib_Client\dxincommand.cpp' '/ranlife_create_auto' 'client command'
Has 'Lib_Network\s_CAgentServerMsg.cpp' 'validCreateAuto' 'Agent validation'
Has 'Lib_Network\s_CFieldServerMsg.cpp' 'ProvisionRanLifePopulationAuto' 'Field action'

$pairs = @(
    'Lib_Client\G-Logic\RanLife\RanLife.h',
    'Lib_Client\G-Logic\RanLife\RanLifeHunt.h',
    'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp',
    'Lib_Client\G-Logic\GLChar.h',
    'Lib_Client\G-Logic\GLCharSkillMsg.cpp',
    'Lib_Client\G-Logic\GLGaeaServer.h',
    'Lib_Client\dxincommand.cpp',
    'Lib_Network\s_CFieldServerMsg.cpp',
    'Lib_Network\s_CAgentServerMsg.cpp'
)
foreach ($relative in $pairs) {
    $a = Join-Path 'D:\srcuf' $relative
    $b = Join-Path 'D:\srcuf64bit' $relative
    if ((Get-FileHash -LiteralPath $a).Hash -ne (Get-FileHash -LiteralPath $b).Hash) {
        throw "FAIL: source mirror differs: $relative"
    }
    $checks++
}

Write-Host "Ran Life M4 source checks: PASS ($checks checks)"

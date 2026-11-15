$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$checks = 0

function Body([string]$path) {
    return Get-Content -LiteralPath (Join-Path $root $path) -Raw
}

function Has([string]$path,[string]$text,[string]$name) {
    if (-not (Body $path).Contains($text)) { throw "FAIL: $name" }
    $script:checks++
}

function Lacks([string]$path,[string]$text,[string]$name) {
    if ((Body $path).Contains($text)) { throw "FAIL: $name" }
    $script:checks++
}

$hunt = 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'
$life = 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'
$char = 'Lib_Client\G-Logic\GLChar.cpp'
$head = 'Lib_Client\G-Logic\GLChar.h'

Has $head 'BeginRanLifeTacticalMove' 'tactical movement API'
Has $head 'BeginRanLifePvpAttack' 'tactical combat API'
Has $hunt 'GLPVPTyrannyField::GetInstance().IsBattle()' 'Tyranny battle gate'
Has $hunt 'GLPVPSchoolWarsField::GetInstance().IsBattle()' 'School Wars battle gate'
Has $hunt 'GLPVPCaptureTheFlagField::GetInstance().IsBattle()' 'CTF battle gate'
Has $hunt 'GLPVPEmperiumField::GetInstance().IsBattle()' 'Emperium battle gate'
Has $hunt 'return IsRanLifePersistent() &&' 'persistent-only tactical actor'
Has $hunt 'RanLife::GetTownRole(*this) == RanLife::TOWN_HUNTER &&' 'town roles excluded from tactical mode'
Has $hunt 'IsRanLifeTacticalMap() && m_pGLGaeaServer &&' 'tactical actor map gate'
Has $hunt '!IsReActionable(target, true)' 'canonical enemy rule at cast'
Has $hunt 'RanLife::PrepareSkillRequest(*this,*skill,learned.wLevel,CROW_PC,' 'PC target skill request uses full-size direct-call helper'
Has $hunt 'BeginNormalAttack(CROW_PC, targetGaeaID, 0)' 'normal attack fallback'
Has $hunt 'comboStep % eligible' 'rotating skill combo'
Has $hunt 'actor.GetTargetID().emCrow == CROW_PC' 'PC damage validator branch'
Has $hunt 'tacticalActor.IsReActionable(target, true)' 'enemy rule at damage frame'
Has $char 'IsServerAI() && !m_pGLGaeaServer->ValidateRanLifeHit(*this)' 'skill-frame revalidation'
Has $char 'm_sHITARRAY.clear();' 'delayed strike cancellation'
Has $life 'FindTacticalLeader' 'one deterministic team leader'
Has $life 'candidate->m_wLevel > leader->m_wLevel' 'leader level score'
Has $life 'FindTacticalTarget' 'shared leader target'
Has $life '!leader.IsReActionable(candidate, true)' 'real enemy filtering'
Has $life 'RANLIFE_ROLE_BAIT' 'bait role'
Has $life 'RANLIFE_TACTICAL_REGROUP' 'regroup phase'
Has $life 'RANLIFE_TACTICAL_FEINT' 'feint phase'
Has $life 'RANLIFE_TACTICAL_COMMIT' 'commit phase'
Has $life 'RANLIFE_TACTICAL_DISENGAGE' 'disengage phase'
Has $life 'outnumbered || losingHealth' 'advantage assessment'
Has $life 'target->IsACTION(GLAT_SKILL)' 'enemy skill observation'
Has $life 'now - state.enemySkillSeenTick < 1800' 'post-skill counter window'
Has $life 'field.ForgetRanLifeHunt(actor.m_dwCharID)' 'PvE/PvP mode isolation'
Has $life 'if (IsTacticalEventMap(actor))' 'event-exclusive maintenance route'
Lacks $life 'ProvisionRanLifePopulationAuto' 'tactical loop does not create database identities'

$pairs = @($head,$char,$hunt,$life)
foreach ($relative in $pairs) {
    $a = Join-Path 'D:\srcuf' $relative
    $b = Join-Path 'D:\srcuf64bit' $relative
    if ((Get-FileHash -LiteralPath $a).Hash -ne (Get-FileHash -LiteralPath $b).Hash) {
        throw "FAIL: source mirror differs: $relative"
    }
    $checks++
}

Write-Host "Ran Life M5 tactical source checks: PASS ($checks checks)"

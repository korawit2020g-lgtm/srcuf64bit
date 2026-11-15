$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit'){throw 'F-only source wiring audit'}
function Read-Source([string]$leaf){[IO.File]::ReadAllText((Join-Path $taskRoot ('Lib_Client\G-Logic\'+$leaf)))}
function Require([string]$source,[string]$pattern,[string]$reason){
    if(-not [regex]::IsMatch($source,$pattern,[Text.RegularExpressions.RegexOptions]::Singleline)){throw $reason}
    'PASS '+$reason
}
$taskHunt=Read-Source 'RanLife\RanLifeHuntField.cpp'
$taskSkill=Read-Source 'RanLife\RanLifeSkillField.inl'
$taskProgression=Read-Source 'RanLife\RanLifeHunterProgression.inl'
$taskIntegrated=Read-Source 'RanLife\RanLifeIntegratedField.cpp'
$taskLand=Read-Source 'GLLandMan.cpp'
$taskLandHeader=Read-Source 'GLLandMan.h'
$taskChar=Read-Source 'GLChar.cpp'
$taskRequest=Read-Source 'GLCharSkillMsg.cpp'
Require $taskHunt 'BOOL GLChar::BeginRanLifeAttack.*?rangedSupplyReady=RanLifePrepareRangedSupply.*?OffensiveSkill\(\*this,skill,learned,true\).*?PreferOffensiveSkill' 'reload precedes canonical readiness and high-tier selection'
Require $taskSkill 'inline bool OffensiveSkill.*?skill && HunterSkillBranchAllowed\(actor,skill\)' 'offensive casts require the selected branch'
Require $taskProgression 'TryAllocateHunterBuildStat\(actor,settings.rebuildStats\).*?HunterSkillBranchAllowed\(actor,skill\).*?CHECKLEARNABLE_SKILL' 'progression uses the stable build and native learn checks'
Require $taskProgression 'GetPrivateProfileIntA\("Progression","RebuildStats",0,path\)' 'historical stat redistribution remains explicit opt-in'
Require $taskIntegrated 'candidateTier=slot==actor.GetCurRHand\(\).*?HunterWeaponSupportTier.*?equippedTier>candidateTier' 'weapon skill compatibility precedes price only for the active right hand'
Require $taskHunt 'BOOL GLChar::TryRanLifeSelfBuff.*?TryHunterPartyBuff.*?supportScheduled=true' 'party buff attempt is wired into idle support maintenance'
Require $taskHunt 'BOOL GLChar::IsRanLifeSelfBuffCast.*?IsHunterPartyBuffCast.*?ISHAVE_BUFF' 'the skill impact frame validates accepted party support'
Require $taskHunt 'BOOL GLChar::StopRanLifeCombat.*?CancelHunterPartyBuff\(\*this\).*?m_sHITARRAY.clear' 'combat stop revokes pending party effects'
Require $taskRequest 'bRanLifePartyBuff.*?IsHunterPartyBuffRequest.*?!bRanLifeMob && !bRanLifeSelfBuff && !bRanLifePartyBuff' 'peace exception requires the exact armed party request'
Require $taskChar 'GLACTOR\* pACTOR = m_pGLGaeaServer->GetTarget.*?IsRanLifePersistent\(\) && pSkill->m_sBASIC.emIMPACT_SIDE==SIDE_OUR.*?IsHunterPartyBuffTarget' 'per-target native skill effects are fenced for AI support'
Require $taskLandHeader 'struct SSKILLACTEX.*?bRanLifeSupportProof.*?SourceLease\[37\].*?bRanLifeSupportProof\(false\)' 'internal effects default to an unmarked legacy path'
Require $taskLand 'void GLLandMan::RegSkillActEx.*?SSKILLACTEX queued\(sACTEX\).*?CaptureHunterPartyBuffEffect.*?push_back\(queued\).*?DoSkillActEx\(queued\)' 'both queued and immediate effects carry immutable ownership proof'
Require $taskLand 'void GLLandMan::DoSkillActEx[^\{]*\{\s*if \(!RanLife::VerifyHunterPartyBuffEffect.*?RECEIVE_SKILLFACT' 'proof is verified before any native delayed effect'
'PASS 13 source-wiring checks. Static wiring only; no game/server/SQL executed.'

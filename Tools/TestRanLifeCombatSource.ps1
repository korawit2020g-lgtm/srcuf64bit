param([Parameter(Mandatory=$true)][string]$Stage)
$ErrorActionPreference = 'Stop'
$combatStage = $Stage
$combatRoot = Split-Path -Parent $PSScriptRoot
# Reuse the original movement proof and its token-preserving function reader.
. (Join-Path $PSScriptRoot 'TestRanLifeSource.ps1') -Stage 'D:\srcuf\_Package\ชีวิตของแรน\M1A-20261017-1810'
# Extraction proof uses the immutable pre-M1B baseline, not this hotfix's current-source backup.
$combatProofBaseline = 'D:\srcuf\_Package\ชีวิตของแรน\M1B-Combat-20261017-192439\Before\srcuf'
$old = Read-RanLifeLegacy (Join-Path $combatProofBaseline 'Lib_Client\G-Logic\GLCharMsg.cpp')
$new = Read-RanLifeLegacy (Join-Path $combatRoot 'Lib_Client\G-Logic\GLCharMsg.cpp')
$beforeAttack = Get-RanLifeFunction $old 'inline HRESULT GLChar::MsgAttack ('
$afterAttack = Get-RanLifeFunction $new 'inline HRESULT GLChar::MsgAttack ('
$helper = Get-RanLifeFunction $new 'HRESULT GLChar::BeginNormalAttack ('
$split = $beforeAttack.IndexOf('m_dwANISUBSELECT = pNetMsg->dwAniSel;', [StringComparison]::Ordinal)
if ($split -lt 0) { throw 'Original attack application not found' }
$expectedEntry = $beforeAttack.Substring(0,$split) + 'return BeginNormalAttack ( pNetMsg->emTarCrow, pNetMsg->dwTarID, pNetMsg->dwAniSel );' + "`n}"
$expectedBody = $beforeAttack.Substring($split).Replace('pNetMsg->dwAniSel','animation').Replace('pNetMsg->emTarCrow','targetCrow').Replace('pNetMsg->dwTarID','targetID')
$expectedHelper = 'HRESULT GLChar::BeginNormalAttack ( EMCROW targetCrow, DWORD targetID, DWORD animation )' + "`n{`n" + $expectedBody
if ((Normalize-RanLifeCode $afterAttack) -cne (Normalize-RanLifeCode $expectedEntry) -or
    (Normalize-RanLifeCode $helper) -cne (Normalize-RanLifeCode $expectedHelper)) {
    throw 'Player normal attack entry/application differs beyond extracting typed parameters'
}
$oldChar = Read-RanLifeLegacy (Join-Path $combatProofBaseline 'Lib_Client\G-Logic\GLChar.cpp')
$newChar = Read-RanLifeLegacy (Join-Path $combatRoot 'Lib_Client\G-Logic\GLChar.cpp')
$oldProcess = Get-RanLifeFunction $oldChar 'BOOL GLChar::AttackProcess ('
$newProcess = Get-RanLifeFunction $newChar 'BOOL GLChar::AttackProcess ('
$guard = 'if (IsServerAI() && !m_pGLGaeaServer->ValidateRanLifeHit(*this)) { m_sHITARRAY.clear(); TurnAction(GLAT_IDLE); return FALSE; }'
$normalizedNew = Normalize-RanLifeCode $newProcess
$normalizedGuard = Normalize-RanLifeCode $guard
if (-not $normalizedNew.Contains($normalizedGuard) -or
    $normalizedNew.Replace($normalizedGuard,'') -cne (Normalize-RanLifeCode $oldProcess)) {
    throw 'AttackProcess differs beyond the server-AI-only hit guard'
}
$oldDeathReward = Get-RanLifeFunction $oldChar 'void GLChar::GenerateReward ('
$newDeathReward = Get-RanLifeFunction $newChar 'void GLChar::GenerateReward ('
$deathGuard = Normalize-RanLifeCode 'if (IsServerAI()) { m_nDECEXP = 0; return; }'
$normalizedDeath = Normalize-RanLifeCode $newDeathReward
if (-not $normalizedDeath.Contains($deathGuard) -or
    $normalizedDeath.Replace($deathGuard,'') -cne (Normalize-RanLifeCode $oldDeathReward)) {
    throw 'Player death reward path changed beyond the transient-AI-only early return'
}
$oldFalling = Get-RanLifeFunction $oldChar 'void GLChar::DoFalling ()'
$newFalling = Get-RanLifeFunction $newChar 'void GLChar::DoFalling ()'
$fallingGuard = Normalize-RanLifeCode @'
if (IsServerAI())
{
    m_nDECEXP = 0; m_sHITARRAY.clear(); m_actorMove.Stop();
    m_TargetID = STARGETID(CROW_PC, GAEAID_NULL);
    SetSTATE(EM_ACT_DIE);
    GLMSG::SNET_ACTION_BRD falling;
    falling.emCrow = CROW_PC; falling.dwID = m_dwGaeaID; falling.emAction = GLAT_FALLING;
    SendMsgViewAround((NET_MSG_GENERIC*)&falling);
    TurnAction(GLAT_FALLING);
    return;
}
'@
$normalizedFalling = Normalize-RanLifeCode $newFalling
if (-not $normalizedFalling.Contains($fallingGuard) -or
    $normalizedFalling.Replace($fallingGuard,'') -cne (Normalize-RanLifeCode $oldFalling)) {
    throw 'Player falling path changed beyond the ephemeral-AI-only visual death branch'
}
$paths = @('Lib_Client\G-Logic\GLChar.h','Lib_Client\G-Logic\GLChar.cpp','Lib_Client\G-Logic\GLCharMsg.cpp',
    'Lib_Client\G-Logic\GLGaeaServer.h','Lib_Client\G-Logic\GLGaeaServer.cpp','Lib_Client\G-Logic\GLCrow.h',
    'Lib_Client\G-Logic\GLCrow.cpp','Lib_Client\G-Logic\GLCrowGenerateReward.cpp','Lib_Network\s_CFieldServerMsg.cpp')
$latin = [Text.Encoding]::GetEncoding(28591)
foreach ($file in $paths) {
    foreach ($root in @('D:\srcuf','D:\srcuf64bit')) {
        $beforePath = Join-Path $combatStage ('Before\' + (Split-Path -Leaf $root) + '\' + $file)
        $bytesBefore = [IO.File]::ReadAllBytes($beforePath)
        $bytesAfter = [IO.File]::ReadAllBytes((Join-Path $root $file))
        if ([Convert]::ToBase64String([byte[]]@($bytesBefore | Where-Object { $_ -gt 127 })) -cne
            [Convert]::ToBase64String([byte[]]@($bytesAfter | Where-Object { $_ -gt 127 }))) {
            throw "Original legacy non-ASCII bytes changed: $root $file"
        }
    }
    $source = Read-RanLifeLegacy (Join-Path 'D:\srcuf' $file)
    $build = Read-RanLifeLegacy (Join-Path 'D:\srcuf64bit' $file)
    if ($file -eq 'Lib_Client\G-Logic\GLCrow.cpp') {
        # This pre-existing modern-tree linker fix is intentionally retained.
        $source = $source.Replace('inline HRESULT GLCrow::MoveTo','HRESULT GLCrow::MoveTo')
    }
    if ($source -cne $build) { throw "Build/source mismatch: $file" }
}
foreach ($file in @('RanLifeHunt.h','RanLifeHuntField.cpp','RanLifeField.cpp')) {
    $relative = 'Lib_Client\G-Logic\RanLife\' + $file
    if ((Get-FileHash -LiteralPath (Join-Path 'D:\srcuf' $relative)).Hash -ne
        (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $relative)).Hash) { throw "Combat mirror differs: $file" }
}
[xml]$legacy = Get-Content -Raw -LiteralPath (Join-Path $combatRoot 'Lib_Client\Lib_Client.vcproj')
[xml]$modern = Get-Content -Raw -LiteralPath 'D:\srcuf64bit\Lib_Client\Lib_Client.vcxproj'
foreach ($file in @('RanLifeHunt.h','RanLifeHuntField.cpp')) {
    if (@($legacy.SelectNodes('//File') | Where-Object { $_.RelativePath.EndsWith('\RanLife\' + $file) }).Count -ne 1 -or
        @($modern.SelectNodes('//*[@Include]') | Where-Object { $_.Include.EndsWith('\RanLife\' + $file) }).Count -ne 1) {
        throw "Missing/duplicate project registration: $file"
    }
}
$adapter = Read-RanLifeLegacy (Join-Path $combatRoot 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp')
if ($adapter -notmatch 'BeginNormalAttack\(CROW_MOB, mobID, 0\)' -or
    $adapter -match '\bMsgAttack\s*\(' -or $adapter -notmatch 'hunt->AllowsHit\(view,mob\)' -or
    $adapter -notmatch 'mob->m_dwRanLifeSerial != target\.generation') { throw 'Combat adapter gates changed' }
$messages = Read-RanLifeLegacy (Join-Path $combatRoot 'Lib_Network\s_CFieldServerMsg.cpp')
if ($messages -notmatch 'radius < 50 \|\| radius > 300 \|\| strtok\(NULL, seps\)' -or
    $messages -notmatch 'pMsg->bLocalOrigin\s*&&\s*nmg->nType == NET_MSG_AI_ADMIN_LOCAL') { throw 'Console/local origin gates missing' }
foreach ($entry in (Get-Content -Raw -LiteralPath (Join-Path $combatStage 'QA\passed-packages-before.json') | ConvertFrom-Json)) {
    if ((Get-FileHash -LiteralPath $entry.Path).Hash -ne $entry.Hash) { throw "Tested package changed: $($entry.Path)" }
}
Write-Output 'PASS: player attack/death reward token-equivalence; hit-frame AI guard only; legacy bytes; source/build mirrors (existing modern MoveTo fix retained); local hunt commands; mob incarnation; no client attack injection; prior passed packages unchanged.'

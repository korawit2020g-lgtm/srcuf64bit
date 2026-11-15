param(
    [string]$X86Root = 'D:\srcuf',
    [string]$X64Root = 'D:\srcuf64bit',
    [switch]$X86Only
)

$ErrorActionPreference = 'Stop'
$checks = 0

function Assert-Contains([string]$Text, [string]$Needle, [string]$Label) {
    if (-not $Text.Contains($Needle)) { throw "FAIL: $Label" }
    $script:checks++
}

function Assert-NotContains([string]$Text, [string]$Needle, [string]$Label) {
    if ($Text.Contains($Needle)) { throw "FAIL: $Label" }
    $script:checks++
}

$pairs = @(@{ Name = 'x86'; Root = $X86Root })
if (-not $X86Only -and $X64Root) {
    $pairs += @{ Name = 'x64'; Root = $X64Root }
}

$sections = @{}
foreach ($pair in $pairs) {
    $headerPath = Join-Path $pair.Root 'Lib_Network\s_COdbcManager.h'
    $sourcePath = Join-Path $pair.Root 'Lib_Network\s_COdbcGameChaCreate.cpp'
    $header = Get-Content -Raw -LiteralPath $headerPath
    $source = Get-Content -Raw -LiteralPath $sourcePath

    Assert-Contains $header 'AcquireRanLifeProvisionLease' "$($pair.Name) provision lease declaration"
	Assert-Contains $header 'ListRanLifeIdentities' "$($pair.Name) population registry list declaration"
    Assert-Contains $header 'PrepareRanLifeCharacterData' "$($pair.Name) clean template declaration"
    Assert-Contains $source 'LifecycleState=0 AND ChaNum IS NULL' "$($pair.Name) provisioning state gate"
    Assert-Contains $source 'LeaseToken=@Token AND R.LeaseUntil>=GETDATE()' "$($pair.Name) bind lease ownership"
    Assert-Contains $source 'CONVERT(nvarchar(33),ChaName)=R.AIName' "$($pair.Name) bind name ownership"
    Assert-Contains $source 'LifecycleState=1 AND LeaseToken IS NULL' "$($pair.Name) runtime lease ready gate"
    Assert-Contains $source 'GLCHARLOGIC sAI;' "$($pair.Name) normal character logic object"
    Assert-Contains $source 'sAI.INIT_NEW_CHAR' "$($pair.Name) normal character initialization"
    Assert-Contains $source 'sTemplate.GETCHARINDEX()' "$($pair.Name) template class selector"
    Assert-Contains $source '"CREATE_IN_PROGRESS"' "$($pair.Name) create-in-progress marker"
    Assert-Contains $source '"CREATE_COMPLETE"' "$($pair.Name) create-complete marker"
    Assert-Contains $source 'ChaInfo exists without a completed Ran Life provisioning marker.' "$($pair.Name) partial-create fail closed"
    Assert-Contains $source 'int COdbcManager::ProvisionRanLifeCharacter' "$($pair.Name) guarded provisioning coordinator"
	Assert-Contains $source 'int COdbcManager::ListRanLifeIdentities' "$($pair.Name) bounded population registry reader"
	Assert-Contains $source 'dwMaximumCount > 500' "$($pair.Name) population registry limit"
	Assert-Contains $source 'ORDER BY UserNum' "$($pair.Name) deterministic population registry order"
    Assert-Contains $source 'bool COdbcManager::VerifyRanLifeCharacterStorage' "$($pair.Name) storage verifier"
    Assert-Contains $source 'ISNULL(DATALENGTH(C.ChaSkills),0)>0' "$($pair.Name) character blob verification"
    Assert-Contains $source 'EXISTS(SELECT 1 FROM dbo.UserInven AS U' "$($pair.Name) account inventory verification"
    Assert-NotContains $source 'dwFieldServerID == 0' "$($pair.Name) field zero is a valid first Field Server ID"

    $prepareStart = $source.IndexOf('int COdbcManager::PrepareRanLifeCharacterData')
    $prepareEnd = $source.IndexOf('int COdbcManager::ProvisionRanLifeCharacter', $prepareStart)
    if ($prepareStart -lt 0 -or $prepareEnd -le $prepareStart) {
        throw "FAIL: $($pair.Name) prepare section boundaries"
    }
    $prepare = $source.Substring($prepareStart, $prepareEnd - $prepareStart)
    Assert-NotContains $prepare 'CreateNewCharacter(' "$($pair.Name) preflight must not create DB rows"
    Assert-Contains $prepare 'sIdentity.szAIName' "$($pair.Name) reserved AI name"
    Assert-Contains $prepare 'sTemplate.m_wSchool' "$($pair.Name) template school selector"
    Assert-Contains $prepare 'sTemplate.m_wHair' "$($pair.Name) template hair selector"
    Assert-Contains $prepare 'sTemplate.m_wFace' "$($pair.Name) template face selector"
    Assert-Contains $prepare 'sTemplate.m_wHairColor' "$($pair.Name) template hair color selector"
    Assert-Contains $prepare 'sTemplate.m_wSex' "$($pair.Name) template sex selector"
    Assert-Contains $prepare 'sTemplate.m_fScaleRange' "$($pair.Name) template scale selector"
    Assert-NotContains $prepare 'sAI.m_wLevel = sTemplate' "$($pair.Name) no level copy"
    Assert-NotContains $prepare 'sAI.m_sStats = sTemplate' "$($pair.Name) no stat copy"
    Assert-NotContains $prepare 'sAI.m_sExperience = sTemplate' "$($pair.Name) no experience copy"
    Assert-NotContains $prepare 'sAI.m_dwSkillPoint = sTemplate' "$($pair.Name) no skill-point copy"
    Assert-NotContains $prepare 'sAI.m_ExpSkills = sTemplate' "$($pair.Name) no learned-skill copy"
    Assert-NotContains $prepare 'sAI.m_PutOnItems' "$($pair.Name) no equipped-item copy"
    Assert-NotContains $prepare 'sAI.m_cInventory.Assign' "$($pair.Name) no inventory copy"
    Assert-NotContains $prepare 'sAI.m_cQuestPlay' "$($pair.Name) no quest copy"
    Assert-NotContains $prepare 'sAI.m_mapCharged' "$($pair.Name) no charged-item copy"
    Assert-NotContains $prepare 'sAI.m_mapItemShop' "$($pair.Name) no item-shop copy"
    Assert-NotContains $prepare 'sAI.m_mapActivity' "$($pair.Name) no activity copy"
    Assert-NotContains $prepare 'sAI.m_mapCodex' "$($pair.Name) no codex copy"
    Assert-NotContains $prepare 'sAI.m_lnMoney = sTemplate' "$($pair.Name) no money copy"

    $marker = 'bool COdbcManager::BindRanLifeCharacter'
    $markerAt = $source.IndexOf($marker)
    if ($markerAt -lt 0) { throw "FAIL: $($pair.Name) persistence section marker" }
    $sections[$pair.Name] = $source.Substring($markerAt)
}

if ($sections.ContainsKey('x64')) {
    if ($sections.x86 -cne $sections.x64) {
        throw 'FAIL: x86/x64 persistence sections differ'
    }
    $checks++
}

Write-Host "RanLife persistence source checks passed: $checks"

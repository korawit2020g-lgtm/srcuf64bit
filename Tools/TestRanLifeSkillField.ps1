param(
    [string]$Output='F:\srcuf64bit\test-results\SkillField',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
# Reuse metadata runner solely for its actual-enum fixture. Its own tests also
# establish that the mock schema used below still compiles the real policy.
& (Join-Path $PSScriptRoot 'TestRanLifeSkillMetadata.ps1') -Output (Join-Path $Output 'Metadata') -Architecture $Architecture
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp'))
$integrated=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
$charSource=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLChar.cpp'))
function Assert-SourceContract([string]$text,[string]$pattern,[string]$reason){
    if(![regex]::IsMatch($text,$pattern,[Text.RegularExpressions.RegexOptions]::Singleline)){
        throw "Skill runtime wiring contract failed: $reason"
    }
}
Assert-SourceContract $charSource 'const bool ranLifeHunterFrameReady=ranLifeHunterPotionOwner && !RanLife::IsCommerceBusy\(\*this\);.*?if\s*\(ranLifeHunterFrameReady\)\s*RanLife::TryHunterF6Potion\(\*this,60,30,30\).*?if\s*\(ranLifeHunterFrameReady && m_pGLGaeaServer &&\s*!RanLife::HasHunterMobSkillPendingEffects\(\*m_pGLGaeaServer,\*this\)\).*?FrameHunterPartySupport\(\*m_pGLGaeaServer,\*this,GetTickCount\(\)\)' 'F6 and realtime SPI support run per actor with commerce/delayed-skill ownership fenced'
Assert-SourceContract $integrated 'void\s+MaintainActor\s*\(.*?MaintainHunterPotions\(field,actor,now\).*?MaintainHunterProgression\(field,actor\).*?if\s*\(RanLife::TryHunterF5BuffItem\(actor,now\)\s*\|\|\s*actor\.TryRanLifeSelfBuff\(now\)\).*?MaintainTacticalActor' 'durable medicine precedes progression and F5 support precedes tactical mode'
Assert-SourceContract $source 'const\s+bool\s+support\s*=\s*actor->IsRanLifeSelfBuffAction\(\)\s*!=\s*FALSE\s*\|\|\s*RanLife::HasHunterPartySupportPending\(m_field,\*actor\).*?view\.supporting\s*=\s*support\s*;.*?view\.attacking\s*=.*?GLAT_ATTACK.*?GLAT_SKILL\)\s*&&\s*!support' 'support snapshot is derived from active or pending strong party proof'
Assert-SourceContract $source 'view\.busy\s*=\s*actor->IsACTION\(GLAT_SHOCK\)\s*\|\|\s*support\s*\|\|\s*actor->IsRanLifeMobSkillCast\(\)\s*!=\s*FALSE\s*\|\|\s*RanLife::HasHunterMobSkillPendingEffects\(m_field,\*actor\)\s*;' 'offensive active/delayed AoE busy state remains separate from support snapshot'
Assert-SourceContract $source 'BOOL\s+GLGaeaServer::StartRanLifeHunt\s*\(.*?if\s*\(actor->IsRanLifeSelfBuffAction\(\)\)\s*return\s+FALSE\s*;.*?actor->TryRanLifeSelfBuff\(GetTickCount\(\)\).*?m_ranLifeHunts\.Start' 'hunt registration defers while support is pending and may open with a buff'
Assert-SourceContract $source 'BOOL\s+GLChar::IsRanLifeSelfBuffCast\s*\(\s*\).*?!ISHAVE_BUFF\(m_idACTIVESKILL,learned->wLevel\+1\).*?IsRanLifeSelfBuffAction\(\)' 'applied support is not recast on every animation loop'
Assert-SourceContract $source 'BOOL\s+GLChar::TryRanLifeSelfBuff\s*\(.*?state->supportCursor\s*=\s*learned\.sNativeID\.dwID\s*;.*?MsgReqSkill' 'support rotation advances even when canonical cast rejects the selected skill'
Assert-SourceContract $source 'BOOL\s+GLChar::CanUseRanLifeSelfBuff\s*\(.*?!CanRunRanLifeHunt\(\)\s*\|\|\s*!m_pGLGaeaServer->IsRanLifeHuntEnabled\(GetRanLifeUserNum\(\)\)\)\s*return\s+FALSE' 'PvE admission and active hunt deployment are both required; tactical admission is not an alternative'
Assert-SourceContract $source 'BOOL\s+GLChar::BeginRanLifeAttack\s*\(.*?TryPartyBuffBeforeRanLifeAttack\(\*this,GetTickCount\(\)\).*?PrepareHunterMobSkillRequest.*?ArmHunterMobSkillCast.*?MsgReqSkill.*?ConfirmHunterMobSkillCast.*?state->lastTargets=m_wTARNUM;.*?if\(m_wTARNUM>1\)\+\+state->multiCasts;' 'AoE counters update only after canonical request and exact accepted-target confirmation'
'Skill runtime support/offensive wiring: PASS 9 source contracts'
function Extract-Method([string]$name){
    $prefix=if($name -eq 'IsRanLifeOffensiveTargetInRange'){'bool GLChar::'+$name+'('}elseif($name -eq 'GetRanLifeHuntBlockReason'){'const char* GLChar::'+$name+' ('}else{'BOOL GLChar::'+$name+' ('}
    $start=$source.IndexOf($prefix,[StringComparison]::Ordinal)
    if($start -lt 0){throw "Production method missing: $name"}
    $open=$source.IndexOf('{',$start,[StringComparison]::Ordinal)
    $depth=0
    for($i=$open;$i -lt $source.Length;++$i){
        if($source[$i] -eq '{'){++$depth}
        elseif($source[$i] -eq '}'){
            --$depth
            if($depth -eq 0){return $source.Substring($start,$i-$start+1)}
        }
    }
    throw "Unclosed production method: $name"
}
$methods=@('GetRanLifeHuntBlockReason','CanRunRanLifeHunt','IsRanLifeOffensiveTargetInRange','CanUseRanLifeSelfBuff','IsRanLifeSelfBuffAction','IsRanLifeSelfBuffCast','TryRanLifeSelfBuff','IsRanLifeMobInRange','BeginRanLifeAttack')
$underTest=($methods|ForEach-Object{Extract-Method $_}) -join "`r`n`r`n"
# Keep the formerly shipped gate as a negative control. This is the actual
# production admission method with only its ammo exception removed.
$oldAdmission=(Extract-Method 'GetRanLifeHuntBlockReason').Replace('GetRanLifeHuntBlockReason (','GetRanLifeHuntBlockReasonOld (')
$ammoGate='if \(item && item->sDrugOp\.bInstance &&\s*item->sBasicOp\.emItemType!=ITEM_ARROW &&\s*item->sBasicOp\.emItemType!=ITEM_CHARM &&\s*item->sBasicOp\.emItemType!=ITEM_BULLET\) return "instance-weapon";'
if([regex]::Matches($oldAdmission,$ammoGate).Count -ne 1){throw 'Exact native-ammo admission gate missing or changed'}
$oldAdmission=[regex]::Replace($oldAdmission,$ammoGate,'if (item && item->sDrugOp.bInstance) return "instance-weapon";')
$underTest+="`r`n`r`n"+$oldAdmission
$itemDefinitions=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLItemDef.h'))
$itemEnum=[regex]::Match($itemDefinitions,'enum\s+EMITEM_TYPE\s*\{.*?\};',[Text.RegularExpressions.RegexOptions]::Singleline)
if(-not $itemEnum.Success){throw 'Native item type enum missing'}
$skillMessage=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLCharSkillMsg.cpp'))
$geometryStart=$skillMessage.IndexOf('bool GLChar::IsSkillTargetInRange (',[StringComparison]::Ordinal)
if($geometryStart -lt 0){throw 'Canonical skill geometry method missing'}
$geometryOpen=$skillMessage.IndexOf('{',$geometryStart,[StringComparison]::Ordinal)
$geometryDepth=0;$nativeGeometry=$null
for($i=$geometryOpen;$i -lt $skillMessage.Length;++$i){
    if($skillMessage[$i] -eq '{'){++$geometryDepth}
    elseif($skillMessage[$i] -eq '}'){
        --$geometryDepth
        if($geometryDepth -eq 0){$nativeGeometry=$skillMessage.Substring($geometryStart,$i-$geometryStart+1);break}
    }
}
if(-not $nativeGeometry){throw 'Canonical skill geometry bounds invalid'}
$nativeGeometry=$nativeGeometry.Replace('bool GLChar::IsSkillTargetInRange (','bool GLChar::TestNativeSkillTargetInRange (')
$peaceStart=$skillMessage.IndexOf('HRESULT GLChar::MsgReqSkill (',[StringComparison]::Ordinal)
$peaceEnd=$skillMessage.IndexOf('bool bFreePKMap',$peaceStart,[StringComparison]::Ordinal)
if($peaceStart -lt 0 -or $peaceEnd -le $peaceStart){throw 'Canonical skill peace-prefix source bounds missing'}
# Extract the real packet validator and unchanged peace policy; rename only
# the harness entry point and return before unrelated PvP data.
$packetStart=$skillMessage.IndexOf('static bool IsValidSkillRequestPacket(', [StringComparison]::Ordinal)
if($packetStart -lt 0 -or $packetStart -ge $peaceStart){throw 'Canonical packet validator source bounds missing'}
$packetValidator=$skillMessage.Substring($packetStart,$peaceStart-$packetStart)
$peaceGate=$skillMessage.Substring($peaceStart,$peaceEnd-$peaceStart)
$peaceGate=$peaceGate.Replace('HRESULT GLChar::MsgReqSkill (','HRESULT GLChar::TestCanonicalPeaceGate (')
$peaceGate=$packetValidator+$peaceGate+"return S_OK;`r`n}`r`n"
$metadataTest=[IO.File]::ReadAllText((Join-Path $root 'Tests\RanLifeSkillMetadataTests.cpp'))
$fixtureEnd=$metadataTest.IndexOf('static unsigned long checks')
if($fixtureEnd -lt 0){throw 'Metadata test fixture boundary missing'}
$fixture=$metadataTest.Substring(0,$fixtureEnd)
$fixture=$fixture.Replace('typedef unsigned long DWORD;','')
$fixture=$fixture.Replace('DWORD dwMAXLEVEL;','SNATIVEID sNATIVEID; WORD wTARRANGE; DWORD dwMAXLEVEL;')
$fixture=$fixture.Replace('WORD wTARNUM,wUSE_ARROWNUM,wUSE_CHARMNUM,wUSE_BULLETNUM;','WORD wTARNUM,wUSE_ARROWNUM,wUSE_CHARMNUM,wUSE_BULLETNUM,wAPPLYRANGE,wAPPLYANGLE;')
$metadataPath=(Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeSkillMetadata.h').Replace('\','/')
$fixture=$fixture.Replace('../Lib_Client/G-Logic/RanLife/RanLifeSkillMetadata.h',$metadataPath)
$nativeLimit=[regex]::Match([IO.File]::ReadAllText((Join-Path $root 'Lib_Engine\G-Logic\GLDefine.h')),'\bEMTARGET_NET\s*=\s*(\d+)')
if(!$nativeLimit.Success){throw 'Missing actual native target cap'}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $vc)){throw "Compiler environment missing: $vc"}
$test=Join-Path $root 'Tests\RanLifeSkillFieldTests.cpp'
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $targetOutput=Join-Path $Output $target
    New-Item -ItemType Directory -Force -Path $targetOutput|Out-Null
    Copy-Item -LiteralPath (Join-Path $Output "Metadata\$target\RanLifeSkillMetadataEnums.inc") -Destination $targetOutput
    [IO.File]::WriteAllText((Join-Path $targetOutput 'RanLifeSkillMetadataFixture.inc'),$fixture,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'RanLifeSkillFieldUnderTest.inc'),$underTest,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'RanLifeSkillItemEnums.inc'),$itemEnum.Value,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'RanLifeNativeSkillGeometryUnderTest.inc'),$nativeGeometry,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'RanLifeCanonicalPeaceGateUnderTest.inc'),$peaceGate,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'RanLifeSkillNativeTargetCap.inc'),('#define TEST_NATIVE_TARGET_CAP '+$nativeLimit.Groups[1].Value),[Text.Encoding]::UTF8)
    $exe=Join-Path $targetOutput 'RanLifeSkillFieldTests.exe'
    $obj=Join-Path $targetOutput 'RanLifeSkillFieldTests.obj'
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $vc,$target,$targetOutput,$test,$obj,$exe
    $taskRun=& cmd /d /s /c $command 2>&1;$taskExit=$LASTEXITCODE
    $taskRun|Set-Content -LiteralPath (Join-Path $targetOutput 'run.log') -Encoding utf8
    $taskRun|ForEach-Object{Write-Output $_}
    if($taskExit -ne 0){throw "Production skill Field adapter regression ($target) failed"}
    "Skill Field adapters $target /W4 /WX: PASS"
}
'Scope: actual nine GLChar methods including hunt admission, canonical geometry/peace prefix, pure Hunt and actual SkillField counters; AoE builder/Arm/Confirm and native cast/world are mocked seams with independent actual adapter tests. No DB or live game execution; no independent recovered-source mirror available.'

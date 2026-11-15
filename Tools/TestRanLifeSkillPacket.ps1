param(
    [string]$Output='F:\srcuf64bit\standalone-tests\RanLife-Skill-Packet',
    [switch]$PacketOnly,
    [string]$BaselineSkillSource='F:\srcuf64bit\_Package\ชีวิตของแรน\M5.11-SkillPolicy-20261020\Source\srcuf\Lib_Client\G-Logic\GLCharSkillMsg.cpp',
    [switch]$AllowSyntheticNegativeControl
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ine 'F:\srcuf64bit') { throw 'Run only the staged F test runner.' }
$Output=[IO.Path]::GetFullPath($Output)
if (-not $Output.StartsWith('F:\srcuf64bit\standalone-tests\',[StringComparison]::OrdinalIgnoreCase) -or $Output -match '[&|<>^%!\"]') { throw 'Test output must remain in fixed F standalone-tests.' }
$BaselineSkillSource=[IO.Path]::GetFullPath($BaselineSkillSource)
if (-not $BaselineSkillSource.StartsWith($taskRoot+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Baseline reads must stay inside the staged F tree.' }
foreach ($checkedPath in @($taskRoot,$Output,$BaselineSkillSource)) {
    $cursor=$checkedPath
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Reparse point prohibited.' }
        $cursor=[IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
}
$taskLatin=[Text.Encoding]::GetEncoding(28591)
function Read-SkillSource([string]$Path){return $taskLatin.GetString([IO.File]::ReadAllBytes($Path))}
function Get-SkillDeclaration([string]$Source,[string]$Marker){
    $taskStart=$Source.IndexOf($Marker,[StringComparison]::Ordinal)
    if($taskStart -lt 0){throw "Declaration not found: $Marker"}
    $taskBrace=$Source.IndexOf('{',$taskStart,[StringComparison]::Ordinal)
    if($taskBrace -lt 0){throw "Declaration body not found: $Marker"}
    $taskDepth=0
    for($taskAt=$taskBrace;$taskAt -lt $Source.Length;++$taskAt){
        if($Source[$taskAt] -eq '{'){++$taskDepth}
        elseif($Source[$taskAt] -eq '}'){
            --$taskDepth
            if($taskDepth -eq 0){
                $taskFinish=$taskAt+1
                if($taskFinish -lt $Source.Length -and $Source[$taskFinish] -eq ';'){++$taskFinish}
                return $Source.Substring($taskStart,$taskFinish-$taskStart)
            }
        }
    }
    throw "Unbalanced declaration: $Marker"
}
function Extract-SkillPacket([string]$Root){
    $taskNet=Read-SkillSource (Join-Path $Root 'Lib_Network\s_NetGlobal.h')
    $taskDefine=Read-SkillSource (Join-Path $Root 'Lib_Engine\G-Logic\GLDefine.h')
    $taskAnimation=Read-SkillSource (Join-Path $Root 'Lib_Engine\Meshs\DxAniKeys.h')
    $taskPacket=Read-SkillSource (Join-Path $Root 'Lib_Client\G-Logic\GLContrlSkillMsg.h')
    $taskActiveNet=[regex]::Replace($taskNet,'(?s)/\*.*?\*/','')
    $taskBase=[regex]::Match($taskActiveNet,'(?m)^#define\s+NET_MSG_BASE\s+\d+').Value
    $taskControl=[regex]::Match($taskActiveNet,'(?m)^#define\s+NET_MSG_GCTRL\s+\(NET_MSG_BASE\s*\+\s*\d+\)').Value
    $taskMessage=[regex]::Match($taskActiveNet,'(?m)^\s*NET_MSG_GCTRL_REQ_SKILL\s*=\s*\(NET_MSG_GCTRL\s*\+\s*\d+\),').Value
    $taskNullNative=[regex]::Match($taskDefine,'(?m)^inline SNATIVEID NATIVEID_NULL\(\)[^\r\n]+').Value
    if(-not $taskBase -or -not $taskControl -or -not $taskMessage -or -not $taskNullNative){throw 'Actual skill constants not found'}
    $taskParts=@($taskBase,$taskControl,"enum EMNET_MSG { $taskMessage };",
        (Get-SkillDeclaration $taskNet 'struct NET_MSG_GENERIC'),
        (Get-SkillDeclaration $taskDefine 'struct SNATIVEID'),$taskNullNative,
        (Get-SkillDeclaration $taskDefine 'enum EMCROW'),
        (Get-SkillDeclaration $taskDefine 'enum EM_TARGETCONST'),
        (Get-SkillDeclaration $taskDefine 'struct STARGETID'),
        (Get-SkillDeclaration $taskDefine 'struct STARID'),
        (Get-SkillDeclaration $taskAnimation 'enum EMANI_MAINTYPE'),
        (Get-SkillDeclaration $taskAnimation 'enum EMANI_SUBTYPE'),
        'namespace GLMSG {', '#pragma pack(push,1)',
        (Get-SkillDeclaration $taskPacket ("struct SNETPC_REQ_SKILL"+"`r`n")),
        '#pragma pack(pop)', '}')
    # Comments are diagnostic text only; remove them to avoid legacy codepage
    # interpretation by the modern isolated compiler. All C++ tokens remain.
    return [regex]::Replace([regex]::Replace(($taskParts -join "`n"),'(?s)/\*.*?\*/',''),'(?m)//[^\r\n]*','')
}
function Extract-SkillGuard([string]$Root){
    $taskSkill=Read-SkillSource (Join-Path $Root 'Lib_Client\G-Logic\GLCharSkillMsg.cpp')
    $taskValidator=Get-SkillDeclaration $taskSkill 'static bool IsValidSkillRequestPacket('
    $taskMethod=Get-SkillDeclaration $taskSkill 'HRESULT GLChar::MsgReqSkill ('
    $taskMethod=[regex]::Replace([regex]::Replace($taskMethod,'(?s)/\*.*?\*/',''),'(?m)//[^\r\n]*','')
    $taskBody=$taskMethod.Substring($taskMethod.IndexOf('{',[StringComparison]::Ordinal)+1)
    # An anchored first-statement contract proves no cast, actor mutation or
    # target read precedes the exact production validator in the real handler.
    $taskGuard=[regex]::Match($taskBody,'^\s*(if\s*\(\s*!IsValidSkillRequestPacket\(nmg\)\s*\)\s*return E_FAIL;)')
    if(-not $taskGuard.Success){throw 'The actual packet validator must be the first handler statement'}
    return $taskValidator+"`nstatic unsigned actualActorMutations=0;`n"+
        'static HRESULT ActualSkillSizeGuard(NET_MSG_GENERIC* nmg) {'+"`n"+$taskGuard.Groups[1].Value+
        "`n++actualActorMutations;`nreturn S_OK;`n}`n"
}
$taskExtracted=Extract-SkillPacket $taskRoot
$taskGuard=Extract-SkillGuard $taskRoot
'Independent source mirror comparison: NOT PERFORMED; current packet and guard are extracted only from the staged F tree.'
if (Test-Path -LiteralPath $BaselineSkillSource -PathType Leaf) {
    $taskBaseline=Read-SkillSource $BaselineSkillSource
    $taskBaselineMethod=Get-SkillDeclaration $taskBaseline 'HRESULT GLChar::MsgReqSkill ('
    $taskBaselineGuard=[regex]::Match($taskBaselineMethod,'\{\s*(if\s*\(\s*!nmg\s*\|\|\s*nmg->dwSize\s*!=\s*sizeof\(GLMSG::SNETPC_REQ_SKILL\)\s*\)\s*return E_FAIL;)')
    if(-not $taskBaselineGuard.Success){throw 'The negative-control baseline must contain the prior exact-size production guard'}
    $taskNegativeGuard=$taskBaselineGuard.Groups[1].Value
    "Historical negative-control clause extracted from staged file: $BaselineSkillSource"
} elseif ($AllowSyntheticNegativeControl) {
    $taskNegativeGuard='if (!nmg || nmg->dwSize != sizeof(GLMSG::SNETPC_REQ_SKILL)) return E_FAIL;'
    'HISTORICAL_BASELINE_NOT_VERIFIED: baseline file missing; using an explicitly authorized SYNTHETIC strict-size negative-control fixture. Any test-fixture wording about prior production does not verify a historical production body.'
} else {
    throw 'Historical baseline missing. Supply a verified staged F baseline, or explicitly opt into -AllowSyntheticNegativeControl for fixture-only regression.'
}
$taskGuard+="`n"+'static HRESULT LegacySkillSizeGuard(NET_MSG_GENERIC* nmg) {'+"`n"+
    $taskNegativeGuard+"`nreturn S_OK;`n}`n"
'Current staged compact/full validator and first-handler-statement source contract: PASS; independent mirror NOT checked.'
$taskHelper=''
if(-not $PacketOnly){
    $taskRelative='Lib_Client\G-Logic\RanLife\RanLifeSkillField.inl'
    $taskSkillSource=Read-SkillSource (Join-Path $taskRoot $taskRelative)
    $taskHelper=Get-SkillDeclaration $taskSkillSource 'inline bool PrepareSkillRequest('
    if($taskHelper -notmatch 'request\.ADDTARGET\(crow,\s*targetID\)' -or
        $taskHelper -notmatch 'request\.nmg\.dwSize\s*=\s*sizeof\(request\)' -or
        $taskHelper.IndexOf('request.ADDTARGET') -gt $taskHelper.IndexOf('request.nmg.dwSize')){
        throw 'PrepareSkillRequest must normalize the local full-size header after ADDTARGET'
    }
    $taskHunt=Read-SkillSource (Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp')
    foreach($taskMarker in @('BOOL GLChar::BeginRanLifePvpAttack (','BOOL GLChar::BeginRanLifeAttack (','BOOL GLChar::TryRanLifeSelfBuff (')){
        $taskMethod=Get-SkillDeclaration $taskHunt $taskMarker
        if($taskMethod -notmatch 'RanLife::PrepareSkillRequest\(' -or $taskMethod -match 'request\.ADDTARGET\('){
            throw "All AI skill casts must use the local full-size request helper: $taskMarker"
        }
    }
    $taskMetadata=Read-SkillSource (Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife\RanLifeSkillMetadata.h')
    $taskFinite=Get-SkillDeclaration $taskMetadata 'inline bool SkillMetadataFinite('
    $taskSkillDefine=Read-SkillSource (Join-Path $taskRoot 'Lib_Client\G-Logic\GLSkillDefine.h')
    $taskMaxLevel=[regex]::Match($taskSkillDefine,'(?m)^\s*MAX_LEVEL\s*=\s*\d+,').Value
    if(-not $taskMaxLevel){throw 'Actual skill maximum level constant not found'}
    $taskHelper="namespace SKILL { enum { $taskMaxLevel }; }`nnamespace RanLife {`n"+$taskFinite+"`n"+$taskHelper+"`n}`n"
    'Actual direct-call helper and all three AI cast paths retain full-size local requests: PASS'
}
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTest=Join-Path $taskRoot 'Tests\RanLifeSkillPacketTests.cpp'
foreach($taskArch in @('x86','x64')){
    $taskDirectory=Join-Path $Output $taskArch
    $cursor=$taskDirectory
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Reparse output prohibited.' }
        $cursor=[IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
    if ((Test-Path -LiteralPath $taskDirectory) -and @(Get-ChildItem -LiteralPath $taskDirectory -Force | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count) { throw 'Reparse output child prohibited.' }
    New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'RanLifeSkillPacketUnderTest.inc'),$taskExtracted,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'RanLifeSkillGuardUnderTest.inc'),$taskGuard,[Text.Encoding]::UTF8)
    $taskDefine=''
    if(-not $PacketOnly){
        [IO.File]::WriteAllText((Join-Path $taskDirectory 'RanLifeSkillRequestUnderTest.inc'),$taskHelper,[Text.Encoding]::UTF8)
        $taskDefine='/DRANLIFE_HAVE_SKILL_REQUEST'
    }
    $taskExe=Join-Path $taskDirectory 'RanLifeSkillPacketTests.exe'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- {2} /I"{3}" "{4}" /Fo"{3}\RanLifeSkillPacketTests.obj" /Fe"{5}" && "{5}"' -f $taskVC,$taskArch,$taskDefine,$taskDirectory,$taskTest,$taskExe
    Push-Location -LiteralPath $taskDirectory
    try { & cmd /d /s /c $taskCommand } finally { Pop-Location }
    if($LASTEXITCODE -ne 0){throw "Actual $taskArch skill packet regression failed: $LASTEXITCODE"}
}
'Both Windows architectures tested identical staged packet declarations; independent mirror NOT checked; no live client/server, SQL, reward or damage test.'
if (-not (Test-Path -LiteralPath $BaselineSkillSource -PathType Leaf)) { 'HISTORICAL_BASELINE_NOT_VERIFIED: synthetic negative-control mode only.' }

param([string]$Stage = 'D:\srcuf\_Package\ชีวิตของแรน\M1A-20261017-1810')
$ErrorActionPreference = 'Stop'
$ranLifeRoot = Split-Path -Parent $PSScriptRoot
$ranLifeEncoding = [Text.Encoding]::GetEncoding(28591)
function Read-RanLifeLegacy([string]$Path) {
    $ranLifeEncoding.GetString([IO.File]::ReadAllBytes($Path)).Replace("`r`n", "`n")
}
function Get-RanLifeFunction([string]$Text, [string]$Signature) {
    $start = $Text.IndexOf($Signature, [StringComparison]::Ordinal)
    if ($start -lt 0) { throw "Missing function: $Signature" }
    $brace = $Text.IndexOf('{', $start)
    $depth = 0
    for ($index = $brace; $index -lt $Text.Length; ++$index) {
        if ($Text[$index] -eq '{') { ++$depth }
        if ($Text[$index] -eq '}') {
            --$depth
            if ($depth -eq 0) { return $Text.Substring($start, $index - $start + 1) }
        }
    }
    throw "Unclosed function: $Signature"
}
function Normalize-RanLifeCode([string]$Text) {
    # These functions contain no braces in comments/quoted strings. Preserve string
    # literals while removing comments, then normalize whitespace for token checks.
    $clean = [regex]::Replace($Text, '(?s)//[^\r\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"',
        [Text.RegularExpressions.MatchEvaluator]{ param($m)
            if ($m.Value.StartsWith('"')) { return $m.Value }
            return ''
        })
    [regex]::Replace($clean, '\s+', '')
}
$before = Read-RanLifeLegacy (Join-Path $Stage 'Before\srcuf\Lib_Client\G-Logic\GLCharMsg.cpp')
$after = Read-RanLifeLegacy (Join-Path $ranLifeRoot 'Lib_Client\G-Logic\GLCharMsg.cpp')
$oldGoto = Get-RanLifeFunction $before 'inline HRESULT GLChar::MsgGoto'
$newGoto = Get-RanLifeFunction $after 'inline HRESULT GLChar::MsgGoto'
$helper = Get-RanLifeFunction $after 'BOOL GLChar::BeginMovePath'
$split = $oldGoto.IndexOf('m_TargetID.vPos = pNetMsg->vTarPos;', [StringComparison]::Ordinal)
if ($split -lt 0) { throw 'Original move body not found.' }
$oldTail = $oldGoto.Substring($split)
$expectedGoto = $oldGoto.Substring(0, $split) + "BeginMovePath ( pNetMsg->vTarPos );`nreturn S_OK;`n}"
$expectedHelper = "BOOL GLChar::BeginMovePath ( const D3DXVECTOR3& target )`n{`n" +
    $oldTail.Replace('m_TargetID.vPos = pNetMsg->vTarPos;', 'm_TargetID.vPos = target;').Replace('return S_OK;', 'return bSucceed;')
if ((Normalize-RanLifeCode $newGoto) -cne (Normalize-RanLifeCode $expectedGoto)) {
    throw 'Player MsgGoto differs beyond extracting the shared move application.'
}
if ((Normalize-RanLifeCode $helper) -cne (Normalize-RanLifeCode $expectedHelper)) {
    throw 'Shared movement application differs from the original player path.'
}
$fieldMsg = Read-RanLifeLegacy (Join-Path $ranLifeRoot 'Lib_Network\s_CFieldServerMsg.cpp')
if ($fieldMsg -notmatch 'pMsg->bLocalOrigin\s*&&\s*nmg->nType == NET_MSG_AI_ADMIN_LOCAL') {
    throw 'Local origin gate is missing.'
}
$sourceFiles = @('Lib_Client\G-Logic\GLChar.h','Lib_Client\G-Logic\GLCharMsg.cpp',
    'Lib_Client\G-Logic\GLGaeaServer.h','Lib_Client\G-Logic\GLGaeaServer.cpp','Lib_Network\s_CFieldServerMsg.cpp',
    'Lib_Client\G-Logic\RanLife\RanLife.h','Lib_Client\G-Logic\RanLife\RanLife.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifePilot.h','Lib_Client\G-Logic\RanLife\RanLifeField.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifeNames.h')
foreach ($file in $sourceFiles) {
    if ((Get-FileHash -LiteralPath (Join-Path $ranLifeRoot $file)).Hash -ne
        (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $file)).Hash) {
        throw "Build/source mismatch: $file"
    }
}
[xml]$legacyProject = Get-Content -Raw -LiteralPath (Join-Path $ranLifeRoot 'Lib_Client\Lib_Client.vcproj')
[xml]$modernProject = Get-Content -Raw -LiteralPath 'D:\srcuf64bit\Lib_Client\Lib_Client.vcxproj'
foreach ($relative in @('RanLife.cpp','RanLifeField.cpp','RanLife.h','RanLifePilot.h','RanLifeNames.h')) {
    $legacy = @($legacyProject.SelectNodes('//File') | Where-Object { $_.RelativePath.EndsWith("\RanLife\$relative") })
    $modern = @($modernProject.SelectNodes('//*[@Include]') | Where-Object { $_.Include.EndsWith("\RanLife\$relative") })
    if ($legacy.Count -ne 1 -or $modern.Count -ne 1) { throw "Project registration mismatch: $relative" }
}
Write-Output 'PASS: original player validation/application preserved; Field local gate; source/build mirrors; project registrations.'

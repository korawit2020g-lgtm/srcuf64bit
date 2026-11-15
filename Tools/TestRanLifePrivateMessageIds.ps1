param([string]$Output='F:\srcuf64bit\test-results\RanLifePrivateMessageIds',[ValidateSet('x64','x86','both')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$Output=[IO.Path]::GetFullPath($Output)
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not $Output.StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase) -or $Output -match '[&|<>^%!\"]'){throw 'F-only private message ID tests'}
function Read-ActiveSource([string]$Relative){
    $text=[IO.File]::ReadAllText((Join-Path $taskRoot $Relative))
    $text=[regex]::Replace($text,'(?s)/\*.*?\*/','')
    return [regex]::Replace($text,'(?m)//[^\r\n]*','')
}
$taskNet=Read-ActiveSource 'Lib_Network\s_NetGlobal.h'
$taskEnumMatch=[regex]::Match($taskNet,'\benum\s+EMNET_MSG\s*\{')
if(-not $taskEnumMatch.Success){throw 'Actual native message enum missing'}
$taskEnumEnd=$taskNet.IndexOf('};',$taskEnumMatch.Index,[StringComparison]::Ordinal)+2
if($taskEnumEnd -le $taskEnumMatch.Index){throw 'Actual native message enum bounds invalid'}
$taskEnum=$taskNet.Substring($taskEnumMatch.Index,$taskEnumEnd-$taskEnumMatch.Index)
if($taskEnum -match '(?m)^\s*#'){throw 'Enum preprocessor branches need explicit audit'}
$taskNames=@([regex]::Matches($taskEnum,'(?m)^\s*([A-Z][A-Z0-9_]+)\s*(?:=|,)') | ForEach-Object {$_.Groups[1].Value})
if($taskNames.Count -lt 1500){throw 'Native enum extraction incomplete'}
$taskDefines=@([regex]::Matches($taskNet,'(?m)^#define\s+NET_MSG_(?:BASE|LGIN|LOBBY|LOBBY_MAX|GCTRL|GCTRL_MAX)\b[^\r\n]*') | ForEach-Object Value)
if($taskDefines.Count -ne 6){throw 'Actual native enum base macros incomplete'}
$taskGenericMatch=[regex]::Match($taskNet,'\bstruct\s+NET_MSG_GENERIC\s*\{[^}]+\};')
if(-not $taskGenericMatch.Success){throw 'Actual generic header extraction failed'}
$taskField=Read-ActiveSource 'Lib_Network\OfflinePlayerFieldRuntime.inl'
$taskAgent=Read-ActiveSource 'Lib_Network\OfflinePlayerAgentRuntime.inl'
$taskPet=Read-ActiveSource 'Lib_Network\OfflinePlayerPetSave.inl'
$taskFieldDispatch=Read-ActiveSource 'Lib_Network\s_CFieldServerMsg.cpp'
$taskAgentDispatch=Read-ActiveSource 'Lib_Network\s_CAgentServerMsg.cpp'
$taskPetId=[regex]::Match($taskPet,'static\s+const\s+EMNET_MSG\s+NET_MSG_OFFLINE_PET_SAVE_LOCAL\s*=\s*EMNET_MSG\(NET_MSG_BASE\s*\+\s*\d+\);').Value
$taskAdminId=[regex]::Match($taskFieldDispatch,'const\s+EMNET_MSG\s+NET_MSG_AI_ADMIN_LOCAL\s*=\s*EMNET_MSG\(NET_MSG_BASE\s*\+\s*\d+\);').Value
if(-not $taskPetId -or -not $taskAdminId){throw 'Actual local message definitions missing'}
# Extract the production early packet classification and remote/local gate.
# Result's payload is irrelevant: a remote socket fails !bLocalOrigin first.
$taskFieldEarly=[regex]::Match($taskField,'(?s)if\s*\(generic->nType==OfflinePetSaveDetail::NET_MSG_OFFLINE_PET_SAVE_LOCAL\)\s*\{\s*if\s*\(!message->bLocalOrigin.*?return true;').Value
$taskAgentEarly=[regex]::Match($taskAgent,'(?s)if\s*\(generic->nType==NET_MSG_OFFLINE_PLAYER_A2F\s*\|\|.*?if\s*\(generic->nType!=NET_MSG_OFFLINE_PLAYER_F2A\)\s*return false;').Value
if(-not $taskFieldEarly -or -not $taskAgentEarly){throw 'Actual early Offline dispatch extracts missing'}
foreach($taskPair in @(@($taskFieldDispatch,'ProcessOfflinePlayer(pMsg)','NET_MSG_RANLIFE_FIELD_READY_REQUEST'),@($taskAgentDispatch,'ProcessOfflinePlayer(pMsg)','NET_MSG_RANLIFE_FIELD_READY'))){
    $taskEarlyAt=$taskPair[0].IndexOf($taskPair[1],[StringComparison]::Ordinal)
    $taskLaterAt=$taskPair[0].IndexOf($taskPair[2],$taskEarlyAt,[StringComparison]::Ordinal)
    if($taskEarlyAt -lt 0 -or $taskLaterAt -le $taskEarlyAt){throw 'Production early interceptor ordering changed; audit required'}
}
# Preserve the native private transport authentication/size/generation gates.
foreach($taskContract in @('pMsg->bLocalOrigin || dwClient != m_dwAgentSlot','nmg->dwSize != sizeof(SRANLIFE_FIELD_READY_REQUEST)','if (!request->dwGeneration)','ready->dwGeneration == record->key.generation','RanLifeSourceSlotMatches(dwClient,DWORD(m_nMaxClient)')){
    if(-not ($taskFieldDispatch+$taskAgentDispatch).Contains($taskContract)){throw "Native transport guard missing: $taskContract"}
}
$taskDeclarations=($taskDefines -join "`r`n")+"`r`n"+$taskEnum+"`r`n"+$taskGenericMatch.Value+"`r`nnamespace PrivateMessageIdFixture {`r`n"+$taskAdminId+"`r`nconst EMNET_MSG nativeIds[] = {"+($taskNames -join ',')+"};`r`n}`r`n"
$taskFilters="namespace OfflinePetSaveDetail {`r`n"+$taskPetId+"`r`nstruct Result { DWORD unused; };`r`n}`r`nnamespace PrivateMessageIdFixture {`r`nstruct RemoteMessage { bool bLocalOrigin; DWORD dwClient; };`r`ninline bool FieldOfflineEarly(const RemoteMessage* message,const NET_MSG_GENERIC* generic) {`r`n"+$taskFieldEarly+"`r`nreturn true; } return false; }`r`ninline bool AgentOfflineEarly(const NET_MSG_GENERIC* generic) {`r`n"+$taskAgentEarly+"`r`nreturn true; }`r`n}`r`n"
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory|Out-Null
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'RanLifePrivateMessageIdsUnderTest.inc'),$taskDeclarations,[Text.Encoding]::UTF8)
    [IO.File]::WriteAllText((Join-Path $taskDirectory 'RanLifePrivateEarlyFiltersUnderTest.inc'),$taskFilters,[Text.Encoding]::UTF8)
    $taskTest=Join-Path $taskRoot 'Tests\RanLifePrivateMessageIdTests.cpp'
    $taskExe=Join-Path $taskDirectory 'RanLifePrivateMessageIdTests.exe'
    $taskObj=Join-Path $taskDirectory 'RanLifePrivateMessageIdTests.obj'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $taskVc,$taskArch,$taskDirectory,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Actual private protocol message ID regression failed: $taskArch"}
}
'Actual native enum, private/offline declarations and early-filter extracts tested. Local pet payload is a dummy because remote-origin rejection precedes size access. No live network/server/DB execution.'

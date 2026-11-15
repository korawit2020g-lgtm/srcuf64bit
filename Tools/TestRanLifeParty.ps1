param([string]$Output='F:\srcuf64bit\test-results\RanLifeParty',[ValidateSet('x64','x86','both')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CAgentServer.cpp'))
if($source -notmatch '#include "RanLifePartyAgent.inl"' -or
   $source -notmatch 'RanLifePartyAnswerAllowed\(m_RanLifeVirtualSessions,\*pRecord,\*invite\)' -or
   $source -notmatch 'RanLifePartyOwnsMembers\(m_RanLifeVirtualSessions,master,party,huntDesired\)' -or
   $source -notmatch 'RanLifeVirtualPartyFrame\(GetTickCount\(\)\)' -or
   $source -notmatch 'RanLife::PartyTargetSize\(master->m_dwCharID') {throw 'Agent runtime party wiring missing'}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$test=Join-Path $root 'Tests\RanLifePartyAgentTests.cpp'
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $directory=Join-Path $Output $target
    New-Item -ItemType Directory -Force -Path $directory|Out-Null
    $exe=Join-Path $directory 'RanLifePartyAgentTests.exe'
    $obj=Join-Path $directory 'RanLifePartyAgentTests.obj'
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}" && "{4}"' -f $vc,$target,$test,$obj,$exe
    & cmd /d /s /c $command
    if($LASTEXITCODE -ne 0){throw "Party policy/actual Agent adapter tests failed: $target"}
}
'Scope: production policy header and exact Agent adapter include with fake registry, Agent actors/party lookup and read-only DB snapshot; canonical invitation/answer dispatch remains verified by native server build, not live game execution.'

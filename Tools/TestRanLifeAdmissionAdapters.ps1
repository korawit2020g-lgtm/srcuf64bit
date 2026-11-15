param(
    [string]$Output='D:\srcuf\_Build\RanLife-AdmissionAdapter-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
function Section([string]$Text,[string]$First,[string]$Next){
    $taskStart=$Text.IndexOf($First,[StringComparison]::Ordinal)
    if($taskStart -lt 0){throw "Missing production section: $First"}
    $taskEnd=$Text.IndexOf($Next,$taskStart+$First.Length,[StringComparison]::Ordinal)
    if($taskEnd -le $taskStart){throw "Missing production section end: $Next"}
    return $Text.Substring($taskStart,$taskEnd-$taskStart)
}
function Extract([string]$Root){
    $taskAgent=[IO.File]::ReadAllText((Join-Path $Root 'Lib_Network\s_CAgentServerMsg.cpp'))
    $taskField=[IO.File]::ReadAllText((Join-Path $Root 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'))
    $taskRegistry=[IO.File]::ReadAllText((Join-Path $Root 'Lib_Client\G-Logic\RanLife\RanLifeVirtualSession.cpp'))
    return @{
        'AdmissionDesiredAgentStateUnderTest.inc'=(Section $taskAgent "`tstruct DesiredAgentState" "`tbool RanLifeSourceSlotMatches(")
        'AdmissionDesiredAgentFrameUnderTest.inc'=(Section $taskAgent 'void CAgentServer::RanLifeDesiredFrame()' 'int CAgentServer::InsertMsg(')
        'AdmissionDesiredFieldStateUnderTest.inc'=(Section $taskField '    struct DesiredFieldState' '    bool RanLifeNameInRegistry(')
        'AdmissionDesiredFieldFrameUnderTest.inc'=(Section $taskField 'void GLGaeaServer::FrameMoveRanLifeDesiredPopulation (' 'void GLGaeaServer::QueryRanLifeIntegratedStatus (')
        'AdmissionVirtualRegistryUnderTest.inc'=$taskRegistry.Replace('#include "stdafx.h"','')
    }
}
$taskSources=Extract $taskRoot
$taskMirror=Extract 'D:\srcuf64bit'
foreach($taskName in $taskSources.Keys){
    if($taskSources[$taskName] -cne $taskMirror[$taskName]){throw "Production worker mirror differs: $taskName"}
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
foreach($taskName in $taskSources.Keys){
    [IO.File]::WriteAllText((Join-Path $Output $taskName),$taskSources[$taskName],[Text.Encoding]::UTF8)
}
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $taskVC)){throw "Compiler environment not found: $taskVC"}
$taskTest=Join-Path $taskRoot 'Tests\RanLifeAdmissionAdapterTests.cpp'
$taskInclude=Join-Path $taskRoot 'Lib_Client\G-Logic\RanLife'
$taskArchitectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskTarget in $taskArchitectures){
    $taskOutput=Join-Path $Output $taskTarget
    New-Item -ItemType Directory -Force -Path $taskOutput | Out-Null
    $taskExe=Join-Path $taskOutput 'RanLifeAdmissionAdapterTests.exe'
    $taskObj=Join-Path $taskOutput 'RanLifeAdmissionAdapterTests.obj'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" "{4}" /Fo"{5}" /Fe"{6}" && "{6}"' -f $taskVC,$taskTarget,$Output,$taskInclude,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Admission adapters ($taskTarget) failed: $LASTEXITCODE"}
    "Admission adapters $taskTarget /W4 /WX: PASS"
}
$taskAfter=Extract $taskRoot
foreach($taskName in $taskSources.Keys){
    if($taskSources[$taskName] -cne $taskAfter[$taskName]){throw "Production worker changed during test: $taskName"}
}
'Exact production Agent/Field desired workers, state structs and virtual registry: extracted unchanged; mirrors match.'
'Scope: simulated committed SQL, canonical create/unload boundaries and authenticated READY transport; no real SQL/leases, socket traffic, server build or deployment.'

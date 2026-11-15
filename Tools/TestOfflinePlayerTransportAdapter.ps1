param(
    [string]$Output='D:\srcuf\_Build\OfflinePlayer-TransportAdapter-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
function Section([string]$Text,[string]$First,[string]$Next){
    $taskStart=$Text.IndexOf($First,[StringComparison]::Ordinal)
    if($taskStart -lt 0){throw "Missing section $First"}
    $taskEnd=$Text.IndexOf($Next,$taskStart+$First.Length,[StringComparison]::Ordinal)
    if($taskEnd -le $taskStart){throw "Missing section end $Next"}
    return $Text.Substring($taskStart,$taskEnd-$taskStart)
}
$taskLatin=[Text.Encoding]::GetEncoding(28591)
$taskManager=$taskLatin.GetString([IO.File]::ReadAllBytes((Join-Path $taskRoot 'Lib_Network\s_CClientManager.cpp')))
$taskUser=$taskLatin.GetString([IO.File]::ReadAllBytes((Join-Path $taskRoot 'Lib_Network\s_CNetUser.cpp')))
$taskQueueHeader=$taskLatin.GetString([IO.File]::ReadAllBytes((Join-Path $taskRoot 'Lib_Network\s_CSMsgList.h')))
$taskQueueSource=$taskLatin.GetString([IO.File]::ReadAllBytes((Join-Path $taskRoot 'Lib_Network\s_CSMsgList.cpp')))
function WithoutComments([string]$Text){ return [regex]::Replace($Text,'(?s)/\*.*?\*/|(?m)//[^\r\n]*','') }
$taskFixture=@{
    'TransportFacadeUnderTest.inc'=(Section $taskManager 'namespace OfflinePlayer { namespace Transport {' '#ifdef _DEBUG')
    'TransportCloseSocketUnderTest.inc'=(Section $taskUser 'bool CNetUser::CloseSocket()' '/*')
    'TransportQueueDeclarationsUnderTest.inc'=(WithoutComments (Section $taskQueueHeader 'struct MSG_LIST' '#endif // S_CSMSGLIST_H_'))
    'TransportQueueImplementationUnderTest.inc'=(WithoutComments ($taskQueueSource.Substring($taskQueueSource.IndexOf('CSMsgList::CSMsgList('))))
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
foreach($taskName in $taskFixture.Keys){[IO.File]::WriteAllText((Join-Path $Output $taskName),$taskFixture[$taskName],[Text.Encoding]::UTF8)}
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTest=Join-Path $taskRoot 'Tests\OfflinePlayerTransportAdapterTests.cpp'
$taskInclude=Join-Path $taskRoot 'Lib_Network'
$taskArchitectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskTarget in $taskArchitectures){
    $taskWorkerRoot=if($taskTarget -eq 'x64'){'D:\srcuf64bit'}else{$taskRoot}
    foreach($taskKind in @('Agent','Field')){
        $taskWorker=$taskLatin.GetString([IO.File]::ReadAllBytes((Join-Path $taskWorkerRoot "Lib_Network\s_C${taskKind}ServerThread.cpp")))
        $taskPart=WithoutComments (Section $taskWorker "int C${taskKind}Server::WorkProc()" "int C${taskKind}Server::DatabaseProc()")
        [IO.File]::WriteAllText((Join-Path $Output "Transport${taskKind}WorkerUnderTest.inc"),$taskPart,[Text.Encoding]::UTF8)
    }
    $taskOut=Join-Path $Output $taskTarget
    New-Item -ItemType Directory -Force -Path $taskOut | Out-Null
    $taskExe=Join-Path $taskOut 'OfflinePlayerTransportAdapterTests.exe'
    $taskObj=Join-Path $taskOut 'OfflinePlayerTransportAdapterTests.obj'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" "{4}" /Fo"{5}" /Fe"{6}" && "{6}"' -f $taskVC,$taskTarget,$Output,$taskInclude,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Transport adapter $taskTarget failed: $LASTEXITCODE"}
    "Transport adapter $taskTarget /W4 /WX: PASS"
}
'Scope: exact adapter, production CloseSocket/post facade/queue/Agent+Field WorkProc; fake Winsock and owner close boundary; no live SQL, full server build or deployment.'

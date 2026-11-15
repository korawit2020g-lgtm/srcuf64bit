param(
    [string]$Output='F:\srcuf64bit\standalone-tests\PlayerSave-Fence',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($root).TrimEnd('\') -ine 'F:\srcuf64bit') { throw 'Run only the staged F test runner.' }
$Output=[IO.Path]::GetFullPath($Output)
if (-not $Output.StartsWith('F:\srcuf64bit\standalone-tests\',[StringComparison]::OrdinalIgnoreCase) -or $Output -match '[&|<>^%!\"]') { throw 'Test output must remain in fixed F standalone-tests.' }
foreach ($checkedPath in @($root,$Output)) {
    $cursor=$checkedPath
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Reparse point prohibited.' }
        $cursor=[IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
}
$mirrored=@('Lib_Client/DbActionLogic.cpp','Lib_Client/DbActionLogic.h',
    'Lib_Client/G-Logic/GLGaeaServer.cpp','Lib_Client/G-Logic/GLGaeaServer.h',
    'Lib_Client/G-Logic/GLGaeaServerMsg.cpp','Lib_Client/G-Logic/GLBotSystem/PlayerSaveFence.h')
foreach($file in $mirrored){
    if (-not (Test-Path -LiteralPath (Join-Path $root $file) -PathType Leaf)) { throw "Missing staged source: $file" }
}
'Independent source mirror comparison: NOT PERFORMED; extracting methods from the staged F sources only.'
function Extract-Method([string]$source,[string]$signature){
    $start=$source.IndexOf($signature,[StringComparison]::Ordinal)
    if($start -lt 0){throw "Missing method: $signature"}
    $open=$source.IndexOf('{',$start);$depth=0
    for($i=$open;$i -lt $source.Length;++$i){
        if($source[$i] -eq '{'){++$depth}
        elseif($source[$i] -eq '}'){
            --$depth
            if(!$depth){return $source.Substring($start,$i-$start+1)}
        }
    }
    throw "Unclosed method: $signature"
}
$job=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client/DbActionLogic.cpp'))
$gaea=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client/G-Logic/GLGaeaServer.cpp'))
$field=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client/G-Logic/GLGaeaServerMsg.cpp'))
$probe=Extract-Method $field 'BOOL GLGaeaServer::RequestFieldSvrCharChk ('
foreach($name in @('dwUserID','dwCharID','dwClientID','qwProbeToken')){
    if(!$probe.Contains("NetMsgFb.$name = pNetMsg->$name;")){throw "Field must echo current $name"}
}
if(!$probe.Contains('!memchr(pNetMsg->szName, 0, sizeof(pNetMsg->szName))')){
    throw 'Field request name must be bounded before lookup'
}
if(!$probe.Contains('existing->GetUserID() == pNetMsg->dwUserID')){
    throw 'Field must reject an older different character of the same account'
}
$final=Extract-Method $gaea 'BOOL GLGaeaServer::ClearReservedDropOutPC ('
if($final.Contains('m_reqSaveDBUserID.erase')){throw 'Duplicate drop must not erase final-save fence'}
if(!$final.Contains('RequirePlayerSave(pChar->GetUserID())')){
    throw 'Map/rebirth callback must not bypass failed final save'
}
if(!$job.Contains('feedback->bExist = feedback->bExist ||')){
    throw 'A pre-commit Agent read requires fresh retry even after save has finished'
}
'PlayerSave source integration contracts: PASS 9 (echo identity, bounds, account, duplicate drop, transitions, fresh Agent read)'
$declarations='typedef std::map<ULONGLONG, CDbActSaveChar*> FailedPlayerSaves; FailedPlayerSaves g_failedPlayerSaves;'
$methods=@(
    'CDbActSaveChar::CDbActSaveChar (','CDbActSaveChar::~CDbActSaveChar()',
    'bool CDbActSaveChar::SetInfo (','int CDbActSaveChar::Execute (',
    'void CDbActSaveChar::RetryFailedPlayerSave (',
    'CDbActToAgentMsg::CDbActToAgentMsg (','CDbActToAgentMsg::~CDbActToAgentMsg()',
    'bool CDbActToAgentMsg::SetMsg (','int CDbActToAgentMsg::Execute ('
)|ForEach-Object{Extract-Method $job $_}
$methods+=@(
    'BOOL GLGaeaServer::FindSaveDBUserID (','void GLGaeaServer::SetSaveDBUserID (',
    'BOOL GLGaeaServer::ResetSaveDBUserID (','ULONGLONG GLGaeaServer::BeginPlayerSave (',
    'BOOL GLGaeaServer::StartPlayerSave (','BOOL GLGaeaServer::CompletePlayerSave (',
    'BOOL GLGaeaServer::RetryPlayerSave (','BOOL GLGaeaServer::HasFailedPlayerSave (',
    'BOOL GLGaeaServer::IsPlayerJoinBusy ('
)|ForEach-Object{Extract-Method $gaea $_}
$underTest=$declarations+"`r`n"+($methods -join "`r`n")
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $vc)){throw 'Compiler environment missing'}
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $dir=Join-Path $Output $target
    $cursor=$dir
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Reparse output prohibited.' }
        $cursor=[IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
    if ((Test-Path -LiteralPath $dir) -and @(Get-ChildItem -LiteralPath $dir -Force | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count) { throw 'Reparse output child prohibited.' }
    New-Item -ItemType Directory -Force -Path $dir|Out-Null
    [IO.File]::WriteAllText((Join-Path $dir 'PlayerSaveFenceUnderTest.inc'),$underTest,[Text.Encoding]::UTF8)
    $test=Join-Path $root 'Tests/PlayerSaveFenceTests.cpp'
    $exe=Join-Path $dir 'PlayerSaveFenceTests.exe';$obj=Join-Path $dir 'PlayerSaveFenceTests.obj'
    $command='call "{0}" {1} -vcvars_ver=14.50 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $vc,$target,$dir,$test,$obj,$exe
    Push-Location -LiteralPath $dir
    try { & cmd /d /s /c $command } finally { Pop-Location }
    if($LASTEXITCODE -ne 0){throw "PlayerSave actual-method regression failed: $target"}
}
'Scope: real save-job/response methods and fence wrappers; fake DB, clock, actor array and packet containers. No SQL/live login or server crash recovery test.'

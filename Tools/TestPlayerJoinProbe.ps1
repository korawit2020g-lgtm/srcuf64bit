param(
    [string]$Output='D:\srcuf\_Build\PlayerJoinProbe-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$latin=[Text.Encoding]::GetEncoding(28591)
function Read-Source([string]$relative) { return $latin.GetString([IO.File]::ReadAllBytes((Join-Path $root $relative))) }
function Without-Comments([string]$source) { return [regex]::Replace([regex]::Replace($source,'(?m)//[^\r\n]*',''),'(?s)/\*.*?\*/','') }
function Get-Declaration([string]$source,[string]$marker) {
    $start=$source.IndexOf($marker,[StringComparison]::Ordinal)
    if($start -lt 0){throw "Missing production declaration: $marker"}
    $brace=$source.IndexOf('{',$start); $depth=0
    for($at=$brace;$at -lt $source.Length;++$at){
        if($source[$at] -eq '{'){++$depth}
        elseif($source[$at] -eq '}'){
            --$depth
            if(!$depth){
                $end=$at+1
                if($end -lt $source.Length -and $source[$end] -eq ';'){++$end}
                return $source.Substring($start,$end-$start)
            }
        }
    }
    throw "Unbalanced production declaration: $marker"
}
$mirrors=@('Lib_Client\G-Logic\GLAgentServer.cpp','Lib_Client\G-Logic\GLAgentServerMsg.cpp',
    'Lib_Client\G-Logic\GLContrlCharJoinMsg.h','Lib_Network\s_CAgentServerMsg.cpp','Lib_Network\s_CFieldServerMsg.cpp',
    'Lib_Client\G-Logic\GLBotSystem\PlayerJoinProbe.h')
foreach($relative in $mirrors){
    if((Get-FileHash -LiteralPath (Join-Path $root $relative)).Hash -ne (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $relative)).Hash){throw "Production mirror mismatch: $relative"}
}
$net=Without-Comments (Read-Source 'Lib_Network\s_NetGlobal.h')
$packet=Without-Comments (Read-Source 'Lib_Client\G-Logic\GLContrlCharJoinMsg.h')
$base=Without-Comments (Read-Source 'Lib_Client\G-Logic\GLContrlBaseMsg.h')
$constants=@()
foreach($name in @('CHR_ID_LENGTH','MAX_CHANNEL_NUMBER','FIELDSERVER_MAX','NET_DATA_BUFSIZE')){
    $value=[regex]::Match($net,('(?m)^#define\s+'+$name+'\s+\d+')).Value
    if(!$value){throw "Missing production constant $name"}; $constants+=$value
}
$parts=@(); $parts+=$constants
$parts+=@('enum EMNET_MSG { NET_MSG_FIELDSVR_CHARCHK = 1, NET_MSG_FIELDSVR_CHARCHK_FB = 2, NET_MSG_LOBBY_CHAR_JOIN_FB = 3 };',
    (Get-Declaration $net 'struct NET_MSG_GENERIC'),(Get-Declaration $base 'enum EMCHAR_JOIN_FB'),
    'namespace GLMSG {','#pragma pack(push,1)',(Get-Declaration $packet "struct SNETLOBBY_CHARJOIN_FB`r`n"),
    (Get-Declaration $packet "struct SNETPC_FIELDSVR_CHARCHK`r`n"),(Get-Declaration $packet "struct SNETPC_FIELDSVR_CHARCHK_FB`r`n"),'#pragma pack(pop)','}')
$fixture=$parts -join "`r`n"
$agent=Without-Comments (Read-Source 'Lib_Client\G-Logic\GLAgentServerMsg.cpp')
$start=$agent.IndexOf('BOOL GLAgentServer::MsgReqFieldSvrCharChkFb (',[StringComparison]::Ordinal)
$end=$agent.IndexOf('SNATIVEID sGenMapID = pChar->m_sStartMapID;',$start,[StringComparison]::Ordinal)
if($start -lt 0 -or $end -le $start){throw 'Actual join gate prefix not found'}
$handler=$agent.Substring($start,$end-$start)+"++connects; return TRUE; }`r`n"
$transport=Without-Comments (Read-Source 'Lib_Network\s_CAgentServerMsg.cpp')
$dispatch=Get-Declaration $transport 'if (nmg->nType == NET_MSG_FIELDSVR_CHARCHK_FB)'
$dispatch="void CAgentServer::Dispatch(NET_MSG_GENERIC* nmg, DWORD dwClient, FakeMessage* pMsg) {`r`n"+$dispatch+"`r`n}`r`n"
$fieldTransport=Without-Comments (Read-Source 'Lib_Network\s_CFieldServerMsg.cpp')
$fieldDispatch=Get-Declaration $fieldTransport 'if (nmg->nType == NET_MSG_FIELDSVR_CHARCHK)'
$fieldDispatch="int CFieldServer::Dispatch(NET_MSG_GENERIC* nmg, DWORD dwClient, FakeMessage* pMsg) {`r`n"+$fieldDispatch+"`r`nreturn 99; }`r`n"
$create=Get-Declaration (Without-Comments (Read-Source 'Lib_Client\G-Logic\GLAgentServer.cpp')) 'PGLCHARAG GLAgentServer::CreatePC ('
$ai=Get-Declaration (Without-Comments (Read-Source 'Lib_Client\G-Logic\GLAgentServer.cpp')) 'PGLCHARAG GLAgentServer::CreateRanLifePC ('
if($create -notmatch 'PlayerJoinProbe::Runtime\(\)\.Begin' -or $ai -match 'PlayerJoinProbe::'){throw 'Ordinary player probe must not change RanLife AI creation'}
if($transport -match '(?m)^\s*case NET_MSG_FIELDSVR_CHARCHK_FB:'){throw 'Unauthenticated generic dispatcher bypass remains'}
if(($fixture+$handler+$dispatch+$fieldDispatch) -match '[^\x00-\x7f]'){throw 'Unexpected non-ASCII C++ tokens in generated fixture'}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $vc)){throw "Compiler environment not found: $vc"}
$test=Join-Path $root 'Tests\PlayerJoinProbeTests.cpp'
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $targetOutput=Join-Path $Output $target
    New-Item -ItemType Directory -Force -Path $targetOutput|Out-Null
    [IO.File]::WriteAllText((Join-Path $targetOutput 'PlayerJoinProbePacket.inc'),$fixture,[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'PlayerJoinProbeHandler.inc'),$handler,[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'PlayerJoinProbeDispatch.inc'),$dispatch,[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $targetOutput 'PlayerJoinProbeFieldDispatch.inc'),$fieldDispatch,[Text.Encoding]::ASCII)
    $exe=Join-Path $targetOutput 'PlayerJoinProbeTests.exe'; $obj=Join-Path $targetOutput 'PlayerJoinProbeTests.obj'
    $command='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $vc,$target,$targetOutput,$test,$obj,$exe
    & cmd /d /s /c $command
    if($LASTEXITCODE -ne 0){throw "PlayerJoinProbe regression ($target) failed"}
    "PlayerJoinProbe $target /W4 /WX: PASS"
}
'PlayerJoinProbe wiring: ordinary player only; no generic dispatcher bypass; exact production mirrors PASS'
'Scope: production registry, packed packet declarations and actual Agent join/transport gate prefixes; mocked Field/socket status and downstream connect. Not a live login, DB or Offline Player controller test.'

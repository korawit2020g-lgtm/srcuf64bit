param([string]$Output='F:\srcuf64bit\test-results\HunterState')
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
$agent=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CAgentServerMsg.cpp'))
$sender=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeHunterStateField.inl'))
$field=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CFieldServerMsg.cpp'))
$dispatchStart=$agent.IndexOf('int CAgentServer::MsgProcess(MSG_LIST* pMsg)')
$dispatchEnd=$agent.IndexOf('void CAgentServer::ServerMsgProcess', $dispatchStart)
if($dispatchStart -lt 0 -or $dispatchEnd -le $dispatchStart){throw 'Agent dispatch source bounds missing'}
$dispatch=$agent.Substring($dispatchStart,$dispatchEnd-$dispatchStart)
if($dispatch -notmatch '(?s)if \(nmg->nType == NET_MSG_GM_RANLIFE_F2A \|\|\s*nmg->nType == NET_MSG_RANLIFE_FIELD_READY \|\|\s*nmg->nType == NET_MSG_RANLIFE_FIELD_STATE\)\s*\{\s*ServerMsgProcess\(pMsg\)') {throw 'Private state packet missing early mirrored Field dispatch'}
if($sender -notmatch 'field\.SENDTOAGENT\(\(LPVOID\)&message\)' -or
   $sender -notmatch '!structural && state\.attempted' -or
   $field -notmatch 'RanLife::BindHunterFieldState\(field,\*actor,request->dwGeneration\)' -or
   $agent -notmatch 'record->binding\.fieldAgentSlot!=update->dwFieldSlot' -or
   $agent -notmatch 'RanLife::AdmissionRevision\(desired\.llRevision\)!=revision' -or
   $agent -notmatch 'pMsg->bLocalOrigin \|\| nmg->dwSize!=sizeof\(SRANLIFE_FIELD_STATE\)') {throw 'Private state source/binding/revision wiring contract failed'}
'PASS private state early dispatch, unscoped send, generation binding, structural publish, source/size and revision source contracts'
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){if($include -and $include -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}}
foreach($target in @('x64','x86')){
    $directory=Join-Path $Output $target;New-Item -ItemType Directory -Force -Path $directory|Out-Null
    $test=Join-Path $root 'Tests\RanLifeHunterStateWireTests.cpp'
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}\State.obj" /Fe"{4}\State.exe" /link /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:lua50.lib && "{4}\State.exe" "{4}\fixture.bin"' -f $vc,$target,($arguments -join ' '),$test,$directory
    & cmd /d /s /c $command
    if($LASTEXITCODE -ne 0){throw "Native hunter-state packet/policy test failed: $target"}
}
if((Get-FileHash -LiteralPath (Join-Path $Output 'x64\fixture.bin')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $Output 'x86\fixture.bin')).Hash){throw 'Private state packet differs x64/x86'}
'PASS private Field state fixture bytes identical x64/x86; no client wire format changes. Paired Agent/Field deployment required.'

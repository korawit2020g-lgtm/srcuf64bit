param([string]$Output='F:\srcuf64bit\test-results\CommerceMarketNativeCompile',[ValidateSet('x64','x86','both')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only native compile probe'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskProject=[xml][IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\Lib_Client.vcxproj'))
$taskNs=[Xml.XmlNamespaceManager]::new($taskProject.NameTable)
$taskNs.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$taskIncludes=$taskProject.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$taskNs)[0].InnerText
$taskSdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$taskArguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $taskSdk $_)+'"'}
foreach($taskInclude in $taskIncludes.Split(';')){
    if($taskInclude -and $taskInclude -notmatch '%\('){
        $taskArguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $taskRoot 'Lib_Client') $taskInclude)).TrimEnd('\')+'"'
    }
}
$taskTargets=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
$taskFailures=@()
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory|Out-Null
    $taskProbe=Join-Path $taskRoot 'Tools\CommerceMarketNativeCompileProbe.cpp'
    $taskObj=Join-Path $taskDirectory 'CommerceMarketNativeCompileProbe.obj'
    $taskLog=Join-Path $taskDirectory 'compile.log'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $taskVc,$taskArch,($taskArguments -join ' '),$taskProbe,$taskObj
    $taskOutput=& cmd /d /s /c $taskCommand 2>&1
    $taskExit=$LASTEXITCODE
    $taskOutput | Set-Content -LiteralPath $taskLog -Encoding utf8
    $taskOutput | ForEach-Object {Write-Output $_}
    if($taskExit -ne 0){$taskFailures+=$taskArch; "FAIL native hunter compile: $taskArch"}
    else{"PASS native hunter compile: $taskArch"}
}
if($taskFailures.Count){throw ('Native hunter compile failed: '+($taskFailures -join ', '))}
'Actual native headers plus native GLCharPMarketMsg compiled /c only with pinned compiler. No link, EXE, game/server or SQL execution.'

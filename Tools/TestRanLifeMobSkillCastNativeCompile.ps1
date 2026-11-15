param([string]$Output='F:\srcuf64bit\test-results\MobSkillCastNativeCompile',[ValidateSet('x64','x86','both')][string]$Architecture='both',[switch]$IncludeNativeHooks)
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
foreach($taskInclude in $taskIncludes.Split(';')){if($taskInclude -and $taskInclude -notmatch '%\('){$taskArguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $taskRoot 'Lib_Client') $taskInclude)).TrimEnd('\')+'"'}}
$taskSources=@('Tools\MobSkillCastNativeCompileProbe.cpp')
if($IncludeNativeHooks){$taskSources+=@('Lib_Client\G-Logic\GLChar.cpp','Lib_Client\G-Logic\GLLandMan.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp','Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp')}
$taskTargets=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
$taskFailures=@()
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory|Out-Null
    foreach($taskRelative in $taskSources){
        $taskName=[IO.Path]::GetFileNameWithoutExtension($taskRelative)
        $taskObj=Join-Path $taskDirectory ($taskName+'.obj')
        $taskLog=Join-Path $taskDirectory ($taskName+'.log')
        $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}"' -f $taskVc,$taskArch,($taskArguments -join ' '),(Join-Path $taskRoot $taskRelative),$taskObj
        $taskOutput=& cmd /d /s /c $taskCommand 2>&1
        $taskExit=$LASTEXITCODE
        $taskOutput|Set-Content -LiteralPath $taskLog -Encoding utf8
        $taskOutput|ForEach-Object{Write-Output $_}
        if($taskExit -ne 0){$taskFailures+=($taskArch+':'+$taskName)}else{"PASS native mob skill compile: $taskArch $taskName"}
    }
}
if($taskFailures.Count){throw ('Native mob skill compile failed: '+($taskFailures -join ', '))}
'Actual native types and optional GLChar/GLLandMan hooks compiled /c only. No linking, game/server or database execution.'

param([ValidateSet('both','x86','x64')][string]$Architecture='both')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$taskRoot='F:\srcuf64bit'
$taskArchive='F:\Ran Refresh\Refresh Ran 150\Data\Glogic\glogic.rcc'
$taskOutput=Join-Path $taskRoot ('test-results\NativeRccHeader-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskSdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$taskProject=[xml][IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Engine\Lib_Engine.vcxproj'))
$taskNS=New-Object Xml.XmlNamespaceManager($taskProject.NameTable)
$taskNS.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$taskIncludes=@('shared','um','ucrt','winrt') | ForEach-Object {'/I"'+(Join-Path $taskSdk $_)+'"'}
$taskIncludeText=$taskProject.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$taskNS)[0].InnerText
foreach($taskDir in $taskIncludeText.Split(';')) {
    if($taskDir -and $taskDir -notmatch '%\('){$taskIncludes+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $taskRoot 'Lib_Engine') $taskDir)).TrimEnd('\')+'"'}
}
$taskIncludes=$taskIncludes -join ' '
$taskArchiveBefore=(Get-FileHash -LiteralPath $taskArchive -Algorithm SHA256).Hash
New-Item -ItemType Directory -Path $taskOutput | Out-Null
$taskTargets=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
$taskResults=@()
foreach($taskArch in $taskTargets) {
    $taskDir=Join-Path $taskOutput $taskArch
    New-Item -ItemType Directory -Path $taskDir | Out-Null
    $taskEngine=if($taskArch -eq 'x64'){Join-Path $taskRoot '_Build\x64\Release\Lib_Engine\Lib_Engine.lib'}else{Join-Path $taskRoot '_Build\Release\Lib_Engine\Lib_Engine.lib'}
    $taskHelper=if($taskArch -eq 'x64'){Join-Path $taskRoot '_Build\x64\Release\Lib_Helper\Lib_Helper.lib'}else{Join-Path $taskRoot '_Build\Release\Lib_Helper\Lib_Helper.lib'}
    $taskExe=Join-Path $taskDir 'NativeRccHeaderProbe.exe'
    $taskObj=Join-Path $taskDir 'NativeRccHeaderProbe.obj'
    $taskLog=Join-Path $taskDir 'compile.log'
    $taskSource=Join-Path $taskRoot 'Tools\NativeRccHeaderProbe.cpp'
    $taskLibraries=if($taskArch -eq 'x64'){
        @('=ZLIB\x64\Unzip64.lib','=ZLIB\x64\zlibstat64.lib','=Library\x64\lzo2.lib','=Lua\x64\lua50.lib','ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib','ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x64\d3dx9.lib')
    }else{@('=ZLIB\Unzip.lib','=ZLIB\zlibSTAT.lib','=Library\lzo2.lib','=Lua\lua50.lib','=Library\vorbisfile_static.lib','=Library\ogg_static.lib','=Library\ijl15.lib','=DXLib\d3dx9.lib','=DXLib\dxerr9.lib','=DXLib\d3dxof.lib')}
    $taskLibArgs=($taskLibraries | ForEach-Object {'"'+(Join-Path $taskRoot $_)+'"'}) -join ' '
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fe"{4}" /Fo"{5}" /Fd"{6}\probe.pdb" /link "{7}" "{8}" {9} /OPT:REF /PDB:"{6}\NativeRccHeaderProbe.pdb" /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:lua50.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:ggsrvlib.lib winmm.lib imm32.lib version.lib ws2_32.lib dsound.lib dinput8.lib d3d9.lib dxguid.lib dbghelp.lib' -f $taskVC,$taskArch,$taskIncludes,$taskSource,$taskExe,$taskObj,$taskDir,$taskEngine,$taskHelper,$taskLibArgs
    if($taskArch -eq 'x86'){$taskCommand+=' /SAFESEH:NO /NODEFAULTLIB:LIBC.lib legacy_stdio_definitions.lib'}
    $taskCommand+=' /NODEFAULTLIB:../=ZLib/Unzip.lib /NODEFAULTLIB:../=ZLib/Zlibstat.lib /NODEFAULTLIB:../=ZLib/zlibSTAT.lib /NODEFAULTLIB:../=Library/ijl15.lib'
    & $env:ComSpec /d /s /c $taskCommand *> $taskLog
    $taskCompileExit=$LASTEXITCODE
    if($taskCompileExit -ne 0){Get-Content -LiteralPath $taskLog -Tail 35;throw ('Native RCC probe compile failed: '+$taskArch)}
    # Only an exact existing app-local D3DX runtime is copied into new F output.
    $taskRuntime=if($taskArch -eq 'x64'){
        Join-Path $taskRoot 'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\bin\x64\D3DX9_43.dll'
    }else{'C:\Windows\SysWOW64\d3dx9_35.dll'}
    Copy-Item -LiteralPath $taskRuntime -Destination $taskDir
    & $taskExe $taskArchive | Tee-Object -FilePath (Join-Path $taskDir 'probe.log')
    $taskProbeExit=$LASTEXITCODE
    $taskResults+=[pscustomobject]@{Architecture=$taskArch;CompileExit=$taskCompileExit;ProbeExit=$taskProbeExit;EngineSHA256=(Get-FileHash -LiteralPath $taskEngine).Hash;Output=$taskDir}
}
$taskArchiveAfter=(Get-FileHash -LiteralPath $taskArchive -Algorithm SHA256).Hash
if($taskArchiveBefore -ne $taskArchiveAfter){throw 'Input RCC hash changed.'}
$taskResults | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $taskOutput 'results.json') -Encoding UTF8
$taskResults | Format-Table -AutoSize
'INPUT_RCC_UNCHANGED SHA256='+$taskArchiveAfter
'Native RCC header output: '+$taskOutput
if(@($taskResults | Where-Object {$_.ProbeExit -ne 0}).Count){throw 'Compiled native reader cannot open the expected mapslist fixed header.'}

param([ValidateSet('x86','x64')][string]$Arch='x64',[string]$OutputRoot='F:\srcuf64bit\build-logs\armor-expansion-20261116\Native')
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$qa=Join-Path $root 'Tools'
$OutputRoot=[IO.Path]::GetFullPath($OutputRoot)
if(-not $OutputRoot.StartsWith($root+'\build-logs\',[StringComparison]::OrdinalIgnoreCase)){throw 'Native helper output must remain under build-logs.'}
$out=Join-Path $OutputRoot $Arch
New-Item -ItemType Directory -Path $out -Force | Out-Null
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable)
$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt') | ForEach-Object {'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){
 if($include -and $include -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}
}
$flags='/nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS '+($arguments -join ' ')
if($Arch -eq 'x64'){
 $libraries=@('_Build\x64\Release\Lib_Engine\Lib_Engine.lib','_Build\x64\Release\Lib_Helper\Lib_Helper.lib','=ZLIB\x64\Unzip64.lib','=ZLIB\x64\zlibstat64.lib','=Library\x64\lzo2.lib','=Lua\x64\lua50.lib','ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib','ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x64\d3dx9.lib')
}else{
 $libraries=@('_Build\Release\Lib_Engine\Lib_Engine.lib','_Build\Release\Lib_Helper\Lib_Helper.lib','=ZLIB\Unzip.lib','=ZLIB\Zlibstat.lib','=Library\lzo2.lib','=Lua\lua50.lib','=DXLib\d3dxof.lib','=DXLib\dxerr9.lib','=Library\vorbisfile_static.lib','=Library\ogg_static.lib','=Library\ijl15.lib','=Library\ggsrvlib.lib','=TbbLib\lib\tbb.lib','ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x86\d3dx9.lib')
}
if($Arch -eq 'x64'){$libraries=@('_Build\x64\Release\Lib_Client\Lib_Client.lib','_Build\x64\Release\Lib_ClientUI\Lib_ClientUI.lib','_Build\x64\Release\Lib_Network\Lib_Network.lib')+$libraries}
else{$libraries=@('_Build\Release\Lib_Client\Lib_Client.lib','_Build\Release\Lib_ClientUI\Lib_ClientUI.lib','_Build\Release\Lib_Network\Lib_Network.lib')+$libraries}
$libArgs=($libraries | ForEach-Object {'"'+(Join-Path $root $_)+'"'}) -join ' '
$cmd='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl {2} "{3}\{6}.cpp" /Fo"{4}\{6}.obj" /Fe"{4}\{6}.exe" /link {5} /OPT:REF /NODEFAULTLIB:LIBCMT.lib /NODEFAULTLIB:LIBC.lib /NODEFAULTLIB:LIBC /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:lua50.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:../=ZLib/Unzip.lib /NODEFAULTLIB:../=ZLib/Zlibstat.lib /NODEFAULTLIB:../=Library/ijl15.lib legacy_stdio_definitions.lib winmm.lib imm32.lib version.lib ws2_32.lib dsound.lib dinput8.lib d3d9.lib dxguid.lib dbghelp.lib' -f $vc,$Arch,$flags,$qa,$out,$libArgs,'ArmorExpansionNative'
& $env:ComSpec /d /s /c $cmd *> (Join-Path $out ('ArmorExpansionNative'+'-Compile.log'))
if($LASTEXITCODE -ne 0){Get-Content (Join-Path $out ('ArmorExpansionNative'+'-Compile.log')) -Tail 25;throw 'Native probe compile failed'}
Copy-Item -LiteralPath (Join-Path $root ('ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\bin\'+$Arch+'\D3DX9_43.dll')) -Destination $out

Write-Output ('BUILT '+(Join-Path $out 'ArmorExpansionNative.exe'))

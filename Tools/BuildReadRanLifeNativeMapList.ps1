$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$out=Join-Path $root 'test-results\AIHunt-NativeMapInspection-20261024'
New-Item -ItemType Directory -Force -Path $out|Out-Null
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){if($include -and $include -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$compile='/nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS '+($arguments -join ' ')
$command='call "{0}" x64 -vcvars_ver=14.50.35717 >nul && cl {1} /c "{2}" /Fo"{3}\GLMapNode.obj" && cl {1} "{4}" /Fe"{3}\ReadNativeMap.exe" /Fo"{3}\ReadNativeMap.obj" /link /OPT:REF /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:lua50.lib /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib /PDB:"{3}\ReadNativeMap.pdb" "{3}\GLMapNode.obj" "{5}" "{6}" "{7}" "{8}"' -f $vc,$compile,(Join-Path $root 'Lib_Client\G-Logic\GLMapNode.cpp'),$out,(Join-Path $root 'Tools\ReadRanLifeNativeMapList.cpp'),(Join-Path $root '_Build\x64\Release\Lib_Engine\Lib_Engine.lib'),(Join-Path $root '=ZLIB\x64\zlibSTAT.lib'),(Join-Path $root '=ZLIB\x64\Unzip.lib'),(Join-Path $root '=Library\x64\lzo2.lib')
$command+=' /NODEFAULTLIB:"../=ZLib/Zlibstat.lib" /NODEFAULTLIB:"../=ZLib/Unzip.lib" /NODEFAULTLIB:"../=Library/lzo2.lib" /NODEFAULTLIB:"../=Library/ijl15.lib"'
$engineDirectory=Join-Path $root '_Build\x64\Release\Lib_Engine'
$command=$command.Replace('"'+(Join-Path $engineDirectory 'Lib_Engine.lib')+'"',(@('SerialFile','ByteCrypt','CompByte','Rijndael','Method','SHA','DoubleBuffering','StdAfx')|ForEach-Object{'"'+(Join-Path $engineDirectory ($_+'.obj'))+'"'}) -join ' ')
& cmd /d /s /c $command
if($LASTEXITCODE -ne 0){throw 'Native map-list inspector build failed'}
Write-Output (Join-Path $out 'ReadNativeMap.exe')

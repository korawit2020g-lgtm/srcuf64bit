param([string]$Output='F:\srcuf64bit\test-results\SkillCompatibility-INTEReSports-20261026-01')
$ErrorActionPreference='Stop';$root='F:\srcuf64bit'
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or -not $Output.StartsWith($root+'\')){throw 'F-only inspection'}
New-Item -ItemType Directory -Path $Output -Force|Out-Null
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLSkill.cpp'),[Text.Encoding]::GetEncoding(28591))
$start=$source.IndexOf('BOOL GLSKILL::LoadFile (');$open=$source.IndexOf('{',$start);$depth=0;$actual=$null
for($i=$open;$i -lt $source.Length;++$i){if($source[$i] -eq '{'){++$depth}elseif($source[$i] -eq '}'){--$depth;if(!$depth){$actual=$source.Substring($start,$i-$start+1);break}}}
if(!$actual){throw 'Native skill loader missing'}
$actual=$actual.Replace('SFile >> dwSize;','SFile >> dwSize; AuditBlock(dwDataType,dwVer,dwSize,SFile.GetfTell());')
[IO.File]::WriteAllText((Join-Path $Output 'NativeSkillLoad.inc'),$actual,[Text.Encoding]::GetEncoding(28591))
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$args=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($path in $includes.Split(';')){if($path -and $path -notmatch '%\('){$args+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $path)).TrimEnd('\')+'"'}}
$objects=@(@('SerialFile','StringFile','BaseString','ByteCrypt','CompByte','Rijndael','Method','SHA','DoubleBuffering','STRINGUTILS','charset','StdAfx')|ForEach-Object{Join-Path $root ('_Build\x64\Release\Lib_Engine\'+$_+'.obj')})
$objects+=@(@('GLSkillBasic','GLSkillApply','GLSkillLearn','GLSkillExData','GLSkillSpecial','StdAfx')|ForEach-Object{Join-Path $root ('_Build\x64\Release\Lib_Client\'+$_+'.obj')})
$objectArgs=($objects|ForEach-Object{'"'+$_+'"'}) -join ' '
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$command='call "{0}" x64 -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS /I"{1}" {2} "{3}" /Fo"{1}\Inspect.obj" /Fe"{1}\Inspect.exe" /link {4} /OPT:REF /PDB:"{1}\Inspect.pdb" /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:lua50.lib /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib /NODEFAULTLIB:../=ZLib/Zlibstat.lib /NODEFAULTLIB:../=ZLib/Unzip.lib /NODEFAULTLIB:../=Library/lzo2.lib /NODEFAULTLIB:../=Library/ijl15.lib' -f $vc,$Output,($args -join ' '),(Join-Path $root 'Tools\InspectSkillCompatibility.cpp'),$objectArgs
& $env:ComSpec /d /s /c $command *> (Join-Path $Output 'compile.log')
if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $Output 'compile.log') -Tail 30;throw 'Inspector compile failed'}
'Built read-only native skill inspector: '+$Output

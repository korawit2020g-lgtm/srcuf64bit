param([string]$Output='F:\srcuf64bit\test-results\EquipmentNative-Systems03')
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($root -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only native probe'}
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'))
function Block([string]$marker){$at=$source.IndexOf($marker,[StringComparison]::Ordinal);if($at -lt 0){throw 'Missing function'}
 $start=$source.IndexOf('{',$at);$depth=0;for($i=$start;$i -lt $source.Length;++$i){if($source[$i] -eq '{'){++$depth}elseif($source[$i] -eq '}'){--$depth;if(!$depth){return $source.Substring($at,$i-$at+1)}}};throw 'Unclosed function'}
$code='#include "stdafx.h"'+"`r`n"+'#include "GLGaeaServer.h"'+"`r`n"+'#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterLootField.h"'+"`r`n"+'#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterBuildField.h"'+"`r`nnamespace {`r`n"+(Block 'EMSLOT ResolveWearSlot (')+"`r`n"+(Block 'LONGLONG EquipmentScore (')+"`r`n"+(Block 'bool TryEquipUpgrade (')+"`r`n}"
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'));$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0';$args=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){if($include -and $include -notmatch '%\('){$args+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
New-Item -ItemType Directory -Path $Output -Force|Out-Null
$probe=Join-Path $root 'Tools\EquipmentNativeProbe.generated.cpp'
[IO.File]::WriteAllText($probe,$code,[Text.UTF8Encoding]::new($false))
foreach($arch in @('x86','x64')){$dir=Join-Path $Output $arch;New-Item -ItemType Directory -Path $dir -Force|Out-Null
 $cmd='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}\probe.obj"' -f $vc,$arch,($args -join ' '),$probe,$dir
 & cmd /d /s /c $cmd 2>&1|Tee-Object -FilePath (Join-Path $dir 'native-compile.log');if($LASTEXITCODE -ne 0){throw 'Actual native equipment API compile failed'}
}
'PASS actual native equipment selection/swap API /c x86/x64; no database/server execution'

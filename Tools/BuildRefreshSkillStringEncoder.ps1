param([string]$Output='F:\srcuf64bit\build-temp\InterSkillConversion-20261026-01')
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
if(-not $Output.StartsWith($root+'\')){throw 'Build output must stay under F source workspace'}
New-Item -ItemType Directory -Path $Output -Force | Out-Null
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$includeArgs=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable)
$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
foreach($path in $includes.Split(';')){
    if($path -and $path -notmatch '%\('){
        $includeArgs+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $path)).TrimEnd('\')+'"'
    }
}
$objects=@('SerialFile','StringFile','BaseString','ByteCrypt','CompByte','Rijndael','Method','SHA','DoubleBuffering','STRINGUTILS','charset','StdAfx')|
    ForEach-Object{'"'+(Join-Path $root ('_Build\x64\Release\Lib_Engine\'+$_+'.obj'))+'"'}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$command='call "{0}" x64 -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {1} "{2}" /Fo"{3}\Encode.obj" /Fe"{3}\EncodeStrings.exe" /link {4} /OPT:REF /PDB:"{3}\Encode.pdb" /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:lua50.lib /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib /NODEFAULTLIB:../=ZLib/Zlibstat.lib /NODEFAULTLIB:../=ZLib/Unzip.lib /NODEFAULTLIB:../=Library/lzo2.lib /NODEFAULTLIB:../=Library/ijl15.lib' -f $vc,($includeArgs -join ' '),(Join-Path $root 'Tools\EncodeRefreshSkillStrings.cpp'),$Output,($objects -join ' ')
& $env:ComSpec /d /s /c $command *> (Join-Path $Output 'compile.log')
if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $Output 'compile.log') -Tail 25;throw 'Native encoder compile failed'}
'Built native Refresh skill string encoder: '+$Output

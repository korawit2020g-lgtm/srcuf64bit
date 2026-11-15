$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit';$archive='F:\Ran Refresh\Refresh Ran 150\Data\Glogic\Level\Level.rcc'
$out=Join-Path $root ('test-results\MapRequirements-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ',[Globalization.CultureInfo]::InvariantCulture))
New-Item -ItemType Directory -Path $out|Out-Null
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLLevelRequire.cpp'))
$loadSource=''
foreach($signature in @('BOOL SLEVEL_REQUIRE::LOAD (','void SLEVEL_REQUIRE::LOAD_0101 (','void SLEVEL_REQUIRE::LOAD_0102 (','void SLEVEL_REQUIRE::LOAD_0103 (','void SLEVEL_REQUIRE::LOAD_0200 (')){
    $start=$source.IndexOf($signature,[StringComparison]::Ordinal);if($start -lt 0){throw ('Missing native loader '+$signature)}
    $open=$source.IndexOf('{',$start);$depth=0;$found=$false
    for($at=$open;$at -lt $source.Length;++$at){if($source[$at] -eq '{'){++$depth}elseif($source[$at] -eq '}'){--$depth;if($depth -eq 0){$loadSource+=$source.Substring($start,$at-$start+1)+"`r`n";$found=$true;break}}}
    if(!$found){throw 'Unbalanced native loader'}
}
[IO.File]::WriteAllText((Join-Path $out 'NativeLevelRequireLoad.inc'),$loadSource,[Text.Encoding]::ASCII)
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){if($include -and $include -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$flags='/nologo /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS /I"'+$out+'" '+($arguments -join ' ')
$libraries=@('_Build\x64\Release\Lib_Engine\Lib_Engine.lib','_Build\x64\Release\Lib_Helper\Lib_Helper.lib',
    '=ZLIB\x64\Unzip64.lib','=ZLIB\x64\zlibstat64.lib','=Library\x64\lzo2.lib','=Lua\x64\lua50.lib',
    'ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib',
    'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x64\d3dx9.lib')
$libArgs=($libraries|ForEach-Object{'"'+(Join-Path $root $_)+'"'}) -join ' '
$before=(Get-FileHash -LiteralPath $archive).Hash
$cmd='call "{0}" x64 -vcvars_ver=14.50.35717 >nul && cl {1} "{2}" /Fo"{3}\Read.obj" /Fe"{3}\Read.exe" /link {4} /OPT:REF /PDB:"{3}\Read.pdb" /NODEFAULTLIB:Zlibstat.lib /NODEFAULTLIB:Unzip.lib /NODEFAULTLIB:ijl15.lib /NODEFAULTLIB:lzo2.lib /NODEFAULTLIB:lua50.lib /NODEFAULTLIB:tbb.lib /NODEFAULTLIB:ggsrvlib.lib /NODEFAULTLIB:../=ZLib/Unzip.lib /NODEFAULTLIB:../=ZLib/Zlibstat.lib /NODEFAULTLIB:../=Library/ijl15.lib winmm.lib imm32.lib version.lib ws2_32.lib dsound.lib dinput8.lib d3d9.lib dxguid.lib dbghelp.lib' -f $vc,$flags,(Join-Path $root 'Tools\ReadRanLifeMapRequirements.cpp'),$out,$libArgs
& $env:ComSpec /d /s /c $cmd *> (Join-Path $out 'compile.log')
if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $out 'compile.log') -Tail 30;throw 'Native inspector compile failed'}
Copy-Item -LiteralPath (Join-Path $root 'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\bin\x64\D3DX9_43.dll') -Destination $out
& (Join-Path $out 'Read.exe') $archive | Tee-Object -FilePath (Join-Path $out 'requirements.log')
$exit=$LASTEXITCODE;$after=(Get-FileHash -LiteralPath $archive).Hash
if($before -ne $after){throw 'Input RCC changed'}
('INPUT_RCC_UNCHANGED SHA256='+$after)|Tee-Object -FilePath (Join-Path $out 'requirements.log') -Append
('Output: '+$out)
if($exit -ne 0){throw 'Native requirement inspection failed'}

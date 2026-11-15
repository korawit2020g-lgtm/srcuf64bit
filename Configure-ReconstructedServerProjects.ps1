Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
$utf8=New-Object Text.UTF8Encoding($false)
$d3dx='$(SolutionDir)ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release\lib\x64\d3dx9.lib'
$deps=$d3dx+';$(SolutionDir)=ZLIB\x64\zlibstat64.lib;$(SolutionDir)=ZLIB\x64\Unzip64.lib;$(SolutionDir)=Library\x64\lzo2.lib;$(SolutionDir)=Lua\x64\lua50.lib;$(SolutionDir)ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib;dsound.lib;dinput8.lib;d3d9.lib;dxguid.lib;dbghelp.lib;winmm.lib;imm32.lib;version.lib;%(AdditionalDependencies)'
$ignore='ggsrvlib.lib;Zlibstat.lib;Unzip.lib;Unzipd.lib;ijl15.lib;libci.lib;libc.lib;libcmt.lib;%(IgnoreSpecificDefaultLibraries)'
foreach($name in @('ServerSession','ServerLogin','ServerField','ServerAgent')) {
  $path=Join-Path $root "$name\$name.vcxproj"
  $text=[IO.File]::ReadAllText($path)
  $old32=@([regex]::Matches($text,'(?s)<ItemDefinitionGroup Condition="[^"\r\n]*\|Win32[^"\r\n]*">.*?</ItemDefinitionGroup>') | ForEach-Object Value)
  foreach($config in @('Debug','Release')) {
    $pattern='(?s)<ItemDefinitionGroup Condition="'+[regex]::Escape("'`$(Configuration)|`$(Platform)'=='$config|x64'")+'">.*?</ItemDefinitionGroup>'
    $matches=[regex]::Matches($text,$pattern)
    if($matches.Count -ne 1){throw "Expected one x64 group: $name $config"}
    $group=$matches[0].Value
    if([regex]::Matches($group,'<AdditionalDependencies>').Count -ne 1){throw 'Missing dependency property'}
    $group=[regex]::Replace($group,'<AdditionalDependencies>[^<]*</AdditionalDependencies>',[Text.RegularExpressions.MatchEvaluator]{param($m) '<AdditionalDependencies>'+$deps+'</AdditionalDependencies>'})
    $group=[regex]::Replace($group,'<IgnoreSpecificDefaultLibraries>[^<]*</IgnoreSpecificDefaultLibraries>',[Text.RegularExpressions.MatchEvaluator]{param($m) '<IgnoreSpecificDefaultLibraries>'+$ignore+'</IgnoreSpecificDefaultLibraries>'})
    $text=$text.Remove($matches[0].Index,$matches[0].Length).Insert($matches[0].Index,$group)
  }
  $text=$text.Replace('<OutDir>$(SolutionDir)_Build\x64\$(Configuration)\$(ProjectName)\</OutDir>','<OutDir>$(SolutionDir)_Bin\x64\$(Configuration)\</OutDir>')
  $new32=@([regex]::Matches($text,'(?s)<ItemDefinitionGroup Condition="[^"\r\n]*\|Win32[^"\r\n]*">.*?</ItemDefinitionGroup>') | ForEach-Object Value)
  if(($old32 -join "`n") -cne ($new32 -join "`n")){throw 'Win32 settings changed'}
  $null=[xml]$text
  [IO.File]::WriteAllText($path,$text,$utf8)
  Write-Output "CONFIGURED_X64_ONLY $name"
}

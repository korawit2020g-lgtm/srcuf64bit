param([string]$Output='F:\srcuf64bit\test-results\PotionService-20261025-01')
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only reconstruction test'}
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$project=[xml][IO.File]::ReadAllText((Join-Path $root 'Lib_Client\Lib_Client.vcxproj'))
$ns=[Xml.XmlNamespaceManager]::new($project.NameTable);$ns.AddNamespace('p','http://schemas.microsoft.com/developer/msbuild/2003')
$includes=$project.SelectNodes('//p:ItemDefinitionGroup/p:ClCompile/p:AdditionalIncludeDirectories',$ns)[0].InnerText
$sdk='C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0'
$arguments=@('shared','um','ucrt','winrt')|ForEach-Object{'/I"'+(Join-Path $sdk $_)+'"'}
foreach($include in $includes.Split(';')){if($include -and $include -notmatch '%\('){$arguments+='/I"'+[IO.Path]::GetFullPath((Join-Path (Join-Path $root 'Lib_Client') $include)).TrimEnd('\')+'"'}}
foreach($target in @('x64','x86')){
    $directory=Join-Path $Output $target;New-Item -ItemType Directory -Force -Path $directory|Out-Null
    $command='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /c /EHsc /O2 /Gy /MD /W0 /DWIN32 /DNDEBUG /D_LIB /DKR_PARAM /D_AFXDLL /D_MBCS {2} "{3}" /Fo"{4}\PotionService.obj"' -f $vc,$target,($arguments -join ' '),(Join-Path $root 'Tools\PotionServiceNativeCompileProbe.cpp'),$directory
    & cmd /d /s /c $command 2>&1 | Tee-Object -FilePath (Join-Path $directory 'native-compile.log')
    if($LASTEXITCODE -ne 0){throw "Potion service native compile failed: $target"}
}
'PASS actual potion service + supply/consumable native-header compile x64/x86. No DB or server execution.'

param([string]$Output='F:\srcuf64bit\test-results\InterAssetUpdate-20261030-01\NativeTools')
$ErrorActionPreference='Stop'
$root='F:\srcuf64bit'
if(-not $Output.StartsWith($root+'\')){throw 'Output must remain below the F source workspace'}
New-Item -ItemType Directory -Path $Output -Force | Out-Null
$include=Join-Path $root 'ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\include'
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach($name in @('InspectXAssetReferences','ValidateXFiles','ValidateTextureFiles')) {
    $command='call "{0}" x86 -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MT /W3 /DWIN32 /DNDEBUG /I"{1}" "{2}" /Fo"{3}\{4}.obj" /Fe"{3}\{4}.exe" /link /PDB:"{3}\{4}.pdb"' -f $vc,$include,(Join-Path $root ('Tools\'+$name+'.cpp')),$Output,$name
    & $env:ComSpec /d /s /c $command *> (Join-Path $Output ($name+'-compile.log'))
    if($LASTEXITCODE -ne 0){Get-Content -LiteralPath (Join-Path $Output ($name+'-compile.log')) -Tail 30;throw ('Validator compile failed: '+$name)}
}
Get-ChildItem -LiteralPath $Output -Filter '*.exe' | Select-Object Name,Length

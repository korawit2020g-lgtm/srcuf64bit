$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit') { throw 'Reconstruction F tree only' }
$vsDevCmd = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat'
$source = Join-Path $root 'ThirdParty\ServerX64Compat\ServerX64Compat.cpp'
$outputDir = Join-Path $root 'ThirdParty\ServerX64Compat\x64\Release'
$object = Join-Path $outputDir 'ServerX64Compat.obj'
$library = Join-Path $outputDir 'ServerX64Compat.lib'

New-Item -ItemType Directory -Force -Path $outputDir | Out-Null

$command = @"
call "$vsDevCmd" -arch=x64 -host_arch=x64 -vcvars_ver=14.50.35717 >nul && cl /nologo /c /O2 /MD /EHsc /I"C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\shared" /I"C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\um" /I"$root\=DXInclude" /I"$root\=Include" /I"$root\=TbbLib\include" /Fo"$object" "$source" && lib /nologo /OUT:"$library" "$object"
"@

cmd.exe /d /s /c $command
if ($LASTEXITCODE -ne 0) { throw "ServerX64Compat build failed with exit code $LASTEXITCODE" }
Write-Host $library

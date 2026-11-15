$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$vsDevCmd = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat'
$zlibRoot = Join-Path $root 'ThirdParty\zlib-1.1.4'
$minizipRoot = Join-Path $root 'ThirdParty\minizip-0.22'
$source = Join-Path $minizipRoot 'unzip.c'
$ioSource = Join-Path $minizipRoot 'ioapi.c'
$outputDir = Join-Path $root '=ZLib\x64'
$object = Join-Path $outputDir 'unzip.obj'
$ioObject = Join-Path $outputDir 'ioapi.obj'
$library = Join-Path $outputDir 'Unzip.lib'

New-Item -ItemType Directory -Force -Path $outputDir | Out-Null

$command = @"
call "$vsDevCmd" -arch=x64 -host_arch=x64 >nul && cl /nologo /c /O2 /MD /DWIN32 /I"$zlibRoot" /I"$minizipRoot" /Fo"$object" "$source" && cl /nologo /c /O2 /MD /DWIN32 /I"$zlibRoot" /I"$minizipRoot" /Fo"$ioObject" "$ioSource" && lib /nologo /OUT:"$library" "$object" "$ioObject"
"@

cmd.exe /d /s /c $command
if ($LASTEXITCODE -ne 0) { throw "Unzip x64 build failed with exit code $LASTEXITCODE" }
Write-Host $library

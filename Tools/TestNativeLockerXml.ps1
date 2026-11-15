param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientLocker6x6Fix-20261016')
$ErrorActionPreference='Stop'
$qa=Join-Path $PackageRoot 'QA\native-xml'
New-Item -ItemType Directory -Path $qa -Force | Out-Null
# Compile the unchanged parser/decrypt method bodies without the game's MFC PCH.
# Only include wiring changes in these generated QA copies, never production files.
$shim='#define NOMINMAX'+"`r`n"+'#include <windows.h>'+"`r`n"+'#include <tchar.h>'+"`r`n"+'#include "D:/srcuf64bit/Lib_Engine/Crypt.h"'+"`r`n"
[IO.File]::WriteAllText((Join-Path $qa 'GuiProbePch.h'),$shim,[Text.Encoding]::ASCII)
foreach($name in @('tinyxml.cpp','tinyxmlparser.cpp','tinyxmlerror.cpp')){
    $path='D:\srcuf64bit\Lib_Engine\GUInterface\'+$name
    $text=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes($path))
    $text=$text.Replace('#include "stdafx.h"','#include "GuiProbePch.h"')
    $text=[regex]::Replace($text,'(?m)^#include "\.\./Lib_Engine/Crypt.h"[^\r\n]*','// Crypt declarations supplied by GuiProbePch.h')
    [IO.File]::WriteAllText((Join-Path $qa $name),$text,[Text.UTF8Encoding]::new($false))
}
$crypto=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_Engine\Crypt.cpp')
$method=[regex]::Match($crypto,'(?ms)^\tvoid Decryption\(BYTE \*B,int dwSize\)\r?\n\t\{.*?^\t\}')
if(-not $method.Success){throw 'Native GUI decrypt method not found'}
[IO.File]::WriteAllText((Join-Path $qa 'GuiCrypto.cpp'),('#include "GuiProbePch.h"'+"`r`n"+'namespace CCrypt {'+"`r`n"+$method.Value+"`r`n}"),[Text.UTF8Encoding]::new($false))
& cmd /d /c 'D:\srcuf\Tools\TestNativeLockerXml.cmd'
if($LASTEXITCODE -ne 0){throw 'Native GUI XML regression failed'}

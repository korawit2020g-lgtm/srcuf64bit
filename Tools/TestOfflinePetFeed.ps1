param(
    [Parameter(Mandatory=$true)][string]$Output,
    [Parameter(Mandatory=$true)][string]$SourceRoot
)
$ErrorActionPreference = 'Stop'
$taskTestRoot = Split-Path -Parent $PSScriptRoot
$taskApprovedRoot = 'F:\srcuf64bit'
$taskApprovedParent = $taskApprovedRoot
if ([IO.Path]::GetFullPath($taskTestRoot).TrimEnd('\') -ine $taskApprovedRoot -or
    [IO.Path]::GetFullPath($SourceRoot).TrimEnd('\') -ine $taskApprovedRoot) {
    throw 'This recovery runner accepts only the reviewed F source tree'
}
if ($Output -notmatch '^[Ff]:\\' -or $Output -match '(?:^|[\\/])\.\.?([\\/]|$)|[%!^&"<>|]' -or
    -not [IO.Path]::GetFullPath($Output).StartsWith($taskApprovedParent+'\',[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Output must be a new canonical child of the reviewed F rebuild parent'
}
$Output = [IO.Path]::GetFullPath($Output).TrimEnd('\')
if (Test-Path -LiteralPath $Output) {throw 'Refusing to overwrite an existing test output'}
$taskAncestor = Split-Path -Parent $Output
while ($taskAncestor) {
    if ((Test-Path -LiteralPath $taskAncestor) -and
        ((Get-Item -LiteralPath $taskAncestor).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'Reparse output ancestor rejected'
    }
    $taskAncestor = Split-Path -Parent $taskAncestor
}
$taskLogic = Join-Path $SourceRoot 'Lib_Client\G-Logic'
$taskController = Join-Path $taskLogic 'GLBotSystem'
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$taskOldLocation = Get-Location
$taskOldTemp = $env:TEMP; $taskOldTmp = $env:TMP
try {
Set-Location -LiteralPath $Output
$env:TEMP = $Output; $env:TMP = $Output

# Preserve production item and effect symbols, including the native PET_FOOD type.
$taskDefinition = [IO.File]::ReadAllText((Join-Path $taskLogic 'GLItemDef.h'), [Text.Encoding]::GetEncoding(28591))
$taskEnums = @()
foreach ($taskName in @('EMITEM_TYPE', 'EMITEM_DRUG')) {
    $taskEnum = [regex]::Match($taskDefinition, '(?s)\benum\s+' + $taskName + '\s*\{.*?\}\s*;')
    if (-not $taskEnum.Success) {throw "Cannot extract production $taskName enum"}
    $taskText = [regex]::Replace($taskEnum.Value, '(?s)/\*.*?\*/', '')
    $taskText = [regex]::Replace($taskText, '(?m)//[^\r\n]*', '')
    $taskEnums += $taskText
}
[IO.File]::WriteAllText((Join-Path $Output 'OfflinePetItemEnums.h'), "#pragma once`r`n" + ($taskEnums -join "`r`n"), [Text.Encoding]::ASCII)

$taskFeed = [IO.File]::ReadAllText((Join-Path $taskController 'OfflinePetFeed.inl'))
foreach ($taskRequired in @('IncreaseFull(', 'DoDrugInvenItem(', 'SIMPLE_CHECK_ITEM(', 'IsCoolTime(', 'ITEM_PET_FOOD', 'PetFeedRules::ShouldFeed(')) {
    if (-not $taskFeed.Contains($taskRequired)) {throw "Missing existing pet/item feed contract: $taskRequired"}
}
if ($taskFeed -match 'wTurnNum\s*(--|\+\+|[-+]?=(?!=))|DeleteItem\s*\(') {
    throw 'Offline pet adapter must leave inventory mutation to canonical consumer'
}

$taskVC = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach ($taskArch in @('x86', 'x64')) {
    $taskCompiler = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717\bin\Hostx64\$taskArch\cl.exe"
    if (-not (Test-Path -LiteralPath $taskCompiler -PathType Leaf)) {throw 'Pinned 14.50 compiler missing'}
    $taskDirectory = Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
    $taskTest = Join-Path $taskTestRoot 'Tests\OfflinePetFeedTests.cpp'
    $taskExe = Join-Path $taskDirectory 'OfflinePetFeedTests.exe'
    $taskObject = Join-Path $taskDirectory 'OfflinePetFeedTests.obj'
    $taskCommand = 'call "{0}" {1} -vcvars_ver=14.50 >nul && "{7}" /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" "{4}" /Fo"{5}" /Fe"{6}" /Fd"{6}.pdb" && "{6}"' -f $taskVC, $taskArch, $Output, $taskController, $taskTest, $taskObject, $taskExe, $taskCompiler
    & cmd /d /s /c $taskCommand
    if ($LASTEXITCODE -ne 0) {throw "$taskArch actual offline pet feed test failed: $LASTEXITCODE"}
}
'PASS: x86/x64 compiled actual pet feed adapter and shared threshold; mocked canonical handlers, no live DB/game test'
} finally {
    $env:TEMP = $taskOldTemp; $env:TMP = $taskOldTmp
    Set-Location -LiteralPath $taskOldLocation.Path
}

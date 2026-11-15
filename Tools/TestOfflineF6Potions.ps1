param(
    [Parameter(Mandatory=$true)][string]$Output,
    [Parameter(Mandatory=$true)][string]$SourceRoot,
    [Parameter(Mandatory=$true)][string]$RuntimeRoot
)
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
$taskApprovedRoot = 'F:\srcuf64bit'
$taskApprovedParent = $taskApprovedRoot
if ([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ine $taskApprovedRoot -or
    [IO.Path]::GetFullPath($SourceRoot).TrimEnd('\') -ine $taskApprovedRoot -or
    [IO.Path]::GetFullPath($RuntimeRoot).TrimEnd('\') -ine $taskApprovedRoot) {
    throw 'This recovery runner accepts only the reviewed F source/runtime tree'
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

# Compile against the real enum declaration, retaining symbolic values from the
# running server's item definition rather than copying numeric constants here.
$taskDefinition = [IO.File]::ReadAllText((Join-Path $RuntimeRoot 'Lib_Client\G-Logic\GLItemDef.h'), [Text.Encoding]::GetEncoding(28591))
$taskEnum = [regex]::Match($taskDefinition, '(?s)\benum\s+EMITEM_DRUG\s*\{.*?\}\s*;')
if (-not $taskEnum.Success) {throw 'Cannot extract production EMITEM_DRUG enum'}
$taskEnumText = [regex]::Replace($taskEnum.Value, '(?s)/\*.*?\*/', '')
$taskEnumText = [regex]::Replace($taskEnumText, '(?m)//[^\r\n]*', '')
[IO.File]::WriteAllText((Join-Path $Output 'PotionDrugEnum.h'), "#pragma once`r`n" + $taskEnumText, [Text.Encoding]::ASCII)

$taskUse = [IO.File]::ReadAllText((Join-Path $taskController 'OfflineF6PotionUse.inl'))
if (-not $taskUse.Contains('MsgReqInvenDrug(') -or -not $taskUse.Contains('SIMPLE_CHECK_ITEM(')) {
    throw 'Offline potion path must use canonical eligibility and inventory consumption'
}
if ($taskUse -match '\.INCREASE\s*\(|\.wNow\s*=(?!=)|\.wTurnNum\s*[-+]?=(?!=)') {
    throw 'Offline adapter must not grant recovery or edit inventory directly'
}

$taskVC = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach ($taskArch in @('x86', 'x64')) {
    $taskDirectory = Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
    foreach ($taskName in @('F6PotionRulesTests', 'OfflineF6PotionUseTests')) {
        $taskCompiler = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717\bin\Hostx64\$taskArch\cl.exe"
        if (-not (Test-Path -LiteralPath $taskCompiler -PathType Leaf)) {throw 'Pinned 14.50 compiler missing'}
        $taskTest = Join-Path $taskRoot "Tests\$taskName.cpp"
        $taskExe = Join-Path $taskDirectory "$taskName.exe"
        $taskObject = Join-Path $taskDirectory "$taskName.obj"
        $taskCommand = 'call "{0}" {1} -vcvars_ver=14.50 >nul && "{8}" /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" /I"{4}" "{5}" /Fo"{6}" /Fe"{7}" /Fd"{7}.pdb" && "{7}"' -f $taskVC, $taskArch, $Output, $taskLogic, $taskController, $taskTest, $taskObject, $taskExe, $taskCompiler
        & cmd /d /s /c $taskCommand
        if ($LASTEXITCODE -ne 0) {throw "$taskArch $taskName failed with exit code $LASTEXITCODE"}
    }
}
'PASS: x86/x64 compiled actual shared rules and production inventory adapter; mocked canonical handler, no live DB/game test'
} finally {
    $env:TEMP = $taskOldTemp; $env:TMP = $taskOldTmp
    Set-Location -LiteralPath $taskOldLocation.Path
}

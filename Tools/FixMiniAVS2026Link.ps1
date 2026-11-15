$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit') { throw 'Reconstruction F tree only' }
$encoding = [System.Text.Encoding]::GetEncoding(28591)

$sourcePath = Join-Path $root 'Lib_Client\G-Logic\GLCharactorReq.cpp'
$source = $encoding.GetString([System.IO.File]::ReadAllBytes($sourcePath))
$oldDefinition = 'inline bool GLCharacter::IsInsertToInven ( PITEMCLIENTDROP pItemDrop )'
$newDefinition = 'bool GLCharacter::IsInsertToInven ( PITEMCLIENTDROP pItemDrop )'
if ($source.Contains($oldDefinition)) {
    $source = $source.Replace($oldDefinition, $newDefinition)
    [System.IO.File]::WriteAllBytes($sourcePath, $encoding.GetBytes($source))
}
elseif (-not $source.Contains($newDefinition)) {
    throw 'GLCharacter::IsInsertToInven definition was not found'
}

$projectPath = Join-Path $root 'GameClient\GameClient.vcxproj'
$project = [System.IO.File]::ReadAllText($projectPath)
if (-not $project.Contains('legacy_stdio_definitions.lib;')) {
    $project = $project.Replace('version.lib;%(AdditionalDependencies)', 'version.lib;legacy_stdio_definitions.lib;%(AdditionalDependencies)')
}
$project = $project.Replace('<OutDir>$(SolutionDir)_Build\$(Configuration)\$(ProjectName)\</OutDir>', '<OutDir>$(SolutionDir)_Bin\$(Configuration)\</OutDir>')
[System.IO.File]::WriteAllText($projectPath, $project, [System.Text.UTF8Encoding]::new($false))

Write-Host 'MiniA VS2026 compatibility link settings updated.'

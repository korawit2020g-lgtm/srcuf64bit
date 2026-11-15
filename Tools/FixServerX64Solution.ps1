$ErrorActionPreference = 'Stop'

$rootPath = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($rootPath).TrimEnd('\') -ine 'F:\srcuf64bit') {
    throw 'This reconstruction copy may write only to the fixed F: build tree.'
}
$solutionPath = Join-Path $rootPath 'RanOnline-Server-x64.sln'
$solutionText = [IO.File]::ReadAllText($solutionPath)
$newline = [Environment]::NewLine
$projectGuids = [regex]::Matches(
    $solutionText,
    '(?m)^Project\([^\r\n]+\) = "[^"]+", "[^"]+", "(\{[0-9A-Fa-f-]+\})"\r?$'
) | ForEach-Object { $_.Groups[1].Value.ToUpperInvariant() }

if ($projectGuids.Count -ne 10) {
    throw "Expected 10 projects in the server solution, found $($projectGuids.Count)."
}

$tab = ([char]9).ToString()
$solutionConfigurations = @(
    $tab + 'GlobalSection(SolutionConfigurationPlatforms) = preSolution'
    $tab + $tab + 'Debug|x64 = Debug|x64'
    $tab + $tab + 'Release|x64 = Release|x64'
    $tab + 'EndGlobalSection'
) -join $newline

$projectConfigurationLines = New-Object Collections.Generic.List[string]
$projectConfigurationLines.Add($tab + 'GlobalSection(ProjectConfigurationPlatforms) = postSolution')
foreach ($projectGuid in $projectGuids) {
    $projectConfigurationLines.Add($tab + $tab + "$projectGuid.Debug|x64.ActiveCfg = Debug|x64")
    $projectConfigurationLines.Add($tab + $tab + "$projectGuid.Debug|x64.Build.0 = Debug|x64")
    $projectConfigurationLines.Add($tab + $tab + "$projectGuid.Release|x64.ActiveCfg = Release|x64")
    $projectConfigurationLines.Add($tab + $tab + "$projectGuid.Release|x64.Build.0 = Release|x64")
}
$projectConfigurationLines.Add($tab + 'EndGlobalSection')
$projectConfigurations = $projectConfigurationLines -join $newline

$solutionPattern = '(?ms)^\tGlobalSection\(SolutionConfigurationPlatforms\) = preSolution.*?^\tEndGlobalSection'
$projectPattern = '(?ms)^\tGlobalSection\(ProjectConfigurationPlatforms\) = postSolution.*?^\tEndGlobalSection'
if (([regex]::Matches($solutionText, $solutionPattern)).Count -ne 1) {
    throw 'Solution configuration section was not found exactly once.'
}
if (([regex]::Matches($solutionText, $projectPattern)).Count -ne 1) {
    throw 'Project configuration section was not found exactly once.'
}

$solutionText = [regex]::Replace($solutionText, $solutionPattern, $solutionConfigurations)
$solutionText = [regex]::Replace($solutionText, $projectPattern, $projectConfigurations)
[IO.File]::WriteAllText($solutionPath, $solutionText, (New-Object Text.UTF8Encoding($true)))
Write-Host "Configured $($projectGuids.Count) server projects for Debug|x64 and Release|x64."

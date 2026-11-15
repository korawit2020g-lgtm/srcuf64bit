$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$projects = @(
    'ServerSession\ServerSession.vcxproj',
    'ServerLogin\ServerLogin.vcxproj',
    'ServerField\ServerField.vcxproj',
    'ServerAgent\ServerAgent.vcxproj'
)

foreach ($relativePath in $projects) {
    $path = Join-Path $root $relativePath
    $text = [System.IO.File]::ReadAllText($path)
    $changed = $false

    foreach ($configuration in @('Debug', 'Release')) {
        $condition = "'`$(Configuration)|`$(Platform)'=='$configuration|x64'"
        $conditionPattern = [regex]::Escape($condition)
        $groupPattern = '(?s)(<ItemDefinitionGroup Condition="' + $conditionPattern + '">.*?</ItemDefinitionGroup>)'
        $match = [regex]::Match($text, $groupPattern)
        if (-not $match.Success) {
            throw "Missing $configuration|x64 ItemDefinitionGroup in $relativePath"
        }

        $group = $match.Value
        if ($group -notmatch '<AdditionalLibraryDirectories>.*?=Library\\x64') {
            $updatedGroup = [regex]::Replace(
                $group,
                '<Link>',
                "<Link>`r`n      <AdditionalLibraryDirectories>..\=Library\x64;%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>",
                1)
            $text = $text.Substring(0, $match.Index) + $updatedGroup + $text.Substring($match.Index + $match.Length)
            $changed = $true
        }
    }

    if ($changed) {
        [System.IO.File]::WriteAllText($path, $text, [System.Text.UTF8Encoding]::new($false))
        Write-Host "Updated $relativePath"
    }
    else {
        Write-Host "Already updated $relativePath"
    }
}

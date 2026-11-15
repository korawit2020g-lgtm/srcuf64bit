$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$projects = @('ServerSession', 'ServerLogin', 'ServerField', 'ServerAgent')

foreach ($project in $projects) {
    $path = Join-Path $root "$project\$project.vcxproj"
    $text = [System.IO.File]::ReadAllText($path)

    foreach ($configuration in @('Debug', 'Release')) {
        $condition = [regex]::Escape("<ItemDefinitionGroup Condition=`"'`$(Configuration)|`$(Platform)'=='$configuration|x64'`">")
        $pattern = "(?s)($condition.*?<IgnoreSpecificDefaultLibraries>)(.*?)(</IgnoreSpecificDefaultLibraries>)"
        $match = [regex]::Match($text, $pattern)
        if (-not $match.Success) {
            throw "x64 linker settings were not found in $path ($configuration)"
        }

        $libraries = $match.Groups[2].Value
        if ($libraries -notmatch '(^|;)ggsrvlib\.lib(;|$)') {
            $replacement = $match.Groups[1].Value + 'ggsrvlib.lib;' + $libraries + $match.Groups[3].Value
            $text = $text.Remove($match.Index, $match.Length).Insert($match.Index, $replacement)
        }
    }

    [System.IO.File]::WriteAllText($path, $text, [System.Text.UTF8Encoding]::new($false))
}

Write-Host 'Ignored ggsrvlib.lib for Debug/Release x64 in all four server projects.'

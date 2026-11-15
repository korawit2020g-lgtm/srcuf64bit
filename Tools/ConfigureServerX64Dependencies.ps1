$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$projects = @('ServerSession', 'ServerLogin', 'ServerField', 'ServerAgent')
$d3dxRoot = '$(SolutionDir)ThirdParty\Microsoft.DXSDK.D3DX.9.29.952.3\build\native\release'
$dependencies = "$d3dxRoot\lib\x64\d3dx9.lib;`$(SolutionDir)=ZLib\x64\zlibstat64.lib;`$(SolutionDir)=ZLib\x64\Unzip64.lib;`$(SolutionDir)ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib;"
$ignored = 'ggsrvlib.lib;Zlibstat.lib;Unzip.lib;Unzipd.lib;ijl15.lib;'
$copyCommand = "copy /Y `"$d3dxRoot\bin\x64\D3DX9_43.dll`" `"`$(SolutionDir)_Bin\x64\`$(Configuration)\D3DX9_43.dll`""

Copy-Item -LiteralPath (Join-Path $root '=ZLib\x64\zlibSTAT.lib') -Destination (Join-Path $root '=ZLib\x64\zlibstat64.lib') -Force
Copy-Item -LiteralPath (Join-Path $root '=ZLib\x64\Unzip.lib') -Destination (Join-Path $root '=ZLib\x64\Unzip64.lib') -Force

foreach ($project in $projects) {
    $path = Join-Path $root "$project\$project.vcxproj"
    $text = [System.IO.File]::ReadAllText($path)

    foreach ($configuration in @('Debug', 'Release')) {
        $propertyCondition = "<PropertyGroup Condition=`"'`$(Configuration)|`$(Platform)'=='$configuration|x64'`">"
        $oldOutDir = "$propertyCondition`r`n    <OutDir>`$(SolutionDir)_Build\x64\`$(Configuration)\`$(ProjectName)\</OutDir>"
        $newOutDir = "$propertyCondition`r`n    <OutDir>`$(SolutionDir)_Bin\x64\`$(Configuration)\</OutDir>"
        $text = $text.Replace($oldOutDir, $newOutDir)

        $condition = [regex]::Escape("<ItemDefinitionGroup Condition=`"'`$(Configuration)|`$(Platform)'=='$configuration|x64'`">")
        $groupPattern = "(?s)$condition.*?</ItemDefinitionGroup>"
        $groupMatch = [regex]::Match($text, $groupPattern)
        if (-not $groupMatch.Success) { throw "x64 group not found: $project $configuration" }

        $group = $groupMatch.Value
        if (-not $group.Contains('ServerX64Compat.lib')) {
            $group = $group.Replace('<AdditionalDependencies>', "<AdditionalDependencies>$dependencies")
        }

        if (-not $group.Contains('Zlibstat.lib;Unzip.lib;Unzipd.lib;ijl15.lib;')) {
            $group = $group.Replace('<IgnoreSpecificDefaultLibraries>', "<IgnoreSpecificDefaultLibraries>$ignored")
        }

        if (-not $group.Contains('D3DX9_43.dll')) {
            $postBuild = "    <PostBuildEvent>`r`n      <Command>$copyCommand</Command>`r`n    </PostBuildEvent>`r`n"
            $group = $group.Replace('  </ItemDefinitionGroup>', "$postBuild  </ItemDefinitionGroup>")
        }

        $text = $text.Remove($groupMatch.Index, $groupMatch.Length).Insert($groupMatch.Index, $group)
    }

    [System.IO.File]::WriteAllText($path, $text, [System.Text.UTF8Encoding]::new($false))
}

Write-Host 'Configured real x64 D3DX/zlib/unzip dependencies and server-only compatibility shims.'

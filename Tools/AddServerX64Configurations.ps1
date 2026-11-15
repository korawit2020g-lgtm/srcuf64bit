$ErrorActionPreference = 'Stop'

$rootPath = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($rootPath).TrimEnd('\') -ine 'F:\srcuf64bit') {
    throw 'This reconstruction copy may write only to the fixed F: build tree.'
}
$projectNames = @(
    'BugTrap',
    'Lib_Client',
    'Lib_ClientUI',
    'Lib_Engine',
    'Lib_Helper',
    'Lib_Network',
    'ServerSession',
    'ServerLogin',
    'ServerField',
    'ServerAgent'
)
$msbuildNamespace = 'http://schemas.microsoft.com/developer/msbuild/2003'

function Get-NodeDepth {
    param([Xml.XmlNode]$Node)
    $depth = 0
    while ($null -ne $Node.ParentNode) {
        $depth++
        $Node = $Node.ParentNode
    }
    return $depth
}

function Test-X64Scope {
    param([Xml.XmlNode]$Node)
    while ($null -ne $Node) {
        if ($Node.Attributes) {
            $condition = $Node.Attributes['Condition']
            if ($condition -and $condition.Value -match '\|x64') {
                return $true
            }
            $include = $Node.Attributes['Include']
            if ($Node.LocalName -eq 'ProjectConfiguration' -and $include -and $include.Value -match '\|x64$') {
                return $true
            }
        }
        $Node = $Node.ParentNode
    }
    return $false
}

function Add-X64ToOutputPath {
    param([string]$Value, [string]$Anchor)
    $needle = $Anchor + '\'
    if ($Value.Contains($needle) -and -not $Value.Contains($needle + 'x64\')) {
        return $Value.Replace($needle, $needle + 'x64\')
    }
    return $Value
}

foreach ($projectName in $projectNames) {
    $projectPath = Join-Path (Join-Path $rootPath $projectName) ($projectName + '.vcxproj')
    $document = New-Object Xml.XmlDocument
    $document.PreserveWhitespace = $true
    $document.Load($projectPath)

    $namespaceManager = New-Object Xml.XmlNamespaceManager($document.NameTable)
    $namespaceManager.AddNamespace('m', $msbuildNamespace)

    $existingX64 = $document.SelectSingleNode("//m:ProjectConfiguration[@Include='Release|x64']", $namespaceManager)
    if ($existingX64) {
        Write-Host "Skipping existing x64 configurations in $projectName"
        continue
    }

    $configurationGroup = $document.SelectSingleNode('//m:ItemGroup[m:ProjectConfiguration]', $namespaceManager)
    if (-not $configurationGroup) {
        throw "Project configuration group not found in $projectPath"
    }

    foreach ($configuration in @('Debug', 'Release')) {
        $projectConfiguration = $document.CreateElement('ProjectConfiguration', $msbuildNamespace)
        $projectConfiguration.SetAttribute('Include', "$configuration|x64")
        $configurationNode = $document.CreateElement('Configuration', $msbuildNamespace)
        $configurationNode.InnerText = $configuration
        $platformNode = $document.CreateElement('Platform', $msbuildNamespace)
        $platformNode.InnerText = 'x64'
        [void]$projectConfiguration.AppendChild($configurationNode)
        [void]$projectConfiguration.AppendChild($platformNode)
        [void]$configurationGroup.AppendChild($projectConfiguration)
    }

    $conditionNodes = @($document.SelectNodes('//*[@Condition]') | Where-Object {
        $_.Attributes['Condition'].Value -match "'\$\(Configuration\)\|\$\(Platform\)'=='(Debug|Release)\|Win32'"
    } | Sort-Object { Get-NodeDepth $_ } -Descending)

    foreach ($conditionNode in $conditionNodes) {
        $clone = $conditionNode.CloneNode($true)
        $oldCondition = $clone.Attributes['Condition'].Value
        $clone.SetAttribute('Condition', $oldCondition.Replace('|Win32', '|x64'))
        [void]$conditionNode.ParentNode.InsertAfter($clone, $conditionNode)
    }

    foreach ($nodeName in @('OutDir', 'IntDir')) {
        foreach ($node in @($document.SelectNodes("//m:$nodeName", $namespaceManager))) {
            if (Test-X64Scope $node) {
                $node.InnerText = Add-X64ToOutputPath $node.InnerText '$(SolutionDir)_Build'
            }
        }
    }

    foreach ($nodeName in @('OutputFile', 'ProgramDatabaseFile')) {
        foreach ($node in @($document.SelectNodes("//m:$nodeName", $namespaceManager))) {
            if (Test-X64Scope $node) {
                $node.InnerText = Add-X64ToOutputPath $node.InnerText '$(SolutionDir)_Bin'
            }
        }
    }

    foreach ($node in @($document.SelectNodes('//m:TargetMachine', $namespaceManager))) {
        if (Test-X64Scope $node) {
            $node.InnerText = 'MachineX64'
        }
    }

    foreach ($node in @($document.SelectNodes('//m:AdditionalDependencies', $namespaceManager))) {
        if (-not (Test-X64Scope $node)) {
            continue
        }

        if ($projectName -eq 'BugTrap') {
            $node.InnerText = $node.InnerText.Replace('../=ZLIB/zlibSTAT.lib', '../=ZLIB/x64/zlibSTAT.lib')
            continue
        }

        if ($projectName -like 'Server*') {
            $dependencies = $node.InnerText
            $dependencies = $dependencies.Replace('..\=DXLib\dsound.lib', 'dsound.lib')
            $dependencies = $dependencies.Replace('..\=DXLib\dinput8.lib', 'dinput8.lib')
            $dependencies = $dependencies.Replace('..\=DXLib\d3d9.lib', 'd3d9.lib')
            $dependencies = $dependencies.Replace('..\=DXLib\dxguid.lib', 'dxguid.lib')
            foreach ($legacyDxLibrary in @('dxerr9.lib', 'd3dx9.lib', 'd3dx9d.lib', 'd3dxof.lib')) {
                $dependencies = $dependencies.Replace("..\=DXLib\$legacyDxLibrary", "..\=DXLib\x64\$legacyDxLibrary")
            }
            foreach ($thirdPartyLibrary in @('ggsrvlib.lib', 'lzo2.lib', 'vorbisfile_static.lib', 'ogg_static.lib')) {
                $dependencies = $dependencies.Replace("..\=Library\$thirdPartyLibrary", "..\=Library\x64\$thirdPartyLibrary")
            }
            $dependencies = $dependencies.Replace('..\=TbbLib\lib\tbb.lib', '..\=TbbLib\lib\x64\tbb.lib')
            $dependencies = $dependencies.Replace('..\=TbbLib\lib\tbb_debug.lib', '..\=TbbLib\lib\x64\tbb_debug.lib')
            $dependencies = $dependencies.Replace('..\=Lua\lua50.lib', '..\=Lua\x64\lua50.lib')
            $node.InnerText = $dependencies
        }
    }

    $writerSettings = New-Object Xml.XmlWriterSettings
    $writerSettings.Encoding = New-Object Text.UTF8Encoding($false)
    $writerSettings.Indent = $false
    $writer = [Xml.XmlWriter]::Create($projectPath, $writerSettings)
    try {
        $document.Save($writer)
    }
    finally {
        $writer.Dispose()
    }

    Write-Host "Added Debug|x64 and Release|x64 to $projectName"
}

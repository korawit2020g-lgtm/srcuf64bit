$ErrorActionPreference = 'Stop'
$sourcePath = 'F:\srcuf64bit\Tools\FixBugTrapX64Pass1.ps1'
if ([IO.Path]::GetFullPath($PSCommandPath) -ine 'F:\srcuf64bit\Tools\RunBugTrapSymEnginePatch.ps1') {
    throw 'Run only the reviewed F rebuild copy of this compatibility script.'
}
$source = [System.IO.File]::ReadAllText($sourcePath)
$startMarker = "`$path = 'F:\srcuf64bit\BugTrap\SymEngine.cpp'"
$start = $source.IndexOf($startMarker, [System.StringComparison]::Ordinal)
if ($start -lt 0) { throw 'SymEngine patch section was not found' }
$prefix = @'
$ErrorActionPreference = 'Stop'
$encoding = [System.Text.Encoding]::GetEncoding(28591)
$allowedBugTrapRoot = 'F:\srcuf64bit\BugTrap'
function Assert-BugTrapPath([string]$path) {
    $full = [IO.Path]::GetFullPath($path)
    if (-not $full.StartsWith($allowedBugTrapRoot + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Outside fixed F BugTrap scope.' }
    $cursor = $full
    while ($cursor) {
        if ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Reparse point prohibited.' }
        $cursor = [IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
}
function Read-Legacy([string]$path) { Assert-BugTrapPath $path; [System.IO.File]::ReadAllText($path, $encoding) }
function Write-Legacy([string]$path, [string]$oldText, [string]$newText) {
    Assert-BugTrapPath $path
    if ($oldText -eq $newText) { throw "No changes made to $path" }
    if ([IO.File]::ReadAllText($path, $encoding) -cne $oldText) { throw 'File changed since compatibility preflight.' }
    [System.IO.File]::WriteAllText($path, $newText, $encoding)
    Write-Host "Patched $path"
}
'@
$body = $source.Substring($start).Replace('stdafx.h', 'StdAfx.h')
Invoke-Expression ($prefix + "`r`n" + $body)

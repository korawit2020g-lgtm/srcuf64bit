$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($root).TrimEnd('\') -ne 'F:\srcuf64bit') { throw 'Reconstruction F tree only' }
$encoding = [System.Text.Encoding]::GetEncoding(28591)
$files = @(
    "$root\ServerSession\ServerSession.h",
    "$root\ServerSession\ServerSession.cpp",
    "$root\ServerLogin\ServerLogin.h",
    "$root\ServerLogin\ServerLogin.cpp",
    "$root\ServerField\ServerField.h",
    "$root\ServerField\ServerField.cpp",
    "$root\ServerAgent\ServerAgent.h",
    "$root\ServerAgent\ServerAgent.cpp"
)
foreach ($path in $files) {
    $text = $encoding.GetString([System.IO.File]::ReadAllBytes($path))
    $count = [regex]::Matches($text, 'BOOL CALLBACK MainDlgProc').Count
    if ($count -ne 1) { throw "Expected one MainDlgProc declaration/definition in $path" }
    $updated = $text.Replace('BOOL CALLBACK MainDlgProc', 'INT_PTR CALLBACK MainDlgProc')
    [System.IO.File]::WriteAllBytes($path, $encoding.GetBytes($updated))
    Write-Host "Patched $path"
}

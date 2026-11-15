$ErrorActionPreference = 'Stop'
$path = 'F:\srcuf64bit\Lib_ClientUI\Interface\BasicTextBox.h'
if ([IO.Path]::GetFullPath($PSCommandPath) -ine 'F:\srcuf64bit\Tools\FixLibClientUIX64Pass1.ps1' -or
    [IO.Path]::GetFullPath($path) -ine 'F:\srcuf64bit\Lib_ClientUI\Interface\BasicTextBox.h') {
    throw 'Run only the reviewed fixed F UI compatibility script.'
}
$cursor = $path
while ($cursor) {
    if ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Reparse point prohibited.' }
    $cursor = [IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
}
$encoding = [System.Text.Encoding]::GetEncoding(28591)
$text = [System.IO.File]::ReadAllText($path, $encoding)
$originalText = $text
$pairs = @(
    @('void SetTextData ( int nIndex, DWORD dwData );', 'void SetTextData ( int nIndex, DWORD_PTR dwData );'),
    @('DWORD GetTextData ( int nIndex );', 'DWORD_PTR GetTextData ( int nIndex );')
)
foreach ($pair in $pairs) {
    if ([regex]::Matches($text, [regex]::Escape($pair[0])).Count -ne 1) {
        throw "Expected one declaration: $($pair[0])"
    }
    $text = $text.Replace($pair[0], $pair[1])
}
if ([IO.File]::ReadAllText($path, $encoding) -cne $originalText) { throw 'File changed since preflight.' }
[System.IO.File]::WriteAllText($path, $text, $encoding)
Write-Host "Patched $path"

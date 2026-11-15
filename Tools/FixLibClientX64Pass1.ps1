$ErrorActionPreference = 'Stop'
$path = 'D:\srcuf64bit\Lib_Client\G-Logic\GLLevelEtcFunction.cpp'
$encoding = [System.Text.Encoding]::GetEncoding(28591)
$text = [System.IO.File]::ReadAllText($path, $encoding)
$old = 'SFile << m_vecLandEffect.size();'
$new = 'SFile << static_cast<int>(m_vecLandEffect.size());'
if ([regex]::Matches($text, [regex]::Escape($old)).Count -ne 1) {
    throw 'Expected one land-effect vector size serialization'
}
$text = $text.Replace($old, $new)
[System.IO.File]::WriteAllText($path, $text, $encoding)
Write-Host "Patched $path"

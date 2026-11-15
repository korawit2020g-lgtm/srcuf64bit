$ErrorActionPreference = 'Stop'

$path = Join-Path (Split-Path -Parent $PSScriptRoot) 'Lib_Client\G-Logic\GLCrow.cpp'
$encoding = [System.Text.Encoding]::GetEncoding(28591)
$text = [System.IO.File]::ReadAllText($path, $encoding)
$old = 'inline HRESULT GLCrow::MoveTo ( const D3DXVECTOR3 &vTarPos )'
$new = 'HRESULT GLCrow::MoveTo ( const D3DXVECTOR3 &vTarPos )'

if ($text.Contains($old)) {
    $text = $text.Replace($old, $new)
    [System.IO.File]::WriteAllText($path, $text, $encoding)
}
elseif (-not ([regex]::IsMatch($text, '(?m)^HRESULT GLCrow::MoveTo'))) {
    throw 'GLCrow::MoveTo definition was not found.'
}

Write-Host 'GLCrow::MoveTo now has an emitted out-of-line definition.'

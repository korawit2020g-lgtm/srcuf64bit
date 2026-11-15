$ErrorActionPreference='Stop'
$path='F:\srcuf64bit\Lib_Client\G-Logic\GLCrow.cpp'
$encoding=[Text.Encoding]::GetEncoding(28591)
$text=$encoding.GetString([IO.File]::ReadAllBytes($path))
$old='inline HRESULT GLCrow::MoveTo ( const D3DXVECTOR3 &vTarPos )'
$new='HRESULT GLCrow::MoveTo ( const D3DXVECTOR3 &vTarPos )'
if([regex]::Matches($text,[regex]::Escape($old)).Count -ne 1){throw 'Expected one obsolete inline'}
[IO.File]::WriteAllBytes($path,$encoding.GetBytes($text.Replace($old,$new)))
Write-Output 'Restored historical GLCrow out-of-line symbol fix on F only.'

$ErrorActionPreference='Stop'
$target='D:\srcuf\Lib_Engine\Meshs\DxSkinPieceContainer.cpp'
$encoding=[Text.Encoding]::GetEncoding(28591)
$before=[IO.File]::ReadAllBytes($target)
$text=$encoding.GetString($before)
$old='SkinPieceBaseVisibility::Hidden(m_dwFlag)'
$new='SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName)'
if(([regex]::Matches($text,[regex]::Escape($old))).Count -ne 3 -or $text.Contains($new)){throw 'Expected exactly three newly-added unscoped calls'}
$after=$text.Replace($old,$new)
if($after.Replace($new,$old) -cne $text){throw 'Unexpected source difference'}
[IO.File]::WriteAllBytes($target,$encoding.GetBytes($after))
Write-Output 'PASS scoped all 3 calls to exact aura filename; no other source changes'

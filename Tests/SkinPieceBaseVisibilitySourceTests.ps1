$ErrorActionPreference='Stop'
$text=[IO.File]::ReadAllText('D:\srcuf\Lib_Engine\Meshs\DxSkinPieceContainer.cpp',[Text.Encoding]::GetEncoding(28591))
if(([regex]::Matches($text,[regex]::Escape('if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) bOriginDraw = FALSE;'))).Count -ne 2){throw 'Both game/editor base guards required'}
$start=$text.IndexOf('HRESULT DxSkinPiece::Render (',[StringComparison]::Ordinal)
$end=$text.IndexOf('HRESULT DxSkinPiece::RenderTEST',[StringComparison]::Ordinal)
if($start -lt 0 -or $end -le $start){throw 'Render boundaries not found'}
$render=$text.Substring($start,$end-$start)
if($render.Contains('Hidden(m_dwFlag, m_szFileName) ) return') -or -not $render.Contains('pEFFECT->RenderEff( pd3dDevice, NULL, 1.f );') -or -not $render.Contains('pEFFECT->SetSkeleton( pSkeleton );')){throw 'Must preserve linked effect/skeleton render path'}
if(-not $text.Contains('if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) return S_OK;')){throw 'Direct base mesh path not guarded'}
Write-Output 'PASS source: only base render disabled; linked effects/skeleton still render; direct draw also guarded'

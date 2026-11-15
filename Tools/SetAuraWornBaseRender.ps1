param([string]$PackageRoot='D:\srcuf\_Package\Aura53HiddenBaseV3-20261013')
$ErrorActionPreference='Stop'
$target='D:\srcuf\Lib_Engine\Meshs\DxCharPart.cpp'
$backup=Join-Path $PackageRoot 'Before\Source\Lib_Engine\Meshs\DxCharPart.cpp'
if(Test-Path -LiteralPath $backup){throw 'Source backup exists'}
$encoding=[Text.Encoding]::GetEncoding(28591)
$bytes=[IO.File]::ReadAllBytes($target)
$original=$encoding.GetString($bytes)
$text=$original
$nl=[string][char]13+[char]10
$tab=[string][char]9
function ExactReplace([string]$value,[string]$old,[string]$new){
    if(([regex]::Matches($value,[regex]::Escape($old))).Count -ne 1){throw 'Source signature must match exactly once'}
    return $value.Replace($old,$new)
}
if($text.Contains('SkinPieceBaseVisibility')){throw 'Source already changed'}
$text=ExactReplace $text '#include "DxCharPart.h"' ('#include "DxCharPart.h"'+$nl+'#include "SkinPieceBaseVisibility.h"')
$draw='inline HRESULT DxCharPart::DrawMeshContainer ( LPDIRECT3DDEVICEQ pd3dDevice, BOOL bOriginDraw, BOOL bAlpha, BOOL bShadow, BOOL bAlphaTex, float fHeight )'+$nl+'{'
$text=ExactReplace $text $draw ($draw+$nl+$tab+'// Worn ABL parts bypass DxSkinPiece::Render; hide only their base.'+$nl+$tab+'if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) return S_OK;')
$origin=$tab+'if ( m_dwFlags & EMECF_ORGINNON )'+$tab+'bOriginDraw = FALSE;'
$text=ExactReplace $text $origin ($origin+$nl+$tab+'if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) bOriginDraw = FALSE;')
$shadow='HRESULT DxCharPart::RenderShadow ( LPDIRECT3DDEVICEQ pd3dDevice, DxSkeleton* pSkeleton, float fHeight )'+$nl+'{'
$text=ExactReplace $text $shadow ($shadow+$nl+$tab+'if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) return S_OK;')
$legacyBefore=($original.ToCharArray() | Where-Object {[int]$_ -gt 127}) -join ''
$legacyAfter=($text.ToCharArray() | Where-Object {[int]$_ -gt 127}) -join ''
if($legacyBefore -cne $legacyAfter -or $text.Replace($nl,'').Contains([string][char]10)){throw 'Legacy encoding/newlines changed'}
New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
[IO.File]::WriteAllBytes($backup,$bytes)
if((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $backup).Hash){throw 'Source changed during inspection'}
[IO.File]::WriteAllBytes($target,$encoding.GetBytes($text))
Write-Output 'PASS backed up and guarded worn base draw + normal render + shadow; legacy bytes preserved'

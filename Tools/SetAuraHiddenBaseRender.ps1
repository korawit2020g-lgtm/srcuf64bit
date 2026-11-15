param([string]$PackageRoot='D:\srcuf\_Package\Aura53HiddenBaseV2-20261013')
$ErrorActionPreference='Stop'
$target='D:\srcuf\Lib_Engine\Meshs\DxSkinPieceContainer.cpp'
$backup=Join-Path $PackageRoot 'Before\Source\Lib_Engine\Meshs\DxSkinPieceContainer.cpp'
if(Test-Path -LiteralPath $backup){throw 'Source backup exists'}
$encoding=[Text.Encoding]::GetEncoding(28591)
$bytes=[IO.File]::ReadAllBytes($target)
$text=$encoding.GetString($bytes)
$nl=[string][char]13+[char]10
$tab=[string][char]9
$include='#include "DxSkinPieceContainer.h"'
if($text.IndexOf($include,[StringComparison]::Ordinal) -lt 0 -or $text.Contains('SkinPieceBaseVisibility')){throw 'Source differs from expected'}
$text=$text.Replace($include,$include+$nl+'#include "SkinPieceBaseVisibility.h"')
$signature='HRESULT DxSkinPiece::DrawMeshContainer ( LPDIRECT3DDEVICEQ pd3dDevice, BOOL bOriginDraw, BOOL bAlpha, BOOL bShadow, BOOL bAlphaTex )'+$nl+'{'
if($text.IndexOf($signature,[StringComparison]::Ordinal) -lt 0){throw 'Draw signature not found'}
$text=$text.Replace($signature,$signature+$nl+$tab+'// Hidden anchor meshes must not write color/depth/shadows.'+$nl+$tab+'if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) return S_OK;')
$needle=$tab+'if ( m_dwFlags & EMECF_ORGINNON )'+$tab+'bOriginDraw = FALSE;'
if(([regex]::Matches($text,[regex]::Escape($needle))).Count -ne 2){throw 'Expected exactly editor/game origin-draw guards'}
$text=$text.Replace($needle,$needle+$nl+$tab+'if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) bOriginDraw = FALSE;')
$original=$encoding.GetString($bytes)
$legacyBefore=($original.ToCharArray() | Where-Object {[int]$_ -gt 127}) -join ''
$legacyAfter=($text.ToCharArray() | Where-Object {[int]$_ -gt 127}) -join ''
if($legacyBefore -cne $legacyAfter){throw 'Legacy non-ASCII text changed'}
if($text.Replace($nl,'').Contains([string][char]10)){throw 'Unexpected newline change'}
New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
[IO.File]::WriteAllBytes($backup,$bytes)
if((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $backup).Hash){throw 'Source changed/backup mismatch'}
[IO.File]::WriteAllBytes($target,$encoding.GetBytes($text))
Write-Output 'PASS backed up source; hide only base mesh in game/editor and direct draw paths; legacy bytes preserved'

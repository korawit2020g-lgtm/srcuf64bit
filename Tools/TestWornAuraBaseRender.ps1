param([string]$PackageRoot='D:\srcuf\_Package\Aura53HiddenBaseV3-20261013')
$ErrorActionPreference='Stop'
$qa=Join-Path $PackageRoot 'QA'
New-Item -ItemType Directory -Path $qa -Force | Out-Null
$text=[IO.File]::ReadAllText('D:\srcuf\Lib_Engine\Meshs\DxCharPart.cpp',[Text.Encoding]::GetEncoding(28591))
foreach($entry in @(
    @('inline HRESULT DxCharPart::DrawMeshContainer','HRESULT DxCharPart::Render (','WornAuraDraw.inl'),
    @('HRESULT DxCharPart::RenderShadow','void DxCharPart::RenderGlow','WornAuraShadow.inl'),
    @('void DxCharPart::RenderEff(','HRESULT DxCharPart::RenderGhosting','WornAuraEff.inl')
)){
    $start=$text.IndexOf($entry[0],[StringComparison]::Ordinal)
    $end=$text.IndexOf($entry[1],$start+1,[StringComparison]::Ordinal)
    if($start -lt 0 -or $end -le $start){throw 'Production function boundaries not found'}
    # Mechanical extraction into test fixtures; never modify source here.
    [IO.File]::WriteAllText((Join-Path $qa $entry[2]),$text.Substring($start,$end-$start),[Text.Encoding]::GetEncoding(28591))
}
if(-not $text.Contains('m_dwFlag = pSkinPiece->m_dwFlag;') -or -not $text.Contains('StringCchCopy ( m_szFileName, FILE_LENGTH, pSkinPiece->m_szFileName );')){throw 'Worn piece identity/flags must propagate'}
$start=$text.IndexOf('HRESULT DxCharPart::Render (',[StringComparison]::Ordinal)
$end=$text.IndexOf('HRESULT DxCharPart::RenderShadow',[StringComparison]::Ordinal)
$render=$text.Substring($start,$end-$start)
if(-not $render.Contains('if ( SkinPieceBaseVisibility::Hidden(m_dwFlag, m_szFileName) ) bOriginDraw = FALSE;') -or $render.Contains('Hidden(m_dwFlag, m_szFileName) ) return') -or -not $render.Contains('CalculateVertexInfluences')){throw 'Must preserve trace/effect path while skipping base draw'}
$taskVc='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7'
$env:PATH='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\IDE;'+$taskVc+'\bin;'+$env:PATH
$env:INCLUDE=$taskVc+'\include;'+$taskVc+'\PlatformSDK\Include'
$env:LIB=$taskVc+'\lib;'+$taskVc+'\PlatformSDK\Lib'
& ($taskVc+'\bin\cl.exe') /nologo /EHsc ('/I'+$qa) 'D:\srcuf\Tests\WornAuraBaseRenderTests.cpp' ('/Fe'+(Join-Path $qa 'WornAuraBaseRenderTests.exe')) ('/Fo'+(Join-Path $qa 'WornAuraBaseRenderTests.obj'))
if($LASTEXITCODE -ne 0){throw 'Production worn render test compilation failed'}
& (Join-Path $qa 'WornAuraBaseRenderTests.exe')
if($LASTEXITCODE -ne 0){throw 'Production worn render tests failed'}
Write-Output 'PASS source identity/flags propagation + base guard + trace preservation'

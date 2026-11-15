param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientRenderOptimize-20261017')
$ErrorActionPreference='Stop'
$qa=Join-Path $PackageRoot 'QA'
$utf8=[Text.UTF8Encoding]::new($false)
foreach($variant in @('Before','After')){
    $root=if($variant -eq 'Before'){Join-Path $PackageRoot 'Before\srcuf64bit'}else{'D:\srcuf64bit'}
    $header=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes((Join-Path $root 'Lib_Engine\DxCommon\DxDynamicVB.h')))
    [IO.File]::WriteAllText((Join-Path $qa ($variant+'DynamicVB.h')),$header,$utf8)
    $source=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes((Join-Path $root 'Lib_Engine\DxCommon\DxDynamicVB.cpp')))
    $methods=[Collections.Generic.List[string]]::new()
    $methods.Add('LPDIRECT3DDEVICEQ OPTMBase::m_pd3dDevice = NULL;')
    $patterns=@('OPTMBase::OPTMBase\(void\)','OPTMBase::~OPTMBase\(void\)','inline void OPTMBase::UserMatrix\([^\r\n]*','inline void OPTMBase::UserRenderState\([^\r\n]*','inline void OPTMBase::UserTextureStageState\([^\r\n]*')
    if($variant -eq 'After'){$patterns+='static void PrepareEmptyEffectQueue\([^\r\n]*'}
    foreach($queue in @('OPTMSingleSequence','OPTMSingleGround','OPTMSingleBlurSys','OPTMSingleParticle','OPTMCharParticle')){
        $patterns+=[regex]::Escape($queue+'::'+$queue+'(void)')
        $patterns+=[regex]::Escape($queue+'::~'+$queue+'(void)')
        foreach($method in @('OnResetDevice','OnLostDevice','Render','InsertData')){$patterns+='void '+$queue+'::'+$method+'\([^\r\n]*'}
    }
    foreach($pattern in $patterns){
        $method=[regex]::Match($source,'(?ms)^'+$pattern+'[ \t]*(?::[^\{]*)?\s*\r?\n\{.*?^\}')
        if(-not $method.Success){throw ('Production method not found: '+$pattern)}
        $methods.Add($method.Value)
    }
    [IO.File]::WriteAllText((Join-Path $qa ($variant+'EffectMethods.inl')),($methods -join "`r`n"),$utf8)
}
& cmd /d /c "D:\srcuf\Tools\TestEffectRenderPath.cmd `"$qa`""
if($LASTEXITCODE -ne 0){throw 'Effect-path regression failed'}

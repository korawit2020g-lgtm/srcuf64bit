param([string]$PackageRoot='D:\srcuf\_Package\RefreshBrandMTF-20261013')
$ErrorActionPreference='Stop'
$qa=Join-Path $PackageRoot 'QA'
New-Item -ItemType Directory -Path $qa -Force | Out-Null
$source=[IO.File]::ReadAllText('D:\srcuf\Lib_Engine\DxCommon\MemoryTexture.cpp',[Text.Encoding]::GetEncoding(28591))
$constructor=$source.IndexOf('CMemoryTexture::CMemoryTexture()',[StringComparison]::Ordinal)
$constructorEnd=$source.IndexOf('bool CMemoryTexture::LoadFileDec',$constructor,[StringComparison]::Ordinal)
$decrypt=$source.IndexOf('bool CMemoryTexture::DecryptTexture(' ,[StringComparison]::Ordinal)
$decryptEnd=$source.IndexOf('bool CMemoryTexture::EncryptTexture(',$decrypt,[StringComparison]::Ordinal)
if($constructor -lt 0 -or $constructorEnd -le $constructor -or $decrypt -lt 0 -or $decryptEnd -le $decrypt){throw 'Native production function boundaries missing'}
$fixture=$source.Substring($constructor,$constructorEnd-$constructor)+$source.Substring($decrypt,$decryptEnd-$decrypt)
[IO.File]::WriteAllText((Join-Path $qa 'NativeMtfDecrypt.inl'),$fixture,[Text.Encoding]::GetEncoding(28591))
$taskVc='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Vc7'
$env:PATH='C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\IDE;'+$taskVc+'\bin;'+$env:PATH
$env:INCLUDE=$taskVc+'\include;'+$taskVc+'\PlatformSDK\Include'
$env:LIB=$taskVc+'\lib;'+$taskVc+'\PlatformSDK\Lib'
& ($taskVc+'\bin\cl.exe') /nologo /EHsc '/ID:\srcuf\=DXInclude' ('/I'+$qa) 'D:\srcuf\Tools\ValidateNativeMtf.cpp' ('/Fe'+(Join-Path $qa 'ValidateNativeMtf.exe')) ('/Fo'+(Join-Path $qa 'ValidateNativeMtf.obj'))
if($LASTEXITCODE -ne 0){throw 'Native MTF validator compile failed'}
$report=Get-Content -LiteralPath (Join-Path $PackageRoot 'report.json') -Raw | ConvertFrom-Json
$taskArgs=@('F:\Ran Refresh\RAN REFRESH\d3dx9_31.dll')
foreach($row in $report.Files){$taskArgs += $row.Stage;$taskArgs += $row.SourcePNG}
& (Join-Path $qa 'ValidateNativeMtf.exe') @taskArgs
if($LASTEXITCODE -ne 0){throw 'Native MTF / D3DX validation failed'}
Write-Output 'PASS all 13 MTFs: actual production decrypt code, exact PNG payloads/alpha, game D3DX image parser'
[pscustomobject]@{Status='passed';Files=$report.Files.Count;ProductionDecrypt=$true;ExactPNGBytes=$true;GameD3DX='d3dx9_31.dll';VisualGameTested=$false} |
    ConvertTo-Json | Set-Content -LiteralPath (Join-Path $qa 'validation.json') -Encoding utf8

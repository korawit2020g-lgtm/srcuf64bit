param([switch]$Plain)
$ErrorActionPreference='Stop'
$pkg='D:\srcuf\_Package\SkylineR34Colors-20261016'
$textureRoot='F:\Ran Refresh\Refresh Ran 150\Textures\update'
$original=Join-Path $textureRoot 'R34_TOP_SECRET.dds'
$originalHash=(Get-FileHash -LiteralPath $original).Hash
$variants=@(
    [pscustomobject]@{Name='R34_TOP_SECRET_BAYSIDE_BLUE';Color='Bayside Blue inspired';Generated='C:\Users\admin\.codex\generated_images\01a11fcc-e819-7dc3-a280-960d069f635e\exec-65d1cae3-1a33-4600-ae1a-018e807f6f1b.png'},
    [pscustomobject]@{Name='R34_TOP_SECRET_MIDNIGHT_PURPLE';Color='Midnight Purple III inspired';Generated='C:\Users\admin\.codex\generated_images\01a11fcc-e819-7dc3-a280-960d069f635e\exec-e58e3995-62fb-4874-86f1-7b907ad36811.png'}
)
if($Plain){
    $pkg='D:\srcuf\_Package\SkylineR34PlainColors-20261016'
    $variants=@(
        [pscustomobject]@{Name='R34_BAYSIDE_BLUE_PLAIN';Color='Bayside Blue, no livery';Generated='C:\Users\admin\.codex\generated_images\01a11fcc-e819-7dc3-a280-960d069f635e\exec-ce11a59c-92bc-443e-ad4d-bbc46febddea.png'},
        [pscustomobject]@{Name='R34_SILVER_LUNAR_PLAIN';Color='Silver Lunar, no livery';Generated='C:\Users\admin\.codex\generated_images\01a11fcc-e819-7dc3-a280-960d069f635e\exec-3755aa5a-27f7-4250-8218-0fc6e59443cf.png'}
    )
}
if(Test-Path -LiteralPath $pkg){throw 'Package already exists'}
foreach($variant in $variants){if(Test-Path -LiteralPath (Join-Path $textureRoot ($variant.Name+'.dds'))){throw 'Color variant already exists'}}
New-Item -ItemType Directory -Path ($pkg+'\Ready'),($pkg+'\Generated') | Out-Null
Add-Type -AssemblyName System.Drawing
foreach($variant in $variants){
    Copy-Item -LiteralPath $variant.Generated -Destination ($pkg+'\Generated\'+$variant.Name+'.png')
    $inputImage=[Drawing.Image]::FromFile($variant.Generated)
    $bitmap=New-Object Drawing.Bitmap 1024,1024,([Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $graphics=[Drawing.Graphics]::FromImage($bitmap)
    $attributes=New-Object Drawing.Imaging.ImageAttributes
    try{
        if($inputImage.Width -ne $inputImage.Height){throw 'UV atlas must be square'}
        $graphics.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $graphics.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        $attributes.SetWrapMode([Drawing.Drawing2D.WrapMode]::TileFlipXY)
        $graphics.DrawImage($inputImage,(New-Object Drawing.Rectangle 0,0,1024,1024),0,0,$inputImage.Width,$inputImage.Height,[Drawing.GraphicsUnit]::Pixel,$attributes)
        $bitmap.Save($pkg+'\Ready\'+$variant.Name+'.png',[Drawing.Imaging.ImageFormat]::Png)
    }finally{$attributes.Dispose();$graphics.Dispose();$bitmap.Dispose();$inputImage.Dispose()}
}
# Encode existing generated pixels as legacy DDS; no creative edits here.
@'
from pathlib import Path
from PIL import Image
import struct, sys
root=Path(sys.argv[1])
for source in sorted(root.glob('*.png')):
    with Image.open(source) as image:
        rgba=image.convert('RGBA')
        assert rgba.size==(1024,1024) and rgba.getextrema()[3]==(255,255)
        target=source.with_suffix('.dds')
        rgba.save(target,format='DDS')
        with Image.open(target) as check:
            assert check.convert('RGBA').tobytes()==rgba.tobytes()
        data=target.read_bytes()
        assert data[:4]==b'DDS ' and struct.unpack_from('<I',data,88)[0]==32
        print('PASS PNG/DDS exact pixel roundtrip',target.name)
'@ | & 'C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe' - ($pkg+'\Ready')
if($LASTEXITCODE -ne 0){throw 'DDS encoding failed'}
$dds=@($variants | ForEach-Object {$pkg+'\Ready\'+$_.Name+'.dds'})
& 'D:\srcuf\_Decoded\RanCustomValidation-20261012\ValidateTextureFiles.exe' 'F:\Ran Refresh\Refresh Ran 150\d3dx9_35.dll' @dds
if($LASTEXITCODE -ne 0){throw 'Target DirectX validation failed'}
$rows=@()
foreach($variant in $variants){
    $source=$pkg+'\Ready\'+$variant.Name+'.dds'
    $target=Join-Path $textureRoot ($variant.Name+'.dds')
    [IO.File]::Copy($source,$target,$false)
    $hash=(Get-FileHash -LiteralPath $source).Hash
    if((Get-FileHash -LiteralPath $target).Hash -ne $hash){throw 'Installed color hash mismatch'}
    $rows += [pscustomobject]@{Color=$variant.Color;DDS=$target;PNG=$pkg+'\Ready\'+$variant.Name+'.png';SHA256=$hash;Dimensions='1024x1024';Format='DDS RGBA32'}
}
if((Get-FileHash -LiteralPath $original).Hash -ne $originalHash){throw 'Original gold texture changed externally'}
[pscustomobject]@{Status='installed-verified';Generator='built-in image_gen';GoldTextureUnchanged=$true;MaterialAndModelChanged=$false;RuntimeRendered=$false;Files=$rows} |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath ($pkg+'\report.json') -Encoding utf8
$rows | Format-List Color,DDS,PNG

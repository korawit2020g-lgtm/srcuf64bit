$ErrorActionPreference='Stop'
$pkg='D:\srcuf\_Package\SkylineR34TopSecretClean-20261016'
$generated='C:\Users\admin\.codex\generated_images\01a11fcc-e819-7dc3-a280-960d069f635e\exec-9c5460cd-ab3f-4eaf-931b-ad31ca0c0c10.png'
$target='F:\Ran Refresh\Refresh Ran 150\Textures\update\R34_TOP_SECRET.dds'
$beforeHash='963AAFD9A5716421292E3A435EA988DA0764A24EA8DC4F37F3B2D67B8DA8DC76'
if((Get-FileHash -LiteralPath $target).Hash -ne $beforeHash -or
   (Get-FileHash -LiteralPath ($pkg+'\Before\R34_TOP_SECRET.dds')).Hash -ne $beforeHash){throw 'Live texture or backup changed'}
Copy-Item -LiteralPath $generated -Destination ($pkg+'\Ready\imagegen-original.png')
# Normalize the generated atlas to the original power-of-two DDS dimensions.
Add-Type -AssemblyName System.Drawing
$inputImage=[Drawing.Image]::FromFile($generated)
$bitmap=New-Object Drawing.Bitmap 1024,1024,([Drawing.Imaging.PixelFormat]::Format24bppRgb)
$graphics=[Drawing.Graphics]::FromImage($bitmap)
$imageAttributes=New-Object Drawing.Imaging.ImageAttributes
try {
    if($inputImage.Width -ne $inputImage.Height){throw 'Generated UV atlas must be square'}
    $graphics.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $graphics.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $imageAttributes.SetWrapMode([Drawing.Drawing2D.WrapMode]::TileFlipXY)
    $graphics.DrawImage($inputImage,(New-Object Drawing.Rectangle 0,0,1024,1024),0,0,$inputImage.Width,$inputImage.Height,[Drawing.GraphicsUnit]::Pixel,$imageAttributes)
    $bitmap.Save($pkg+'\Ready\R34_TOP_SECRET.png',[Drawing.Imaging.ImageFormat]::Png)
} finally {$imageAttributes.Dispose();$graphics.Dispose();$bitmap.Dispose();$inputImage.Dispose()}
$python='C:\Users\admin\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
# DDS encoding only: the visual cleanup was performed by image_gen.
@'
from pathlib import Path
from PIL import Image
import struct
p=Path(r'D:\srcuf\_Package\SkylineR34TopSecretClean-20261016\Ready')
with Image.open(p/'R34_TOP_SECRET.png') as image:
    rgba=image.convert('RGBA')
    assert rgba.size==(1024,1024) and rgba.getextrema()[3]==(255,255)
    rgba.save(p/'R34_TOP_SECRET.dds',format='DDS')
    with Image.open(p/'R34_TOP_SECRET.dds') as check:
        assert check.size==rgba.size and check.convert('RGBA').tobytes()==rgba.tobytes()
data=(p/'R34_TOP_SECRET.dds').read_bytes()
assert data[:4]==b'DDS ' and struct.unpack_from('<I',data,88)[0]==32
assert len(data)==4194432
print('PASS DDS format, dimensions, opaque alpha and exact PNG/DDS pixel roundtrip')
'@ | & $python -
if($LASTEXITCODE -ne 0){throw 'DDS format conversion failed'}
& 'D:\srcuf\_Decoded\RanCustomValidation-20261012\ValidateTextureFiles.exe' 'F:\Ran Refresh\Refresh Ran 150\d3dx9_35.dll' ($pkg+'\Ready\R34_TOP_SECRET.dds')
if($LASTEXITCODE -ne 0){throw 'Target DirectX texture validation failed'}
if((Get-FileHash -LiteralPath $target).Hash -ne $beforeHash){throw 'Target changed during preparation'}
Copy-Item -LiteralPath ($pkg+'\Ready\R34_TOP_SECRET.dds') -Destination $target
$afterHash=(Get-FileHash -LiteralPath ($pkg+'\Ready\R34_TOP_SECRET.dds')).Hash
if((Get-FileHash -LiteralPath $target).Hash -ne $afterHash){throw 'Deployment hash mismatch'}
[pscustomobject]@{Target=$target;BeforeSHA256=$beforeHash;AfterSHA256=$afterHash;Backup=$pkg+'\Before\R34_TOP_SECRET.dds';Dimensions='1024x1024';Format='DDS RGBA32';GeneratedWith='built-in image_gen';VisualRuntimeTested=$false} |
    ConvertTo-Json | Set-Content -LiteralPath ($pkg+'\deployment.json') -Encoding utf8
Write-Output ('INSTALLED AND VERIFIED: '+$target)

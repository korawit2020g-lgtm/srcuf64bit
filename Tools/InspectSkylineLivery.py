"""Read-only texture/material inspection; produce a diagnostic contact sheet."""
import json
import struct
from pathlib import Path
from PIL import Image, ImageDraw
from InspectAuraPiece import inspect
from InspectItemAssetLinks import table

root=Path(r'F:\Ran Refresh\Refresh Ran 150')
piece=root/'Data/Skinobject/ajl_car_1999_nissan_skyline_r34_r3_body.vps'
raw=piece.read_bytes()
print(json.dumps(inspect(raw),indent=2))
plain=raw[:136]+raw[136:].translate(table('ARRAY_PIECE_VAR1'))
pos=140
def string():
    global pos
    size=struct.unpack_from('<I',plain,pos)[0]
    pos+=4
    value=plain[pos:pos+size].rstrip(b'\0').decode('ascii')
    pos+=size
    return value
for _ in range(3):
    string()
count=struct.unpack_from('<I',plain,pos)[0]
pos+=4
for index in range(count):
    version,size=struct.unpack_from('<II',plain,pos)
    pos+=8
    payload=plain[pos:pos+size]
    print('MATERIAL',index,'version',hex(version),'payload',payload)
    pos+=size
paths=sorted((root/'Textures/update').glob('*1999_nissan*.dds'))
paths += sorted((root/'Textures').rglob('R34_TOP_SECRET.*'))
print('TEXTURES',*[str(p) for p in paths],sep='\n')
tiles=[]
for path in paths:
    try:
        with Image.open(path) as source:
            rgba=source.convert('RGBA')
            rgba.thumbnail((300,300))
            tile=Image.new('RGB',(330,350),(90,90,90))
            tile.paste(rgba,((330-rgba.width)//2,25+(300-rgba.height)//2),rgba)
            ImageDraw.Draw(tile).text((5,330),path.stem.replace('ajl_car_1999_nissan_skyline_r34_r3_',''),fill='white')
            tiles.append(tile)
    except Exception as error:
        print('PREVIEW ERROR',path,error)
sheet=Image.new('RGB',(330*4,350*((len(tiles)+3)//4)),(40,40,40))
for index,tile in enumerate(tiles):
    sheet.paste(tile,((index%4)*330,(index//4)*350))
out=Path(r'D:\srcuf\_Package\SkylineR34LiveryInspection-20261016')
out.mkdir(exist_ok=True)
sheet.save(out/'textures.png')
with Image.open(root/'Textures/update/R34_TOP_SECRET.dds') as source:
    source.convert('RGBA').save(out/'R34_TOP_SECRET-inspection.png')

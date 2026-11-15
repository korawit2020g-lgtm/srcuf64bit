"""Encode the 13 approved PNGs with the actual legacy client MTF codec.

Stage all 13; back up and map only the 10 positively identified original paths.
No game writes and no raster resizing/recompression.
"""
import argparse
import hashlib
import io
import json
import re
import struct
from pathlib import Path
from PIL import Image

DESIGN = Path(r'D:\srcuf\_Design\RanRefreshBrandAssets-20261013')
GAME = Path(r'F:\Ran Refresh\RAN REFRESH')


def digest(data):
    return hashlib.sha256(data).hexdigest().upper()


def codec():
    text=(Path(__file__).resolve().parents[1]/'Lib_Engine/DxCommon/MemoryTexture.h').read_text(encoding='latin1')
    values=[]
    for name in ('TEX_VERSION','TEX_XOR_DATA','TEX_DIFF_DATA'):
        match=re.search(r'\b'+name+r'\s*=\s*(0x[0-9a-fA-F]+)',text)
        if not match:
            raise ValueError('Native codec constant not found: '+name)
        values.append(int(match[1],16))
    version,xor,diff=values
    if (version,xor,diff)!=(0x100,0x210,0x79):
        raise ValueError('Native codec changed since inspection')
    encode=bytes(((b^(xor&255))-diff)&255 for b in range(256))
    decode=bytes(((b+diff)&255)^(xor&255) for b in range(256))
    if bytes(range(256)).translate(encode).translate(decode)!=bytes(range(256)):
        raise ValueError('Codec is not reversible')
    return version,encode,decode


def decode_mtf(raw):
    version,encode,decode=codec()
    if len(raw)<12:
        raise ValueError('Short MTF')
    ver,size,kind=struct.unpack_from('<III',raw)
    if ver!=version or size!=len(raw)-12 or kind!=0:
        raise ValueError('Native MTF header mismatch')
    plain=raw[12:].translate(decode)
    if plain.translate(encode)!=raw[12:]:
        raise ValueError('Native MTF roundtrip mismatch')
    return plain


def new_file(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('xb') as stream:
        stream.write(data)
    if path.read_bytes()!=data:
        raise ValueError('Readback mismatch: '+str(path))


def prepare(package):
    if package.exists():
        raise ValueError('Package already exists')
    version,encode,decode=codec()
    mapped=[('telport'+c+'.png','telport'+c.lower()+'.mtf') for c in 'ABCDEFGH']
    mapped += [('streamerM.png','streamerm.mtf'),('streamerW.png','streamerw.mtf')]
    unmapped=['refresh_shop.png','refresh_live.png','refresh_announcement.png']
    expected={r['File']:r for r in json.loads((DESIGN/'assets-manifest.json').read_text(encoding='utf-8'))['Images']}
    plan=[]
    for png,mtf in mapped+[(name,Path(name).with_suffix('.mtf').name) for name in unmapped]:
        source=DESIGN/'PNG'/png
        raw=source.read_bytes()
        if digest(raw)!=expected[png]['SHA256']:
            raise ValueError('Approved PNG changed: '+png)
        with Image.open(io.BytesIO(raw)) as image:
            image.load()
            if image.format!='PNG' or image.mode!='RGBA':
                raise ValueError('Expected approved RGBA PNG')
            dimensions=list(image.size)
            alpha=list(image.getchannel('A').getextrema())
        output=struct.pack('<III',version,len(raw),0)+raw.translate(encode)
        if decode_mtf(output)!=raw:
            raise ValueError('Encoded payload/pixels/alpha changed')
        target=GAME/'Textures/Gui'/mtf if png not in unmapped else None
        before=None
        if target:
            before=target.read_bytes()
            if decode_mtf(before)!=(DESIGN/'Originals'/png).read_bytes():
                raise ValueError('Old path does not exactly match supplied original: '+str(target))
        relative=Path('Textures/Gui')/mtf if target else Path('Unmapped')/mtf
        plan.append({'SourcePNG':str(source),'Stage':str(package/'Ready'/relative),
                     'Target':str(target) if target else None,'Relative':str(relative),
                     'Backup':str(package/'Before'/relative) if target else None,
                     'BeforeSHA256':digest(before) if before else None,'AfterSHA256':digest(output),
                     'PNG_SHA256':digest(raw),'Dimensions':dimensions,'AlphaExtrema':alpha,
                     'Version':'0x0100','NativeFileType':0,'PayloadFormat':'PNG',
                     'NativeRoundtripPassed':True,'RasterBytesUnchanged':True,
                     'Status':'ready-to-replace-original' if target else 'encoded-awaiting-original-filename',
                     '_before':before,'_output':output})
    for row in plan:
        if row['Target']:
            new_file(Path(row['Backup']),row.pop('_before'))
        else:
            row.pop('_before')
        new_file(Path(row['Stage']),row.pop('_output'))
    for row in plan:
        if row['Target'] and digest(Path(row['Target']).read_bytes())!=row['BeforeSHA256']:
            raise ValueError('Live texture changed during staging')
    report={'GameRoot':str(GAME),'Encoded':13,'Mapped':10,'Unmapped':3,
            'Codec':'CMemoryTexture native 0x100, XOR 0x210 low-byte then subtract 0x79',
            'ImageEditingOrResizing':False,'GameModified':False,'Files':plan}
    new_file(package/'report.json',json.dumps(report,indent=2).encode('utf-8'))
    print(json.dumps({'Package':str(package),'Encoded':13,'Mapped':10,'Unmapped':3,'AllPayloadsRoundtrip':True}))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package',required=True,type=Path)
    args=parser.parse_args()
    prepare(args.package)

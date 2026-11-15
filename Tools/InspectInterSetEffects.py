"""Read native effect dependency fields, excluding stale fixed-buffer tails."""
import functools
import json
import re
import struct
import sys
from pathlib import Path
sys.dont_write_bytecode = True
from InspectInterNativeAssets import native_table

ROOT = Path(__file__).resolve().parents[1]
SINGLE = ROOT / 'Lib_Engine/DxEffect/Single'
CHAR = ROOT / 'Lib_Engine/DxEffect/Char'
SIZES = {'DWORD':4,'WORD':2,'BOOL':4,'bool':1,'int':4,'float':4,'FLOAT':4,'char':1,'TCHAR':1,
         'D3DCOLOR':4,'D3DXVECTOR2':8,'D3DXVECTOR3':12,'D3DXVECTOR4':16,
         'D3DXMATRIX':64,'D3DXCOLOR':16,'D3DMATERIALQ':68,'LPDIRECT3DTEXTUREQ':4,
         'EMANI_MAINTYPE':4,'EMANI_SUBTYPE':4,'CMinMax<float>':12}
CONSTANTS = {'MAX_PATH':260,'STRACE_NSIZE':32,'STRING_NUM_256':256,'STRING_NUM':256,
             'TEXTURE_LENGTH':128,'TEX_SIZE_64':64,'BONELISTEFF_TEXNAME_SIZE':64}


class EffectFormatError(ValueError):
    pass


@functools.lru_cache(maxsize=None)
def layout(filename, name):
    text = Path(filename).read_text(encoding='latin1')
    text = re.sub(r'/\*.*?\*/|//[^\r\n]*', '', text, flags=re.S)
    match = re.search(r'\bstruct\s+'+re.escape(name)+r'\b[^;{]*\{', text)
    if not match:
        raise EffectFormatError('Missing native property declaration '+name)
    body = text[match.end():]
    # Constructors are the first executable declaration in these bounded PODs.
    end = re.search(r'\b'+re.escape(name)+r'\s*\(', body)
    body = body[:end.start()] if end else body.split('}',1)[0]
    fields, offset = {}, 0
    for statement in body.split(';'):
        statement = statement.strip()
        if not statement:
            continue
        m = re.fullmatch(r'(\w+(?:<float>)?)\s+(\w+)\s*(?:\[\s*(\w+)\s*\])?', statement)
        if not m or m[1] not in SIZES:
            raise EffectFormatError('Unsupported native POD field '+statement[:70])
        type_name, field, count_name = m.groups()
        count = int(count_name) if count_name and count_name.isdigit() else CONSTANTS.get(count_name,1) if count_name else 1
        if count_name and not count_name.isdigit() and count_name not in CONSTANTS:
            raise EffectFormatError('Unknown native array constant '+count_name)
        unit = SIZES[type_name]
        alignment = min(unit,4)
        offset = (offset + alignment-1)//alignment*alignment
        fields[field] = {'offset':offset,'bytes':unit*count,'type':type_name,'count':count}
        offset += unit*count
    return fields, (offset+3)//4*4


def fixed(payload, offset, length):
    raw = payload[offset:offset+length]
    if len(raw) != length or b'\0' not in raw:
        raise EffectFormatError('Unterminated/out-of-bounds fixed filename')
    value = raw.split(b'\0',1)[0]
    if any(c<32 for c in value):
        raise EffectFormatError('Invalid filename bytes')
    return value.decode('latin1')


def reference(result, kind, name, **evidence):
    if name:
        result['references'].append({'kind':kind,'path':name,**evidence})


def fields_references(payload, declaration, result, field_roles, enabled=None, base_offset=0):
    fields, size = layout(*declaration)
    if len(payload)<size:
        raise EffectFormatError('Native property bytes shorter than declared layout')
    for field, kind in field_roles.items():
        if field not in fields or (enabled is not None and not enabled(field,fields)):
            continue
        f = fields[field]
        reference(result,kind,fixed(payload,f['offset'],f['bytes']),field=field,
                  offset=base_offset+f['offset'],evidence='native-fixed-field-first-NUL')
    return fields,size


def inspect_egp(raw):
    result = {'references':[],'issues':[],'warnings':[],'nodes':[],'rendered':False}
    if len(raw)<180 or not raw.startswith(b'EFF_PROPGROUP\0'):
        raise EffectFormatError('Not a canonical EGP')
    version = struct.unpack_from('<I',raw,132)[0]
    if version not in (0x103,0x104,0x105,0x106,0x200):
        raise EffectFormatError('Unsupported EGP group version')
    data = raw[:136]+raw[136:].translate(native_table('ARRAY_EGP_VAR1')) if version>=0x200 else raw
    pos = 176
    def take(count):
        nonlocal pos
        if count<0 or pos+count>len(data):raise EffectFormatError('EGP read bounds')
        b=data[pos:pos+count];pos+=count;return b
    def u32():return struct.unpack('<I',take(4))[0]
    def node(depth=0):
        nonlocal pos
        if depth>256 or len(result['nodes'])>=10000:raise EffectFormatError('Effect node budget')
        kind,ver,size=u32(),u32(),u32();at=pos
        base_size=76
        shape_error=None
        declaration=None
        expected=None
        try:
            if kind==2:
                suffix={0x100:'100',0x101:'101',0x102:'102_103',0x103:'102_103',0x104:'104',0x105:'105',0x106:'106'}.get(ver)
                declaration=(str(SINGLE/'DxEffectParticleSys.h'),'PROPERTY') if ver==0x107 else (str(SINGLE/'DxEffectParticleSysPROP.cpp'),'PROPERTY_'+suffix) if suffix else None
                if declaration is None:raise EffectFormatError('Unsupported particle version')
                base_size=112 if ver<=0x104 else 76
                _,expected=layout(*declaration)
            elif kind==4 and ver==0x105:
                declaration=(str(SINGLE/'DxEffectMesh.h'),'PROPERTY')
                _,expected=layout(*declaration)
            elif kind in (3,5,8,9):
                filename={3:'DxEffectGround.h',5:'DxEffectSequence.h',8:'DxEffectBlurSys.h',9:'DxEffectLighting.h'}[kind]
                declaration=(str(SINGLE/filename),'PROPERTY_100' if kind==5 and ver==0x100 else 'PROPERTY')
                if kind==5 and ver<=0x101:base_size=112
                _,expected=layout(*declaration)
            elif kind==16 and ver==0x103:expected=28
            elif kind==19 and ver in (0x100,0x101):
                base_size=112 if ver==0x100 else 76
                expected=68
            else:raise EffectFormatError('Unsupported EGP dependency fields type=%s version=%x'%(kind,ver))
        except EffectFormatError as error:
            shape_error=error
        # Native loaders read their known fields/sizeof(PROPERTY), ignoring
        # dwSize. Legacy affine branches include a36-byte DXAFFINEPARTS;
        # older writers undercount that base by4. Following dwSize would
        # mistake the last property DWORD for the next sound/tree header.
        consumed=base_size+expected if expected is not None else size
        payload=take(consumed)
        result['nodes'].append({'type':kind,'version':ver,'size':size,'consumedSize':consumed,'baseSize':base_size,'offset':at})
        if consumed!=size:
            result['warnings'].append({'type':kind,'version':ver,'offset':at,'detail':'Native known-field consumption differs from recorded size','recordedSize':size,'consumedSize':consumed})
        reference_start=len(result['references'])
        try:
            if shape_error:raise shape_error
            if len(payload)<base_size:raise EffectFormatError('Property base too short')
            prop=payload[base_size:]
            if kind==2:
                fields,expected=layout(*declaration)
                flag=struct.unpack_from('<I',prop,fields['m_dwFlag']['offset'])[0]
                roles={'m_szTexture':'texture','m_szMeshFile':'object','m_szEffFile':'effect'}
                gates={'m_szTexture':0x100000,'m_szMeshFile':0x800,'m_szEffFile':0x40000000}
                fields_references(prop,declaration,result,roles,lambda f,_:bool(flag&gates[f]),at+base_size)
            elif kind==4 and ver==0x105:
                declaration=(str(SINGLE/'DxEffectMesh.h'),'PROPERTY')
                fields,expected=layout(*declaration);flag=struct.unpack_from('<I',prop,fields['m_dwFlag']['offset'])[0]
                fields_references(prop,declaration,result,{'m_szMeshFile':'object','m_szMeshFile1':'object','m_szMeshFile2':'object','m_szTexture':'texture'},
                                  lambda f,_: bool(flag&0x8000) if f=='m_szTexture' else bool(flag&0x2000) if f in ('m_szMeshFile1','m_szMeshFile2') else True,at+base_size)
            elif kind in (3,5,8,9):
                fields,expected=layout(*declaration)
                fields_references(prop,declaration,result,{f:'texture' for f,v in fields.items() if v['type']=='char'},base_offset=at+base_size)
            elif kind==16 and ver==0x103:expected=28
            elif kind==19 and ver in (0x100,0x101):expected=68
            else:raise EffectFormatError('Unsupported EGP dependency fields type=%s version=%x'%(kind,ver))
            if expected!=len(prop):raise EffectFormatError('Native property size mismatch %s/%s'%(expected,len(prop)))
        except (EffectFormatError,struct.error) as error:
            del result['references'][reference_start:]
            result['issues'].append({'type':kind,'version':ver,'offset':at,'detail':str(error)})
        mov_version,sound_version=struct.unpack('<HH',take(4));take(8)
        if sound_version==100:
            sound=fixed(take(256),0,256);take(2);take(4)
        else:
            length=u32()
            if length>65536:raise EffectFormatError('Sound filename budget')
            sound=take(length).decode('latin1');take(4)
        reference(result,'sound',sound,evidence='native-movable-sound-field')
        if u32():node(depth+1)
        if u32():node(depth+1)
    if u32():node()
    result['position'],result['size'],result['exactEOF']=pos,len(data),pos==len(data)
    if pos!=len(data):result['issues'].append({'detail':'EGP trailing bytes','bytes':len(data)-pos})
    return result


CHAR_MAP = {
 0:('DxEffCharSingle.h','SINGLE', {0x200:'',0x108:'108',0x105:'105'}),
 1:('DxEffCharBlur.h','BLUR',{0x106:''}),
 8:('DxEffCharLevel.h','LEVEL',{0x107:''}),
 11:('DxEffCharNeon.h','NEON',{0x106:'',0x105:'102_103_104_105'}),
 17:('DxEffCharMultiTex.h','MULTITEX',{0x106:'',0x105:'103_104_105'}),
 19:('DxEffCharSpecular2.h','SPECULAR2',{0x200:'',0x105:'104_105'}),
 21:('DxEffCharTexDiff.h','TEXDIFF',{0x200:'',0x101:'101',0x102:'102'}),
 22:('DxEffCharParticle.h','PARTICLE',{0x102:''}),
 24:('DxEffCharBoneListEff.h','BONELISTEFF',{0x101:''}),
 # DxEffCharLine2BoneEff::LoadFile has explicit Assign branches for each
 # legacy POD. Bone names/line arrays follow outside dwSize; the native
 # metadata inspector consumes those in the version-specific order.
 27:('DxEffCharLine2BoneEff.h','LINE2BONEEFF',
     {0x100:'0100',0x101:'0101',0x102:'0102',0x103:''})}


def inspect_char_effects(raw, metadata):
    result={'references':[],'issues':[],'warnings':[],'rendered':False}
    version=struct.unpack_from('<I',raw,132)[0]
    data=raw[:136]+raw[136:].translate(native_table('ARRAY_PIECE_VAR1')) if version>=0x200 else raw
    for block in metadata.get('blocks',[]):
        if block.get('kind')!='effect':continue
        kind,ver,at,size=block['type'],block['version'],block['offset'],block['size']
        payload=data[at:at+size]
        reference_start=len(result['references'])
        try:
            if kind in (29,30,31,32,33,34):
                # DxSkinPiece native loaders call IsEffectNotSupported and
                # skip this exact declared block. Keep its bytes, and report
                # the renderer limitation without inventing dependencies.
                result['warnings'].append({'type':kind,'version':ver,'offset':at,'detail':'Official effect is preserved but skipped by the Refresh renderer (IsEffectNotSupported).'})
                continue
            if kind in (4,13,15,25):continue # colour/alpha/shock, no external filename fields.
            if kind not in CHAR_MAP or ver not in CHAR_MAP[kind][2]:raise EffectFormatError('Unsupported character effect fields type=%s version=%x'%(kind,ver))
            filename,prefix,versions=CHAR_MAP[kind]
            suffix=versions[ver]
            declaration=(str(CHAR/filename),'EFFCHAR_PROPERTY_'+prefix+('_'+suffix if suffix else ''))
            fields,static_size=layout(*declaration)
            if kind==27 and len(payload)!=static_size:
                raise EffectFormatError('Native Line2Bone property size mismatch %s/%s'%(static_size,len(payload)))
            roles={f:('effect' if kind==0 and f=='m_szFileName' else 'texture') for f,v in fields.items()
                   if v['type'] in ('char','TCHAR') and ('Tex' in f or f=='m_szFileName')}
            if kind==21:
                # m_szTexture is a legacy global field. Init loads it into
                # m_pTexture; Render never reads that pointer, only per-
                # material pEffTex. Garbage values here are not render deps.
                roles.pop('m_szTexture',None)
                f=fields.get('m_szTexture')
                if f and any(payload[f['offset']:f['offset']+f['bytes']]):
                    result['warnings'].append({'type':kind,'version':ver,'offset':at+f['offset'],'detail':'Unused TexDiff global filename preserved; renderer uses per-material szEffTex only.'})
            def enabled(field, _):
                if kind==19 and field=='m_szCubeTexture':return bool(struct.unpack_from('<I',payload,fields['m_bCubeTexture']['offset'])[0])
                return True
            fields_references(payload,declaration,result,roles,enabled,at)
            # Native shader effects append a count of x86 material records.
            if kind in (8,11,17,19,21) and len(payload)>static_size:
                count=struct.unpack_from('<I',payload,static_size)[0]
                if count>4096 or static_size+4+count*596!=len(payload):
                    raise EffectFormatError('Native material record layout mismatch')
                for i in range(count):
                    # DWORD bEffUse, D3DMATERIAL9(68), pointer32, texture260, effTex260.
                    start=static_size+4+i*596
                    reference(result,'texture',fixed(payload,start+336,260),field='DXMATERIAL_CHAR_EFF.szEffTex',offset=at+start+336,
                              materialIndex=i,materialEnabled=bool(struct.unpack_from('<I',payload,start)[0]),
                              baseTexture=fixed(payload,start+76,260),evidence='native-material-fixed-field')
            if kind==11:
                reference(result,'texture','Black.dds',evidence='DxEffCharNeon::InitDeviceObjects hardcoded dependency')
            if kind==8:
                reference(result,'texture','Level_Flow.dds',evidence='DxEffCharLevel::InitDeviceObjects hardcoded dependency')
        except (EffectFormatError,struct.error) as error:
            del result['references'][reference_start:]
            result['issues'].append({'type':kind,'version':ver,'offset':at,'detail':str(error)})
    return result


def sanitize_unused_texdiff_globals(raw, metadata):
    """Clear malformed legacy TexDiff globals in a separate copied payload.

    Render never reads m_pTexture (the global loaded from m_szTexture).
    Per-material szEffTex/pEffTex fields drive the shader and remain exact.
    Only malformed/no-image-extension global values are cleared; no material,
    valid global filename, geometry or effect block is removed or substituted.
    """
    if len(raw)<136:
        raise EffectFormatError('Short piece payload')
    version=struct.unpack_from('<I',raw,132)[0]
    encoded=version>=0x200
    inverse=native_table('ARRAY_PIECE_VAR1')
    data=bytearray(raw[:136]+raw[136:].translate(inverse) if encoded else raw)
    changes=[]
    allowed=set()
    for block in metadata.get('blocks',[]):
        if block.get('kind')!='effect' or block['type']!=21:
            continue
        ver,at,size=block['version'],block['offset'],block['size']
        versions=CHAR_MAP[21][2]
        if ver not in versions:
            continue
        suffix=versions[ver]
        fields,_=layout(str(CHAR/'DxEffCharTexDiff.h'),'EFFCHAR_PROPERTY_TEXDIFF'+('_'+suffix if suffix else ''))
        field=fields['m_szTexture']
        start,length=at+field['offset'],field['bytes']
        if start<at or start+length>at+size or start+length>len(data):
            raise EffectFormatError('TexDiff global field outside native block')
        before=bytes(data[start:start+length])
        value=before.split(b'\0',1)[0]
        if not value:
            continue
        valid_name=(b'\0' in before and not any(c<32 for c in value)
                    and re.search(rb'\.(?:dds|png|jpg|jpeg|tga|bmp|mtf)$',value,re.I))
        if valid_name:
            continue
        data[start:start+length]=bytes(length)
        allowed.update(range(start,start+length))
        changes.append({'kind':'clear-unused-malformed-TexDiff-global','effectType':21,'version':ver,
                        'offset':start,'length':length,'beforeHex':before.hex(),
                        'reason':'Native Render uses per-material szEffTex only; global m_pTexture is never rendered.',
                        'materialPayloadsPreserved':True})
    if not changes:
        return raw,[]
    original=raw[:136]+raw[136:].translate(inverse) if encoded else raw
    if any(index not in allowed for index,(a,b) in enumerate(zip(original,data)) if a!=b):
        raise EffectFormatError('TexDiff repair changed unrelated native bytes')
    if encoded:
        encoder=bytes(inverse.index(index) for index in range(256))
        result=bytes(data[:136])+bytes(data[136:]).translate(encoder)
        if result[:136]+result[136:].translate(inverse)!=bytes(data):
            raise EffectFormatError('TexDiff native cipher roundtrip failed')
    else:
        result=bytes(data)
    if len(result)!=len(raw) or result[:136]!=raw[:136]:
        raise EffectFormatError('TexDiff repair changed file bounds/header')
    return result,changes


if __name__=='__main__':
    source=Path(sys.argv[1]);print(json.dumps(inspect_egp(source.read_bytes()),ensure_ascii=False,indent=2))

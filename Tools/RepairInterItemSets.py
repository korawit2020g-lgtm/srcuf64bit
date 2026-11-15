"""Source-backed repair and exact selected-mesh dependency planning for INTER sets."""
import argparse
import copy
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True
import PackageInterItemSets as base
from InspectInterNativeAssets import inspect, native_table, Reader
from InspectInterPieceMaterials import active_materials, select_mesh, active_char_material_policy
from InspectInterSetEffects import inspect_char_effects, inspect_egp

ROOT = Path(__file__).resolve().parents[1]
OLD_AUDIT = ROOT/'test-results/InterItemSets-20261030-01'
AUDIT = ROOT/'test-results/InterItemSets-Repair-20261030-02'
REFRESH = Path(r'F:\Ran Refresh\Refresh Ran 150')
STAGE = AUDIT/'RepairPayloads'
NATIVE = AUDIT/'NativeTools/InspectInterSelectedMeshes.exe'
MAPPINGS = []
OVERRIDES = {}


def stage(relative, data, source, reason, changes=None):
    path = STAGE/relative
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists() and path.read_bytes() != data:
        raise ValueError('Owned repair stage changed: '+relative)
    path.write_bytes(data)
    row = {'path':relative, 'staged':str(path), 'source':str(source), 'reason':reason,
           'sha256':base.sha(data), 'bytes':len(data), 'changes':changes or []}
    OVERRIDES[base.normal(relative)] = row
    MAPPINGS.append(row)


def prepare():
    AUDIT.mkdir(exist_ok=True)
    for name in ('linked-items.json','index-audit.json'):
        target=AUDIT/name
        if not target.exists():
            shutil.copyfile(OLD_AUDIT/name,target)
    original=json.loads((base.PACKAGE/'Conversion.json').read_text(encoding='utf-8'))
    files={base.normal(r['originalRelativePath']):base.PACKAGE/r['path'] for r in original['files']}
    # Nested legacy outer cipher is proved from its header, complete native
    # field parse and byte-for-byte re-encoding, then compared to same-name
    # known-good original. No guessed/default header is inserted.
    relative='Data/Skinobject/m_ryg_labubu3_2.cps'
    raw=files[base.normal(relative)].read_bytes()
    known=(REFRESH/relative).read_bytes()
    candidates=[]
    for xor in range(256):
        add=(raw[7]-xor)&255
        encoder=bytes(((v^xor)+add)&255 for v in range(256))
        inverse=bytes(encoder.index(v) for v in range(256))
        if raw[:128].translate(inverse)!=b'default\0'+bytes(120):
            continue
        candidate=raw.translate(inverse)
        try:
            result=inspect(candidate,'.cps')
        except ValueError:
            continue
        if candidate.translate(encoder)!=raw or not result['exactEOF']:
            continue
        candidates.append(candidate)
    if len(set(candidates))!=1 or candidates[0]!=known:
        raise ValueError('Labubu restoration lacks complete source proof')
    stage(relative,candidates[0],files[base.normal(relative)],'remove-proved-nested-legacy-container-cipher')
    # The updated archive contains zero bytes; recover its same-name native
    # original, including all authored vehicle scale/bone/animation settings.
    relative='Data/Skinobject/ryg_ice_hu.vcf'
    if files[base.normal(relative)].stat().st_size!=0:
        raise ValueError('Empty vehicle precondition changed')
    raw=(REFRESH/relative).read_bytes()
    if not inspect(raw,'.vcf')['exactEOF']:
        raise ValueError('Recovered vehicle did not parse fully')
    stage(relative,raw,REFRESH/relative,'restore-nonempty-same-name-original-vehicle')
    # Recover precisely two misspelled references in the latest201 female
    # hand definition. Geometry and the remaining201 metadata are retained.
    relative='Data/Skinobject/w_sbx_cos_cabal_dragonium_martial_hand.cps'
    raw=files[base.normal(relative)].read_bytes()
    older=(base.SOURCE/relative).read_bytes()
    old_meta=inspect(older,'.cps')
    correct_skin=next(r['path'] for r in old_meta['references'] if r['kind']=='skin')
    inverse=native_table('ARRAY_PIECE_VAR1')
    encoder=bytes(inverse.index(i) for i in range(256))
    decoded=raw[:136]+raw[136:].translate(inverse)
    reader=Reader(decoded,136);reader.u32();reader.string();begin=reader.pos
    wrong_skin=reader.string();wrong_mesh=reader.string();end=reader.pos
    def string(value):
        data=value.encode('latin1')+b'\0'
        return struct.pack('<I',len(data))+data
    body=decoded[:begin]+string(correct_skin)+string(old_meta['meshName'])+decoded[end:]
    repaired=body[:136]+body[136:].translate(encoder)
    checked=inspect(repaired,'.cps')
    if checked['meshName']!=old_meta['meshName'] or not checked['exactEOF']:
        raise ValueError('Female hand reference repair failed')
    stage(relative,repaired,base.SOURCE/relative,'restore-source-proved-female-hand-skin-and-mesh-strings',
          [{'from':wrong_skin,'to':correct_skin},{'from':wrong_mesh,'to':old_meta['meshName']}])
    # Remove only malformed legacy TexDiff globals that the actual Render
    # method never samples. Verified active material/VFX bytes stay intact.
    effects=json.loads((AUDIT/'EffectRepairAudit.json').read_text(encoding='utf-8'))
    for repair in effects['repairs']:
        data=Path(repair['staged']).read_bytes()
        if base.sha(data)!=repair['afterSHA256']:
            raise ValueError('TexDiff repair proof changed')
        stage(repair['path'],data,files[base.normal(repair['path'])],
              'clear-proved-unused-malformed-TexDiff-globals',repair['changes'])
    relative='Textures/Effect/kdd108_kx.dds'
    stage(relative,(REFRESH/relative).read_bytes(),REFRESH/relative,'recover-original-actual-effect-texture')


class RepairCatalog(base.Catalog):
    def __init__(self):
        super().__init__()
        self.inventory={}
        self.decisions=[]
        self.link_context=[]
        for relative in OVERRIDES:
            name=Path(relative).name.lower()
            path=OVERRIDES[relative]['path']
            if path not in self.decoder.byname[name]:
                self.decoder.byname[name].append(path)
        # Current target baseline supplies the canonical character foot/arm
        # textures. Match original bytes instead of choosing by folder name.
        self.baseline={}
        for name in ('m2_bs_foot.dds','w1_bs_arm.dds'):
            path=REFRESH/'Textures/Char'/name
            if path.is_file():
                self.baseline[name]=base.sha(path.read_bytes())
        self.prepare_wolf_walk()

    def prepare_wolf_walk(self):
        relative='Data/Animation/a_natoy_wolf_modified_walk.cfg'
        original,origin,digest,_=self.decoder.read(relative)
        base_cfg,_,_,_=self.decoder.read('Data/Animation/a_blackcatyb_vehicle_wolf_walk.cfg')
        if struct.unpack_from('<I',original,128)[0]!=0x107 or struct.unpack_from('<I',base_cfg,128)[0]!=0x107:
            raise ValueError('Wolf animation format changed')
        skeleton=lambda b:b[260:388].split(b'\0',1)[0].lower()
        if skeleton(original)!=skeleton(base_cfg) or original[388:396]!=base_cfg[388:396] or original[404:]!=base_cfg[404:]:
            raise ValueError('Wolf walk is not the same native skeleton/action/units')
        # Missingcustom75-frameclip cannot be invented. Restore the complete
        # existing standard walk20-frameclip from this exact skeleton, while
        # retaining the requested animation name and native looping flags.
        repaired=original[:396]+base_cfg[396:404]+original[404:]
        source=base.SOURCE/'Data/Animation/a_blackcatyb_vehicle_wolf_walk.bin'
        data=source.read_bytes()
        if not data.startswith(b'AnimContainer\0'):
            raise ValueError('Walk source is not a native animation')
        stage(relative,repaired,source,'recover-complete-original-wolf-walk-and-matching-frame-range',
              [{'fromRange':list(struct.unpack_from('<II',original,396)),
                'toRange':list(struct.unpack_from('<II',base_cfg,396)),
                'skeleton':skeleton(original).decode('ascii')}])
        stage('Data/Animation/a_natoy_wolf_modified_walk.bin',data,source,'native-byte-identical-standard-walk-clip-alias')
        for relative in ('Data/Animation/a_natoy_wolf_modified_walk.bin',):
            if relative not in self.decoder.byname[Path(relative).name.lower()]:
                self.decoder.byname[Path(relative).name.lower()].append(relative)

    def payload(self,relative):
        key=base.normal(self.canonical(relative))
        if key in OVERRIDES:
            row=OVERRIDES[key];path=Path(row['staged'])
            if base.sha(path.read_bytes())!=row['sha256']:
                raise ValueError('Repair payload was modified')
            return row['path'],path,row['sha256'],row['source'],[{'reason':row['reason'],'changes':row['changes']}]
        return super().payload(relative)

    def choices(self,kind,reference):
        candidates=super().choices(kind,reference)
        if not candidates:
            return candidates
        if len(candidates)<=1:
            return candidates
        name=base.leaf(reference).lower()
        if name in self.baseline:
            matches=[c for c in candidates if self.payload(c)[2]==self.baseline[name]]
            if matches:
                self.decisions.append({'reference':reference,'chosen':matches[0],
                                       'proof':'byte-identical-to-existing-Refresh-canonical-Char-texture','sha256':self.baseline[name]})
                return [matches[0]]
        parent=self.link_context[-1]['path'].lower() if self.link_context else ''
        prefix=None
        if 's_natoy_cbr' in parent:prefix='textures/cbr/'
        elif 's_natoy_ninja' in parent:prefix='textures/ninja/'
        elif 'applewatch' in parent or 'apple_watch' in parent:prefix='textures/costume/'
        elif 'barbie_1956' in parent:prefix='textures/costum/'
        elif parent.startswith('data/effect/') or name in ('bomb_fire_eff.dds','bomb_fire_eff.mtf','atfd.dds','lightning_eff.dds'):
            prefix='textures/effect/'
        if prefix:
            preferred=[c for c in candidates if base.normal(c).startswith(prefix)]
            direct=[c for c in preferred if base.normal(c)==prefix+name or (name.endswith('.mtf') and base.normal(c)==prefix+name[:-4]+'.dds')]
            preferred=direct or preferred
            if len(preferred)==1:
                self.decisions.append({'parent':parent,'reference':reference,'chosen':preferred[0],
                                       'proof':'same-source-model-or-effect-asset-cohort','inference':True})
                return preferred
        return candidates

    def link(self,node,kind,reference,evidence):
        self.link_context.append(node)
        try:
            return super().link(node,kind,reference,evidence)
        finally:
            self.link_context.pop()

    def selected_inventory(self,path):
        key=str(path)
        if key not in self.inventory:
            result=subprocess.run([str(NATIVE),str(base.DLL),str(path)],capture_output=True,text=True,timeout=60)
            rows=[json.loads(s) for s in result.stdout.splitlines()]
            if result.returncode or len(rows)!=1 or rows[0]['status']!='PASS':
                raise ValueError('Selected-mesh native inventory failed: '+result.stderr[:200])
            self.inventory[key]=rows[0]
        return self.inventory[key]

    def piece_skin(self,parent,reference,raw,metadata):
        options=self.choices('skin',reference)
        if len(options)!=1:
            parent['issues'].append({'kind':'skin-reference','reference':reference,'candidates':options})
            return None
        rel,path,digest,origin,mappings=self.payload(options[0])
        key=base.normal(rel)+'::selected:'+metadata['meshName']+':'+base.sha(raw)[:12]
        if key not in self.nodes:
            node={'key':key,'usage':'selected-skin','path':rel,'file':str(path),'sha256':digest,'bytes':path.stat().st_size,
                  'source':origin,'references':[],'issues':[],'warnings':[],'children':set(),'formatMappings':mappings}
            self.nodes[key]=node
            try:
                inventory=self.selected_inventory(path)
                selection=active_materials(inventory,raw,metadata)
                node['selectedMaterials']=selection
                node['nativeValidation']='native-X-exact-mesh-and-used-materials'
                for material in selection['materials']:
                    for texture in material['textures']:
                        self.link(node,'texture',texture,'native-selected-X-or-CPS-material')
            except ValueError as error:
                node['issues'].append({'kind':'selected-mesh','detail':str(error)})
        parent['children'].add(key)
        parent['references'].append({'kind':'skin','reference':reference,'resolved':rel,'evidence':'native-exact-selected-mesh'})
        try:
            return select_mesh(self.selected_inventory(path),metadata['meshName'])
        except ValueError:
            return None

    def node(self,relative,usage='asset'):
        canonical=self.canonical(relative)
        physical=base.normal(canonical)
        key=physical+('::skeleton' if Path(canonical).suffix.lower()=='.x' and usage=='skeleton' else '')
        if key in self.nodes:return self.nodes[key]
        rel,path,digest,origin,mappings=self.payload(relative)
        node={'key':key,'usage':usage,'path':rel,'file':str(path),'sha256':digest,'bytes':path.stat().st_size,
              'source':origin,'references':[],'issues':[],'warnings':[],'children':set(),'formatMappings':mappings}
        self.nodes[key]=node
        suffix=path.suffix.lower();raw=path.read_bytes()
        try:
            if suffix in base.CONTAINERS:
                meta=inspect(raw,suffix);node['metadataValidation']=meta['validation'];selected=None
                for ref in meta['references']:
                    if ref['kind']=='skin':
                        selected=self.piece_skin(node,ref['path'],raw,meta)
                    elif ref['kind']!='texture':
                        self.link(node,ref['kind'],ref['path'],'native-metadata-field')
                effects=inspect_char_effects(raw,meta)
                policy=active_char_material_policy(raw,meta,selected) if selected else {'references':effects['references'],'ignoredReferenceOffsets':[],'issues':[]}
                ignore=set(policy.get('ignoredReferenceOffsets',[]))
                ignored_fields=policy.get('ignoredPropertyFields',[])
                node['materialPolicy']=policy
                node['issues'].extend(effects.get('issues',[]));node['issues'].extend(policy.get('issues',[]))
                node['warnings'].extend(effects.get('warnings',[]))
                for ref in effects['references']:
                    if ref.get('offset') in ignore:continue
                    if any(ref.get('field')==f.get('field') and ref.get('offset')==f.get('offset') for f in ignored_fields):continue
                    self.link(node,ref['kind'],ref['path'],ref.get('evidence','native-char-effect-field'))
            elif suffix=='.x':
                inventory=self.selected_inventory(path)
                node['nativeValidation']='native-X-hierarchy-structure'
                if usage!='skeleton':
                    for mesh in inventory['meshes']:
                        if not mesh.get('runtimeMesh',True):continue
                        for index in mesh['usedMaterialIndices']:
                            for texture in mesh['materials'][index]['textures']:
                                self.link(node,'texture',texture,'native-runtime-mesh-material')
            elif suffix=='.cfg':
                if not raw.startswith(b'SANIMCONINFO\0'):raise ValueError('Unsupported animation cfg header')
                version=struct.unpack_from('<I',raw,128)[0]
                body=raw[132:]
                if version>=0x301:body=body.translate(native_table('ARRAY_CFG_VER301'))
                elif version>=0x200:body=body.translate(native_table('ARRAY_CFG_VAR1'))
                if version in (0x111,0x112,0x114,0x115):
                    info=Reader(body)
                    recorded_cfg=info.string();name=info.string();recorded_bin=info.string();skeleton=info.string()
                    node['animationReferenceEvidence']={'version':version,'cfg':recorded_cfg,'x':name,'recordedBin':recorded_bin,
                                                        'proof':'SANIMCONINFO::LoadFile_0111_0112_0114_0115 four serialized strings'}
                else:
                    name=body[:128].split(b'\0',1)[0].decode('ascii')
                    skeleton=body[128:256].split(b'\0',1)[0].decode('ascii')
                self.link(node,'animation-data',str(Path(name).with_suffix('.bin')),'SANIMCONINFO actual animation name')
                self.link(node,'skeleton',skeleton,'SANIMCONINFO skeleton field')
            elif suffix=='.bin':
                if not raw.startswith(b'AnimContainer\0'):raise ValueError('Unsupported animation data header')
            elif suffix=='.egp':
                effect=inspect_egp(raw);node['issues'].extend(effect.get('issues',[]));node['warnings'].extend(effect.get('warnings',[]))
                for ref in effect['references']:
                    self.link(node,ref['kind'],ref['path'],ref.get('evidence','native-EGP-property-field'))
        except ValueError as error:
            node['issues'].append({'kind':'native-asset','detail':str(error)})
        return node

    def item_set(self,items):
        bundle=super().item_set(items)
        bundle['warnings']=[{'parent':self.nodes[key]['path'],**warning} for key in bundle['closure'] for warning in self.nodes[key].get('warnings',[])]
        return bundle


def main():
    prepare()
    base.AUDIT=AUDIT
    base.OUTPUT=ROOT/'INTER-ItemSets-RefreshTools-20261030-02'
    base.Catalog=RepairCatalog
    base.main()
    (AUDIT/'PayloadRepairs.json').write_text(json.dumps(MAPPINGS,ensure_ascii=False,indent=2),encoding='utf-8')


if __name__=='__main__':
    main()

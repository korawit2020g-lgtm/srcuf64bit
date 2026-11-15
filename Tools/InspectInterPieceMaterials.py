"""Read CPS material overrides and select its exact native X mesh.

The X inspector emits nativeName after Refresh SetupNameOnMeshContainer rules.
Only geometry-used material slots are required for appearance. Native loading
attempts unused X textures too but explicitly ignores their load failures.
"""
import struct
from InspectInterNativeAssets import native_table


def piece_materials(raw, metadata):
    version = struct.unpack_from('<I', raw, 132)[0]
    data = raw[:136] + raw[136:].translate(native_table('ARRAY_PIECE_VAR1')) if version >= 0x200 else raw
    result = []
    for block in metadata.get('blocks', []):
        if block.get('kind') != 'material':
            continue
        at, size, ver = block['offset'], block['size'], block['version']
        payload = data[at:at+size]
        string_at = {0x100: 0, 0x101: 8, 0x102: 12, 0x104: 64, 0x200: 8}.get(ver)
        if string_at is None:
            raise ValueError('Unsupported CPS material version: '+hex(ver))
        if len(payload) < string_at+4:
            raise ValueError('CPS material bounds')
        count = struct.unpack_from('<I', payload, string_at)[0]
        name = payload[string_at+4:string_at+4+count]
        if not name or name[-1] != 0 or b'\0' in name[:-1] or len(name) != count:
            raise ValueError('CPS material string bounds')
        result.append({'index': len(result), 'texture': name[:-1].decode('latin1'),
                       'version': ver, 'offset': at,
                       'evidence': 'SMATERIAL_PIECE::LoadFile ordered material override'})
    return result


def select_mesh(inventory, requested_name):
    if inventory.get('status') != 'PASS':
        raise ValueError('X inventory failed')
    matches = [mesh for mesh in inventory['meshes'] if mesh['nativeName'] == requested_name and mesh.get('runtimeMesh', True)]
    if len(matches) != 1:
        raise ValueError('Native case-sensitive CPS mesh selection not unique: '+requested_name)
    return matches[0]


def active_materials(inventory, raw_piece, metadata):
    mesh = select_mesh(inventory, metadata['meshName'])
    overrides = piece_materials(raw_piece, metadata)
    used = set(mesh['usedMaterialIndices'])
    records = []
    for slot in sorted(used):
        if slot < len(overrides) and overrides[slot]['texture']:
            records.append({'index': slot, 'textures': [overrides[slot]['texture']],
                            'source': 'CPS-override', 'fallbackTextures': mesh['materials'][slot]['textures']})
        else:
            records.append({'index': slot, 'textures': mesh['materials'][slot]['textures'], 'source': 'selected-X-material'})
    return {'mesh': mesh['nativeName'], 'materialCount': mesh['materialCount'], 'usedMaterialIndices': sorted(used),
            'overrideCount': len(overrides), 'materials': records,
            'unusedWholeFileMaterialsRequired': False,
            'proof': ['DxSkinPieceSaveLoad.cpp selects FindMeshContainer(m_szMeshName)',
                      'DxSkinMeshLoad9.cpp209-217 ignores texture-load failures',
                      'DxSkinMeshContainer9.cpp163-180 chooses valid CPS override before base X texture']}


def active_char_material_policy(raw, metadata, selected_mesh):
    """Classify serialized shader textures by the actual selected geometry.

    This is a read-only policy: it never clears an effect or changes payloads.
    Current596-byte material records are proved against the native x86 struct.
    Legacy layouts not matching it remain explicit issues, never guessed.
    """
    from InspectInterSetEffects import CHAR_MAP, layout, CHAR
    version = struct.unpack_from('<I', raw, 132)[0]
    data = raw[:136] + raw[136:].translate(native_table('ARRAY_PIECE_VAR1')) if version >= 0x200 else raw
    actual_count = selected_mesh['materialCount']
    used = set(selected_mesh['usedMaterialIndices'])
    result = {'references': [], 'ignoredReferenceOffsets': [], 'ignoredPropertyFields': [],
              'blocks': [], 'issues': [], 'payloadModified': False}
    for block in metadata.get('blocks', []):
        if block.get('kind') != 'effect' or block['type'] not in (8, 11, 17, 19, 21):
            continue
        kind, ver, at, size = block['type'], block['version'], block['offset'], block['size']
        filename, prefix, versions = CHAR_MAP[kind]
        if ver not in versions:
            result['issues'].append({'type': kind, 'version': ver, 'offset': at, 'detail': 'Unproved shader property version'})
            continue
        suffix = versions[ver]
        fields, static_size = layout(str(CHAR/filename), 'EFFCHAR_PROPERTY_'+prefix+('_'+suffix if suffix else ''))
        payload = data[at:at+size]
        detail = {'type': kind, 'version': ver, 'offset': at, 'selectedMaterialCount': actual_count, 'materials': []}
        # TexDiff loads this legacy resource into m_pTexture but Render never
        # samples it; only per-material szEffTex is bound. Invalid old string
        # object bytes therefore do not make a rendered texture dependency.
        if kind == 21 and 'm_szTexture' in fields:
            field_at = at+fields['m_szTexture']['offset']
            result['ignoredPropertyFields'].append({'field': 'm_szTexture', 'offset': field_at,
                'reason': 'DxEffCharTexDiff m_pTexture is never consumed by Render; current rendering binds per-material szEffTex.'})
            result['ignoredReferenceOffsets'].append(field_at)
        if len(payload) == static_size:
            detail['policy'] = 'No serialized current material array; native defaults/legacy path applies.'
            result['blocks'].append(detail)
            continue
        if len(payload) < static_size+4:
            result['issues'].append({'type': kind, 'offset': at, 'detail': 'Shader material count out of bounds'})
            continue
        count = struct.unpack_from('<I', payload, static_size)[0]
        detail['storedMaterialCount'] = count
        if count > 4096 or static_size+4+count*596 != len(payload):
            result['issues'].append({'type': kind, 'offset': at, 'detail': 'Not a proved current596-byte material array'})
            continue
        for index in range(count):
            begin = static_size+4+index*596
            use = bool(struct.unpack_from('<I', payload, begin)[0])
            absolute = at+begin+336
            value = payload[begin+336:begin+596].split(b'\0', 1)[0].decode('latin1')
            if kind in (11, 17):
                reason = 'Neon/MultiTex Render substitutes its global effect textures; serialized szEffTex is never sampled.'
            elif count != actual_count:
                reason = 'InitDeviceObjects discards mismatched full material records and regenerates defaults from the actual mesh.'
            elif index not in used:
                reason = 'This material slot has no geometry faces in the selected mesh.'
            elif not use:
                reason = 'bEffUse is FALSE; native DrawMeshContainer skips the effect pass for this material.'
            else:
                reason = None
            material = {'index': index, 'offset': absolute, 'texture': value, 'bEffUse': use,
                        'required': reason is None and bool(value)}
            if reason:
                material['ignoredReason'] = reason
                result['ignoredReferenceOffsets'].append(absolute)
            elif value:
                result['references'].append({'kind': 'texture', 'path': value, 'offset': absolute,
                                              'field': 'DXMATERIAL_CHAR_EFF.szEffTex', 'evidence': 'active-selected-shader-material'})
            detail['materials'].append(material)
        result['blocks'].append(detail)
    return result

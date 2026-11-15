"""Stage a saved hidden-base flag; remove ineffective Alpha, retain original aura."""
import argparse
import struct
from pathlib import Path
from InspectAuraPiece import inspect
from InspectItemAssetLinks import table
from PrepareAura53HiddenBase import prepare, digest

CURRENT = '1BB6C398ABD78C0E0A02E01EEB2D71CBB1FC0A6A70637988194B849FD639664B'
ORIGINAL = '374B9C0B2967B4CFDF804B351D2C40EB2653F62A9A7776716D23C16F6E52223E'


def patch_visibility(native):
    before = inspect(native)
    if digest(native) not in (CURRENT, ORIGINAL) or before['Mesh'] != 'Box001[Mesh]':
        raise ValueError('Live APS differs from installed Alpha fix')
    if before['Effects'][0]['Type'] != 0 or before['Flag'] != 1:
        raise ValueError('Unexpected existing APS properties')
    inverse = table('ARRAY_PIECE_VAR1')
    encode = bytes(inverse.index(i) for i in range(256))
    plain = native[:136] + native[136:].translate(inverse)
    flag_pos = before['FlagOffset']
    if digest(native) == CURRENT:
        if len(before['Effects']) != 2 or before['Effects'][1]['Type'] != 10 or before['Effects'][1]['Size'] != 20:
            raise ValueError('Unexpected previous Alpha effect')
        alpha_pos = flag_pos-32
        if plain[alpha_pos:flag_pos] != struct.pack('<III Iffff',10,0x102,20,1,0.,1.,50.,0.):
            raise ValueError('Unexpected Alpha effect bytes')
        original_plain = bytearray(plain[:alpha_pos]+plain[flag_pos:])
        struct.pack_into('<I',original_plain,before['EffectCountOffset'],1)
    else:
        if len(before['Effects']) != 1:
            raise ValueError('Original must contain only the aura effect')
        original_plain = bytearray(plain)
    reconstructed = bytes(original_plain[:136])+bytes(original_plain[136:]).translate(encode)
    if digest(reconstructed) != ORIGINAL:
        raise ValueError('Cannot reconstruct byte-identical original APS')
    # Only bit 1 of the original trailing saved flags changes. No mesh editing.
    changed = bytearray(original_plain)
    struct.pack_into('<I',changed,len(changed)-4,3)
    output = bytes(changed[:136])+bytes(changed[136:]).translate(encode)
    if output[:-4] != reconstructed[:-4]:
        raise ValueError('Original APS body changed')
    after = inspect(output)
    if after['Effects'] != before['Effects'][:1] or after['Flag'] != 3 or after['Traces'] != before['Traces']:
        raise ValueError('Aura/trace/flag preservation failed')
    return output,before,after


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package',required=True,type=Path)
    args=parser.parse_args()
    # Source backup/build may already exist here. Stage assets in a new child.
    prepare(args.package/'Assets',patch_visibility,
            'Remove prior Alpha; preserve original aura body; set saved HIDDEN_BASE bit 0x2 (flags=3)',
            allow_compatible_packed=True)

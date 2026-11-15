from pathlib import Path
import difflib
import shutil

root = Path(r'F:\srcuf64bit')
review = root / 'change-reviews/SaleRelease-20261103-01'
assert not review.exists()


def save(relative, original, changed):
    path = root / relative
    assert path.read_bytes() == original and original != changed
    backup = review / 'Backup' / relative
    backup.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, backup)
    path.write_bytes(changed)
    diff = difflib.unified_diff(original.decode('latin1').splitlines(True),
                               changed.decode('latin1').splitlines(True),
                               'before/' + relative, 'after/' + relative)
    report = review / 'Diffs' / (relative + '.diff')
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_bytes(''.join(diff).encode('latin1'))
    print(relative)


relative = 'ReconstructionImportSerial.targets'
original = (root / relative).read_bytes()
newline = b'\r\n' if b'\r\n' in original else b'\n'
assert original.count(b'</Project>') == 1
groups = {
    'EditorLevel': 'EditorLevelViewD3d.cpp',
    'EditorSkinChar': 'EditorSkinCharView3D.cpp',
    'EditorSkinPiece': 'EditorSkinPieceViewD3D.cpp',
    'GameViewer': 'GameViewerView3D.cpp',
    'GameEmulator': 'GameEmulator.cpp;GameEmulatorView3D.cpp',
}
serial = []
for project, units in groups.items():
    project_xml = (root / project / (project + '.vcxproj')).read_bytes()
    assert all(('Include="' + unit + '"').encode('ascii') in project_xml for unit in units.split(';'))
    serial.extend([
        f'  <ItemGroup Condition="\'$(PlatformToolset)\' == \'v145\' and \'$(MSBuildProjectName)\' == \'{project}\'">',
        f'    <ClCompile Update="{units}">',
        '      <MultiProcessorCompilation>false</MultiProcessorCompilation>',
        '      <ProcessorNumber></ProcessorNumber>',
        '    </ClCompile>',
        '  </ItemGroup>',
    ])
addition = newline.join(line.encode('ascii') for line in serial) + newline
save(relative, original, original.replace(b'</Project>', addition + b'</Project>'))

for project in ('EditGenItem', 'CryptionRCC'):
    relative = project + '/StdAfx.h'
    original = (root / relative).read_bytes()
    changed = original
    for macro in (b'WINVER', b'_WIN32_WINNT'):
        old = b'#define ' + macro + b' 0x0400\t\t// Change this to the appropriate value to target Windows 98 and Windows 2000 or later.'
        new = b'#define ' + macro + b' 0x0501\t\t// Match the minimum used by the other MFC editors.'
        assert changed.count(old) == 1
        changed = changed.replace(old, new)
    save(relative, original, changed)

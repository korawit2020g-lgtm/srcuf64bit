from pathlib import Path
import difflib
import re
import shutil

root = Path(r'F:\srcuf64bit')
review = root / 'change-reviews/SaleRelease-20261103-01'
for project, old_manifest in (('EditGenItem', 'EditABF.manifest'), ('CryptionRCC', 'CryptionRCC.manifest')):
    assert (root / project / 'res/manifest.xml').is_file()
    resource = project + '/' + project + '.rc'
    project_file = project + '/' + project + '.vcxproj'
    for relative in (resource, project_file):
        path = root / relative
        original = path.read_bytes()
        if relative.endswith('.rc'):
            changed, count = re.subn(rb'(?m)^1[ \t]+RT_MANIFEST[ \t]+"res\\\\manifest\.xml"\r?\n', b'', original)
            assert count == 1
        else:
            old = ('<Manifest Include="res\\' + old_manifest + '" />').encode('ascii')
            assert original.count(old) == 1
            changed = original.replace(old, b'<Manifest Include="res\\manifest.xml" />')
        backup = review / 'Backup' / relative
        if not backup.exists():
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, backup)
        path.write_bytes(changed)
        diff = difflib.unified_diff(backup.read_bytes().decode('latin1').splitlines(True),
                                   changed.decode('latin1').splitlines(True),
                                   'before/' + relative, 'after/' + relative)
        report = review / 'Diffs' / (relative + '.diff')
        report.parent.mkdir(parents=True, exist_ok=True)
        report.write_bytes(''.join(diff).encode('latin1'))
        print(relative)

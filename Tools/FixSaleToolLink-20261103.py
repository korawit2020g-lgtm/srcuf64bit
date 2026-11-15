from pathlib import Path
import difflib
import shutil

root = Path(r'F:\srcuf64bit')
review = root / 'change-reviews/SaleRelease-20261103-01'
fixes = (
    ('EditGenItem/EditGenItem.vcxproj', b'<Manifest Include="res\\EditGenItem.manifest" />',
     b'<Manifest Include="res\\EditABF.manifest" />'),
    ('CryptionRCC/CryptionRCC.vcxproj', b'>libc.lib libcmt.lib;%(IgnoreSpecificDefaultLibraries)',
     b'>libc.lib;libcmt.lib;%(IgnoreSpecificDefaultLibraries)'),
)
for relative, old, new in fixes:
    path = root / relative
    original = path.read_bytes()
    assert original.count(old) == 1
    changed = original.replace(old, new)
    backup = review / 'Backup' / relative
    assert not backup.exists()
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

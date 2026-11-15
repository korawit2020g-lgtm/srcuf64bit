from pathlib import Path
import difflib
import re

root = Path(r'F:\srcuf64bit')
review = root / 'change-reviews/SaleRelease-20261103-01'
relative = 'CryptionRCC/CryptionRCC.vcxproj'
path = root / relative
original = path.read_bytes()
editor = (root / 'EditorItem/EditorItem.vcxproj').read_bytes()
entries = re.findall(rb'    <ProjectReference Include="\.\.\\Lib_(?:Helper|Network)\\[^\"]+">.*?</ProjectReference>\r?\n', editor, re.S)
assert len(entries) == 2
stale = list(re.finditer(rb'    <ProjectReference Include="\{[0-9A-Fa-f-]+\}">.*?</ProjectReference>\r?\n', original, re.S))
assert len(stale) == 5 and all(a.end() == b.start() for a, b in zip(stale, stale[1:]))
replacement = b''.join(entries)
if b'\r\n' in original:
    replacement = replacement.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
else:
    replacement = replacement.replace(b'\r\n', b'\n')
changed = original[:stale[0].start()] + replacement + original[stale[-1].end():]
path.write_bytes(changed)
backup = review / 'Backup' / relative
diff = difflib.unified_diff(backup.read_bytes().decode('latin1').splitlines(True),
                           changed.decode('latin1').splitlines(True),
                           'before/' + relative, 'after/' + relative)
(review / 'Diffs' / (relative + '.diff')).write_bytes(''.join(diff).encode('latin1'))
print('CryptionRCC references current Win32 helper and network libraries')

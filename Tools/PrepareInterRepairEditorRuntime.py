"""Create an isolated copy of the existing Refresh editors for asset tests."""
import hashlib
import json
import shutil
from pathlib import Path

SOURCE = Path(r'F:\Ran Refresh\Refresh Ran 150')
TARGET = Path(r'F:\srcuf64bit\_ItemTest')
REPORT = Path(r'F:\srcuf64bit\test-results\InterItemSets-Repair-20261030-02')


def main():
    if TARGET.exists():
        raise ValueError('Editor runtime exists; do not replace it')
    TARGET.mkdir()
    rows = []
    def copy(source, destination):
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
        rows.append({'source': str(source), 'output': str(destination),
                     'sha256': hashlib.sha256(destination.read_bytes()).hexdigest().upper()})
    for source in SOURCE.iterdir():
        if source.is_file() and (source.suffix.lower() == '.dll' or source.name.lower() in (
                'editorskinpiece.exe','editorskinchar.exe','param.ini','config.ini','option.ini')):
            copy(source, TARGET/source.name)
    for folder in ('Data/Editor', 'Data/Glogic', 'Data/Skeleton', 'cache', 'Shaders'):
        root = SOURCE/folder
        if root.is_dir():
            for source in root.rglob('*'):
                if source.is_file():
                    copy(source, TARGET/folder/source.relative_to(root))
    for folder in ('Data/Skinobject','Data/Skin','Data/Effect','Data/Animation','Textures','Sounds','Logs','Data/ErrorLog'):
        (TARGET/folder).mkdir(parents=True, exist_ok=True)
    (REPORT/'EditorRuntime.json').write_text(json.dumps({'runtime': str(TARGET), 'sourceModified': False, 'files': rows}, indent=2), encoding='utf-8')
    print('ISOLATED_EDITOR_RUNTIME', TARGET, 'files', len(rows), flush=True)


if __name__ == '__main__':
    main()

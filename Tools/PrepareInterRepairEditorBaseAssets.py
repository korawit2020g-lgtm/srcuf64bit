"""Copy existing base client dependencies into our owned editor sandbox."""
import shutil
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SOURCE = Path(r'F:\Ran Refresh\Refresh Ran 150')
TARGET = Path(r'F:\srcuf64bit\_ItemTest')


def main():
    if not (TARGET/'EditorSkinPiece.exe').is_file():
        raise ValueError('Owned test runtime is not prepared')
    jobs = []
    for folder in ('Data/Skinobject', 'Data/Skin', 'Data/Animation', 'Data/Object', 'Textures'):
        for source in (SOURCE/folder).rglob('*'):
            if source.is_file() and source.suffix.lower() not in ('.mxf','.mtf','.rcc','.bak','.pdn'):
                target = TARGET/folder/source.relative_to(SOURCE/folder)
                if not target.exists():
                    jobs.append((source,target))
    size = sum(source.stat().st_size for source,_ in jobs)
    if shutil.disk_usage(TARGET).free < size + 2*1024**3:
        raise ValueError('Insufficient space for isolated editor base')
    print('BASE_FILES',len(jobs),'BYTES',size,flush=True)
    for _, target in jobs:
        target.parent.mkdir(parents=True, exist_ok=True)
    def copy(pair):
        shutil.copyfile(*pair)
    with ThreadPoolExecutor(max_workers=12) as pool:
        for count,_ in enumerate(pool.map(copy,jobs),1):
            if count % 4000 == 0:
                print('COPIED',count,'/',len(jobs),flush=True)
    print('PASS_OWNED_EDITOR_BASE_COPIED',len(jobs),flush=True)


if __name__ == '__main__':
    main()

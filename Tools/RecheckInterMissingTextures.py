"""Final read-only known-resource search within the complete supplied client."""
import hashlib
import json
import re
import zipfile
from pathlib import Path, PurePosixPath

ROOT = Path(r'F:\RanOnline_INTEReSports')
OUT = Path(r'F:\srcuf64bit\test-results\InterItemSets-Repair-20261030-02')
STEM = 'glass_color_pink_chrome'
IMAGES = {'.png', '.dds', '.mtf', '.tga', '.bmp', '.jpg', '.jpeg'}


def relevant(name):
    path = PurePosixPath(name.replace('\\', '/'))
    leaf = path.name.lower()
    stem, _, suffix = leaf.rpartition('.')
    return stem == STEM or leaf == 'r.png' or (stem == 'r' and '.'+suffix in IMAGES)


def main():
    files = [p for p in ROOT.rglob('*') if p.is_file()]
    loose = [{'path': str(p), 'bytes': p.stat().st_size} for p in files if relevant(p.name)]
    archives = []
    for p in files:
        if p.suffix.lower() not in ('.rcc', '.zip') and '.rcc.' not in p.name.lower() and '.zip.' not in p.name.lower():
            continue
        try:
            with zipfile.ZipFile(p) as z:
                entries = z.infolist()
                matches = [{'entry': i.filename, 'bytes': i.file_size} for i in entries if relevant(i.filename)]
                nested = [i.filename for i in entries if Path(i.filename).suffix.lower() in ('.zip', '.rcc')]
            archives.append({'path': str(p), 'status': 'central-directory-listed', 'entries': len(entries),
                             'matches': matches, 'nestedArchiveMembers': nested})
        except Exception as error:
            archives.append({'path': str(p), 'status': 'unreadable', 'detail': str(error)})
    indexes = []
    candidates = [p for p in files if p.name.lower() in ('cfilelist.bin', 'decrypt_report_20261014.json')
                  or ('filelist' in p.name.lower() and p.suffix.lower() in ('.bin', '.txt', '.xml', '.json'))]
    for p in candidates:
        raw = p.read_bytes()
        matches = []
        for label, pattern in [('glassASCII', STEM.encode('ascii')), ('glassUTF16LE', STEM.encode('utf-16le')),
                               ('rPNG-ASCII', b'r.png'), ('rPNG-UTF16LE', 'r.png'.encode('utf-16le'))]:
            at = 0
            while True:
                found = raw.lower().find(pattern, at)
                if found < 0:
                    break
                # A filename boundary excludes unrelated names ending in r.png.
                prefix = raw[max(0, found-2):found]
                if label.startswith('rPNG'):
                    previous = raw[found-1:found] if label.endswith('ASCII') else raw[found-2:found]
                    if previous and previous not in (b'/', b'\\', b'\0', b'"', b'\n', b'\r', b'\t', b' ',
                                                      b'/\0', b'\\\0', b'\0\0', b'"\0', b'\n\0', b' \0'):
                        at = found+len(pattern)
                        continue
                matches.append({'pattern': label, 'offset': found})
                at = found+len(pattern)
        indexes.append({'path': str(p), 'bytes': len(raw), 'sha256': hashlib.sha256(raw).hexdigest().upper(),
                        'header': raw[:8].hex(), 'knownFilenameOccurrences': matches,
                        'method': 'bounded exact known filename ASCII/UTF16LE search; no guessed decryption or file remap'})
    result = {'sourceRoot': str(ROOT), 'scope': 'Entire client recursively, including Data/Engine/Gui/cache/backup/nested folders',
              'fileNamesChecked': len(files), 'looseMatches': loose, 'archives': archives,
              'archiveEntriesChecked': sum(a.get('entries', 0) for a in archives),
              'archiveMatches': [a for a in archives if a.get('matches')],
              'indexes': indexes, 'originalFilesModified': False, 'generatedReplacement': False,
              'notes': ['r.dds/r.mtf/other native image extensions are also checked as real same-stem candidates.',
                        'No conclusion is made about unsupported encrypted index content beyond the exact-name search.']}
    (OUT/'WholeSourceMissingTextureRecheck.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps({k: result[k] for k in ('sourceRoot', 'fileNamesChecked', 'looseMatches', 'archiveEntriesChecked', 'archiveMatches')}, ensure_ascii=True))
    print(json.dumps({'archives': len(archives), 'unreadableArchives': [a for a in archives if a['status']=='unreadable'],
                      'nestedArchives': [a for a in archives if a.get('nestedArchiveMembers')],
                      'indexKnownNameOccurrences': [i for i in indexes if i['knownFilenameOccurrences']]}, ensure_ascii=True))


if __name__ == '__main__':
    main()

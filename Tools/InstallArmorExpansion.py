"""Install only manifest-listed armor files, with guarded backup and rollback."""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import stat
import subprocess
import uuid


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def safe_child(root, relative):
    rel = PurePosixPath(str(relative).replace('\\', '/'))
    if not rel.parts or rel.is_absolute() or any(x in ('.', '..') or ':' in x for x in rel.parts):
        raise ValueError('Unsafe relative install path')
    root = root.absolute()
    target = root.joinpath(*rel.parts)
    if not target.absolute().is_relative_to(root):
        raise ValueError('Install path escaped root')
    if not target.resolve().is_relative_to(root.resolve()):
        raise ValueError('Resolved install path escaped root')
    for part in [*reversed(root.parents), root,
                 *[root.joinpath(*rel.parts[:i]) for i in range(1, len(rel.parts)+1)]]:
        if part.exists():
            attrs = getattr(part.lstat(), 'st_file_attributes', 0)
            if part.is_symlink() or attrs & stat.FILE_ATTRIBUTE_REPARSE_POINT:
                raise ValueError('Refuse reparse-point install path: '+str(part))
    return target


def stopped():
    command = ("$ErrorActionPreference='Stop'; $p=@(Get-CimInstance Win32_Process | Where-Object { "
               "$_.Name -match '^(MiniA|ServerField|ServerAgent|ServerLogin|ServerSession|EditorItem|EditorSkinPiece|EditorCrow).*\\.exe$' } "
               "| Select-Object Name,ProcessId); ConvertTo-Json -InputObject $p -Compress")
    result = subprocess.run(['powershell.exe', '-NoProfile', '-Command', command],
                            capture_output=True, timeout=30)
    if result.returncode:
        raise RuntimeError('Unable to verify game/editor processes stopped')
    active = json.loads(result.stdout.decode('utf-8-sig'))
    if active:
        raise RuntimeError('Close game/server/editors before changing item data: '+str(active))


def write_state(path, state):
    temp = path.with_name(path.name+'.tmp')
    if temp.exists(): raise ValueError('Unexpected install state temporary file')
    temp.write_text(json.dumps(state, ensure_ascii=False, indent=2), encoding='utf-8')
    os.replace(temp, path)


def atomic_copy(source, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    temp = target.with_name(target.name+'.armor-'+uuid.uuid4().hex+'.tmp')
    try:
        shutil.copy2(source, temp)
        if digest(temp) != digest(source): raise ValueError('Temporary copy mismatch')
        os.replace(temp, target)
    finally:
        if temp.exists(): temp.unlink()


def install(package, rollback=False):
    manifest = json.loads((package/'Install-Manifest.json').read_text(encoding='utf-8'))
    game = Path(manifest['game'])
    if game != Path(r'D:\Global Ran\Global Ran 195') or package.resolve().parent != game.resolve():
        raise ValueError('Package does not target the authorized game directory')
    state_path = package/'Install-State.json'
    backup_root = package/'Backup-Before-Install'
    entries = manifest['files']
    if len({r['relative'].lower() for r in entries}) != len(entries):
        raise ValueError('Duplicate install destination')
    stopped()
    if rollback:
        state = json.loads(state_path.read_text(encoding='utf-8'))
        if state['status'] != 'INSTALLED': raise ValueError('Not a completed install')
        # Validate every path and current hash before any rollback mutation.
        for row in entries:
            dest = safe_child(game, row['relative'])
            if not dest.is_file() or digest(dest) != row['sha256']:
                raise ValueError('Game file changed since this patch: '+row['relative'])
            if row['action'] == 'replace':
                saved = safe_child(backup_root, row['relative'])
                if not saved.is_file() or digest(saved) != row['originalSHA256']:
                    raise ValueError('Backup verification failed')
        for row in reversed(entries):
            dest = safe_child(game, row['relative'])
            if row['action'] == 'replace': atomic_copy(safe_child(backup_root, row['relative']), dest)
            else: dest.unlink()
        state['status'] = 'ROLLED_BACK'; write_state(state_path, state)
        return state
    if state_path.exists() or backup_root.exists():
        raise ValueError('Refuse to repeat an existing install transaction')
    for row in entries:
        side = row.get('packageSide', 'Client')
        if side not in ('Client', 'Server'): raise ValueError('Unknown package side')
        source = safe_child(package/side, row['relative'])
        dest = safe_child(game, row['relative'])
        if not source.is_file() or digest(source) != row['sha256']:
            raise ValueError('Package file mismatch: '+row['relative'])
        if row['action'] == 'replace':
            if not dest.is_file() or digest(dest) != row['originalSHA256']:
                raise ValueError('Current file differs from verified baseline: '+row['relative'])
        elif row['action'] == 'add':
            if dest.exists(): raise ValueError('New asset destination already exists: '+row['relative'])
        else: raise ValueError('Unknown install action')
    for reused in manifest.get('reuseChecks', []):
        dest = safe_child(game, reused['relative'])
        if not dest.is_file() or digest(dest) != reused['sha256']:
            raise ValueError('Reused existing asset changed: '+reused['relative'])
    backup_root.mkdir()
    backups = []
    for row in entries:
        if row['action'] == 'replace':
            saved = safe_child(backup_root, row['relative'])
            saved.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(safe_child(game, row['relative']), saved)
            if digest(saved) != row['originalSHA256']: raise ValueError('Backup copy mismatch')
            backups.append(row['relative'])
    state = dict(status='INSTALLING', game=str(game), installed=[], backupFiles=backups)
    write_state(state_path, state)
    try:
        # New assets precede the tables/archives that reference them.
        for row in sorted(entries, key=lambda r: r['action'] == 'replace'):
            dest = safe_child(game, row['relative'])
            atomic_copy(safe_child(package/row.get('packageSide', 'Client'), row['relative']), dest)
            state['installed'].append(row['relative']); write_state(state_path, state)
        for row in entries:
            dest = safe_child(game, row['relative'])
            if digest(dest) != row['sha256']: raise ValueError('Installed hash mismatch')
            ns = row.get('sourceModifiedNs')
            if ns is not None and dest.stat().st_mtime_ns != ns:
                raise ValueError('Source Date modified was not preserved: '+row['relative'])
        state['status'] = 'INSTALLED'; write_state(state_path, state)
        return state
    except BaseException:
        # Restore only files this transaction wrote, leaving other files alone.
        by_name = {r['relative']: r for r in entries}
        for name in reversed(state['installed']):
            row = by_name[name]; dest = safe_child(game, name)
            if not dest.is_file() or digest(dest) != row['sha256']:
                state['status'] = 'ROLLBACK_BLOCKED_CONCURRENT_CHANGE'; write_state(state_path, state)
                raise RuntimeError('Concurrent file change; retained backup: '+name)
            if row['action'] == 'replace': atomic_copy(safe_child(backup_root, name), dest)
            else: dest.unlink()
        state['status'] = 'FAILED_ROLLED_BACK'; write_state(state_path, state)
        raise


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    parser.add_argument('--rollback', action='store_true')
    args = parser.parse_args()
    result = install(args.package, args.rollback)
    print(json.dumps({k: v for k, v in result.items() if k != 'installed'}, indent=2))

"""Executable-local storage; preserve legacy saves and never merge conflicting trees."""
import os
from pathlib import Path
import shutil
import tempfile


def is_link(path):
    info = path.lstat()
    return path.is_symlink() or bool(getattr(info, 'st_file_attributes', 0) & 0x400)


def safe_tree(path):
    if is_link(path) or not path.is_dir():
        raise ValueError(f'Not a regular data directory: {path}')
    for folder, dirs, files in os.walk(path):
        for name in dirs + files:
            child = Path(folder) / name
            if is_link(child) or not (child.is_file() or child.is_dir()):
                raise ValueError(f'Unsupported link or special file in data: {child}')


def copy_new_tree(source, target):
    """Stage the complete copy next to its destination; keep the original intact."""
    source, target = Path(source), Path(target)
    safe_tree(source)
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists() or target.is_symlink():
        raise ValueError(f'Destination already exists; not overwriting: {target}')
    with tempfile.TemporaryDirectory(prefix='.nephalem-migrate-', dir=target.parent) as stage:
        pending = Path(stage) / 'data'
        shutil.copytree(source, pending)
        if target.exists() or target.is_symlink():
            raise ValueError(f'Destination appeared during migration: {target}')
        pending.rename(target)


def user_data(exe, support):
    target = exe / 'UserData'
    if target.exists() or target.is_symlink():
        if is_link(target) or not target.is_dir():
            raise ValueError(f'Invalid local UserData folder: {target}')
        return target
    old = list(dict.fromkeys(p.absolute() for root in (support, exe, exe / 'Support')
                             for p in (root / 'out/msvc-game/test-user',)
                             if p.exists()))
    if len(old) > 1:
        raise ValueError('Multiple legacy save directories found; choose one to copy to UserData: '
                         + '; '.join(map(str, old)))
    if old:
        copy_new_tree(old[0], target)
        print(f'Copied legacy user data to {target}; original retained: {old[0]}', flush=True)
    return target

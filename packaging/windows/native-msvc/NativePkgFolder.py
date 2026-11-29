"""Plan/import owned PKGs through the existing Rust installer; never overwrite inputs."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

TITLE = 'CUSA00242'


def discover(folder, inspect):
    files = sorted((p for p in folder.iterdir() if p.suffix.lower() == '.pkg'), key=lambda p: p.name.casefold())
    if not files:
        raise ValueError('No PKG files in package folder')
    rows = []
    seen = set()
    for path in files:
        if not path.is_file() or path.is_symlink():
            raise ValueError(f'Expected regular package file: {path}')
        kind, title, label, content_id = inspect(path)
        if (kind not in ('base', 'update', 'dlc') or title != TITLE or
                not re.fullmatch(r'[A-Z0-9_]{16}', label) or
                not re.fullmatch(r'[A-Z0-9]{6}-CUSA00242_[0-9]{2}-[A-Z0-9_]{16}', content_id) or
                not content_id.endswith('-' + label)):
            raise ValueError(f'Unsupported package metadata: {path.name}')
        # Base and update often share a content ID; DLC labels must be unique.
        key = (kind, label) if kind == 'dlc' else (kind, '')
        if key in seen:
            raise ValueError(f'Duplicate {kind} package: {path.name}')
        seen.add(key)
        stat = path.stat()
        rows.append(dict(path=str(path), kind=kind, label=label, content_id=content_id,
                         size=stat.st_size, mtime_ns=stat.st_mtime_ns))
    if not {('base', ''), ('update', '')} <= seen:
        raise ValueError('Exactly one base and one update package are required')
    return sorted(rows, key=lambda r: (('base', 'update', 'dlc').index(r['kind']), r['label']))


def helper_path(root):
    return root / 'out/native-pkg/cargo/x86_64-pc-windows-msvc/release/sanctuary-native-pkg.exe'


def inspect_helper(helper, path):
    result = subprocess.run([str(helper), 'inspect', str(path)], capture_output=True, text=True, encoding='utf-8', errors='replace',
                            creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    if result.returncode:
        raise ValueError(f'{path.name}: {result.stderr.strip() or "package inspection failed"}')
    fields = result.stdout.strip().split('\t')
    if len(fields) != 4:
        raise ValueError(f'Invalid importer metadata: {path.name}')
    return fields


def paths(root):
    return root / TITLE, root / (TITLE + '-UPDATE'), root / 'addcont' / TITLE


def prepare(rows, cache, install, validate, importer_digest):
    manifest = json.dumps({'schema': 1, 'importer': importer_digest, 'packages': rows}, sort_keys=True)
    key = hashlib.sha256(manifest.encode()).hexdigest()[:24]
    cache.mkdir(parents=True, exist_ok=True)
    target = cache / key
    if target.exists():
        if not target.is_dir() or target.is_symlink() or (target / 'complete.json').read_text(encoding='utf-8') != manifest:
            raise ValueError(f'Invalid import cache; move it aside and retry: {target}')
        base, update, dlc = paths(target)
        validate(base, update)
        if any(not (dlc / r['label']).is_dir() for r in rows if r['kind'] == 'dlc'):
            raise ValueError('Imported DLC directory missing; move cache aside and retry')
        return base, update, dlc
    # Extract to a new sibling only. A failure cannot replace a previous working import.
    temp = Path(tempfile.mkdtemp(prefix='import-', dir=cache))
    try:
        base, update, dlc = paths(temp)
        dlc.mkdir(parents=True)
        for row in rows:
            source = Path(row['path'])
            dest = base if row['kind'] == 'base' else update if row['kind'] == 'update' else dlc / row['label']
            print(f'Importing {row["kind"]}: {source.name}', flush=True)
            install(source, dest)
            stat = source.stat()
            if (stat.st_size, stat.st_mtime_ns) != (row['size'], row['mtime_ns']):
                raise ValueError(f'Package changed during import: {source}')
            if not dest.is_dir():
                raise ValueError(f'Importer did not produce {dest}')
        validate(base, update)
        (temp / 'complete.json').write_text(manifest, encoding='utf-8')
        temp.rename(target)
    finally:
        if temp.exists():
            shutil.rmtree(temp)
    return paths(target)


def import_folder(folder, root, validate, check=False, helper=None):
    helper = helper or helper_path(root)
    if not helper.is_file():
        raise ValueError('Build the native PKG importer first: packaging/windows/native-msvc/Build-NativePkgImporter.ps1')
    rows = discover(folder, lambda p: inspect_helper(helper, p))
    for row in rows:
        print(f'{row["kind"]}: {Path(row["path"]).name} ({row["content_id"]})', flush=True)
    if check:
        print('Package metadata plan only; update version and game executables are checked after extraction.', flush=True)
        return None
    env = {k: v for k, v in os.environ.items() if k.upper() != 'SP_PKG_ONLY'}
    def install(source, dest):
        subprocess.run([str(helper), 'install', str(source), str(dest)], check=True, env=env, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    digest = hashlib.sha256(helper.read_bytes()).hexdigest()
    return prepare(rows, root / 'out/native-pkg/imports', install, validate, digest)

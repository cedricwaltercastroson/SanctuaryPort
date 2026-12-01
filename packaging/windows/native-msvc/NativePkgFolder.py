"""Plan/import owned PKGs through the existing Rust installer; never overwrite inputs."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from PortableData import copy_new_tree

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


def read_manifest(target, schema):
    """Check cache identity and metadata shape; this is not a signature or full asset hash."""
    from PortableData import is_link
    if not target.is_dir() or is_link(target) or not re.fullmatch(r'[0-9a-f]{24}', target.name):
        raise ValueError('Invalid import directory')
    file = target / 'complete.json'
    if not file.is_file() or is_link(file):
        raise ValueError('Missing import completion manifest')
    raw = file.read_text(encoding='utf-8')
    manifest = json.loads(raw)
    if manifest.get('schema') not in ((schema,) if isinstance(schema, int) else schema) or hashlib.sha256(raw.encode()).hexdigest()[:24] != target.name:
        raise ValueError('Import manifest identity mismatch')
    schema = manifest['schema']
    if schema in (1, 3) and not re.fullmatch(r'[0-9a-f]{64}', manifest.get('importer' if schema == 1 else 'legacy_manifest_sha256', '')):
        raise ValueError('Invalid legacy manifest fingerprint')
    rows = manifest['packages']
    if not isinstance(rows, list):
        raise ValueError('Invalid package list')
    seen = set()
    for row in rows:
        kind, label, content_id = row['kind'], row['label'], row['content_id']
        if (kind not in ('base', 'update', 'dlc') or not re.fullmatch(r'[A-Z0-9_]{16}', label)
                or not re.fullmatch(r'[A-Z0-9]{6}-CUSA00242_[0-9]{2}-[A-Z0-9_]{16}', content_id)
                or not content_id.endswith('-' + label) or type(row['size']) is not int or row['size'] < 0):
            raise ValueError('Invalid import package metadata')
        key = (kind, label if kind == 'dlc' else '')
        if key in seen:
            raise ValueError('Duplicate import package')
        seen.add(key)
        if schema == 2 and not re.fullmatch(r'[0-9a-f]{64}', row['sha256']):
            raise ValueError('Invalid package digest')
    if not {('base', ''), ('update', '')} <= seen:
        raise ValueError('Missing base or update package')
    return manifest


def cache_layout(target, rows, validate):
    from PortableData import is_link
    base, update, dlc = paths(target)
    for folder in (base, update):
        if not folder.is_dir() or is_link(folder):
            raise ValueError(f'Invalid imported game directory: {folder}')
    validate(base, update)
    for row in rows:
        if row['kind'] == 'dlc':
            folder = dlc / row['label']
            if not folder.is_dir() or any(is_link(p) for p in (folder, dlc, dlc.parent)):
                raise ValueError('Imported DLC directory missing or linked')
    return base, update, dlc


def completed_import(cache):
    """Offer a single completed portable import; Play still validates game files."""
    if not cache.is_dir():
        return None
    candidates = []
    def check(base, update):
        if not all((p / 'eboot.bin').is_file() for p in (base, update)):
            raise ValueError('Missing imported executable')
    for target in cache.iterdir():
        try:
            manifest = read_manifest(target, (2, 3))
            candidates.append(cache_layout(target, manifest['packages'], check)[0])
        except (OSError, ValueError, TypeError, KeyError, AttributeError):
            continue
    if len(candidates) > 1:
        raise ValueError('Multiple local imports found; select the desired CUSA00242 folder using Browse.')
    return candidates[0] if candidates else None


def legacy_candidates(cache, validate):
    """Inspect old completed imports without requiring the original PKGs."""
    from PortableData import is_link
    if not cache.is_dir() or is_link(cache):
        return []
    candidates = []
    for target in sorted(cache.iterdir()):
        try:
            manifest = read_manifest(target, 1)
            cache_layout(target, manifest['packages'], validate)
            candidates.append(target)
        except (OSError, ValueError, TypeError, KeyError, AttributeError) as error:
            print(f'Legacy import skipped ({target.name}): {error}', flush=True)
    return candidates


def adopt_legacy(old, cache, validate):
    """Copy a validated extracted import, without inventing source-PKG hashes.

    Schema 3 records the old manifest fingerprint and descriptive package IDs,
    not the old absolute paths. It cannot match a newly supplied PKG by hash.
    """
    previous = read_manifest(old, 1)
    rows = [{k: row[k] for k in ('kind', 'label', 'content_id', 'size')}
            for row in previous['packages']]
    cache_layout(old, rows, validate)
    raw = json.dumps({'schema': 3, 'packages': rows,
                      'legacy_manifest_sha256': hashlib.sha256((old / 'complete.json').read_bytes()).hexdigest()}, sort_keys=True)
    cache.mkdir(parents=True, exist_ok=True)
    target = cache / hashlib.sha256(raw.encode()).hexdigest()[:24]
    if target.exists() or target.is_symlink():
        manifest = read_manifest(target, 3)
        if manifest != json.loads(raw):
            raise ValueError('Conflicting migrated import')
        return cache_layout(target, rows, validate)
    with tempfile.TemporaryDirectory(prefix='legacy-adopt-', dir=cache) as stage:
        pending = Path(stage) / 'data'
        copy_new_tree(old, pending)
        cache_layout(pending, rows, validate)
        if read_manifest(old, 1) != previous:
            raise ValueError('Legacy import changed during migration')
        (pending / 'complete.json').write_text(raw, encoding='utf-8', newline='')
        if target.exists() or target.is_symlink():
            raise ValueError('Import destination appeared during migration')
        pending.rename(target)
    print('Game import: migrated completed legacy game; original retained. '
          'Game layout and executable validated, source PKG hashes unavailable.', flush=True)
    return paths(target)


def imported_dlc(base, cache, validate):
    """Restore the selected cache's DLC even when source PKGs are no longer present."""
    if base.parent.parent != cache.resolve() or base.name != TITLE:
        return None
    manifest = read_manifest(base.parent, (2, 3))
    return cache_layout(base.parent, manifest['packages'], validate)[2]


def package_identity(rows):
    # Names are descriptive, not part of the actual source package content.
    return [{k: row[k] for k in ('kind', 'label', 'content_id', 'size', 'sha256')} for row in rows]


def portable_rows(rows):
    result = []
    for row in rows:
        path = Path(row['path'])
        before = path.stat()
        h = hashlib.sha256()
        with path.open('rb') as stream:
            for block in iter(lambda: stream.read(4 * 1024 * 1024), b''):
                h.update(block)
        after = path.stat()
        if (before.st_size, before.st_mtime_ns) != (row['size'], row['mtime_ns']) or (after.st_size, after.st_mtime_ns) != (row['size'], row['mtime_ns']):
            raise ValueError(f'Package changed while verifying: {path}')
        result.append({k: row[k] for k in ('kind', 'label', 'content_id', 'size')} |
                      {'name': path.name, 'sha256': h.hexdigest()})
    return result


def prepare(rows, cache, install, validate, importer_digest, legacy_cache=None):
    # Schema version, not the importer executable path or build hash, defines compatibility.
    # Full package content hashes survive moves and detect same-size modifications.
    print('Game import: verifying source package contents...', flush=True)
    manifest = json.dumps({'schema': 2, 'packages': portable_rows(rows)}, sort_keys=True)
    key = hashlib.sha256(manifest.encode()).hexdigest()[:24]
    cache.mkdir(parents=True, exist_ok=True)
    target = cache / key
    if target.exists():
        if not target.is_dir() or target.is_symlink() or (target / 'complete.json').read_text(encoding='utf-8') != manifest:
            raise ValueError(f'Invalid import cache; move it aside and retry: {target}')
        base, update, dlc = cache_layout(target, rows, validate)
        print(f'Game import: verified cache reused ({target})', flush=True)
        return base, update, dlc
    # A renamed source package still has the same content digest. Reuse its
    # validated existing cache in place (do not make a redundant full copy).
    matches = []
    for existing in sorted(cache.iterdir()):
        try:
            previous = read_manifest(existing, 2)
            if package_identity(previous['packages']) != package_identity(json.loads(manifest)['packages']):
                continue
            matches.append(cache_layout(existing, rows, validate))
        except (OSError, ValueError, TypeError, KeyError, AttributeError):
            continue
    if len(matches) > 1:
        raise ValueError('Multiple matching import caches; choose the intended extracted game folder')
    if matches:
        print(f'Game import: matching package content reused ({matches[0][0].parent})', flush=True)
        return matches[0]
    # Adopt only a self-consistent v1 manifest for the exact same source paths,
    # package IDs, sizes and timestamps. Rebuilding the helper is not itself a
    # reason to discard a completed import. V1 has no recorded content hashes:
    # retain the strict metadata match and validate the game layout/executables.
    if legacy_cache and legacy_cache.is_dir():
        candidates = []
        for old in sorted(legacy_cache.iterdir()):
            try:
                previous = read_manifest(old, 1)
                if previous['packages'] != rows or not re.fullmatch(r'[0-9a-f]{64}', previous['importer']):
                    continue
                cache_layout(old, rows, validate)
                candidates.append(old)
            except (OSError, ValueError, TypeError, KeyError, AttributeError):
                continue
        if len(candidates) > 1:
            raise ValueError('Multiple matching legacy imports; choose the intended extracted game folder')
        if candidates:
            old = candidates[0]
            with tempfile.TemporaryDirectory(prefix='legacy-import-', dir=cache) as stage:
                pending = Path(stage) / 'data'
                copy_new_tree(old, pending)
                cache_layout(pending, rows, validate)
                if json.loads(manifest)['packages'] != portable_rows(rows):
                    raise ValueError('Package contents changed during migration')
                (pending / 'complete.json').write_text(manifest, encoding='utf-8')
                if target.exists() or target.is_symlink():
                    raise ValueError(f'Import destination appeared: {target}')
                pending.rename(target)
            print(f'Game import: legacy metadata matched and game layout validated; copied from {old}. '
                  'Original retained; v1 did not record package content hashes.', flush=True)
            return paths(target)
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
        if json.loads(manifest)['packages'] != portable_rows(rows):
            raise ValueError('Package contents changed during import')
        (temp / 'complete.json').write_text(manifest, encoding='utf-8')
        temp.rename(target)
    finally:
        if temp.exists():
            shutil.rmtree(temp)
    return paths(target)


def import_folder(folder, root, validate, check=False, helper=None, cache=None, legacy_cache=None):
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
    return prepare(rows, cache or root / 'out/native-pkg/imports', install, validate, digest, legacy_cache)

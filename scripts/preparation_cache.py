"""Content-addressed cache for the unpatched prepared image, not per-launch patches."""
import hashlib
import json
import os
from pathlib import Path
import tempfile

OUTPUTS = ('boot.bin', 'boot-libc.bin', 'boot-linked.bin', 'eboot.elf', 'entry.bin',
           'analysis.json', 'libc-link.json', 'link.json')
SCRIPTS = ('prepare.py', 'link_libc.py', 'link_modules.py', 'game_profiles.py',
           'function_starts.py', 'preparation_cache.py')


def digest(path):
    with Path(path).open('rb') as stream:
        h = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
        return h.hexdigest()


def identity(game, scripts, modules, windows):
    from game_profiles import module_path
    files = {'eboot': game / 'eboot.bin', 'sfo': game / 'sce_sys/param.sfo'}
    files.update({'script/' + name: scripts / name for name in SCRIPTS})
    for name in modules:
        path = module_path(game, name)
        if path is None:
            raise ValueError(f'Missing module: {name}')
        files['module/' + name] = path
    return {'schema': 1, 'windows': windows, 'modules': list(modules),
            'inputs': {name: digest(path) for name, path in files.items()}}


def prepare_cached(out, key, build):
    """Revalidate every cached output; regenerate after any mismatch or failed build."""
    manifest = out / 'prepared.json'
    names = OUTPUTS + (('functions.bin',) if key['windows'] else ())
    def outputs():
        return {name: digest(out / name) for name in names}
    try:
        old = json.loads(manifest.read_text(encoding='utf-8'))
        if old == {'key': key, 'outputs': outputs()}:
            return True
    except (OSError, ValueError, TypeError):
        pass
    manifest.unlink(missing_ok=True)
    build()
    result = {'key': key, 'outputs': outputs()}
    with tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', dir=out, delete=False) as f:
        temporary = Path(f.name)
        try:
            json.dump(result, f, sort_keys=True)
        except BaseException:
            f.close()
            temporary.unlink(missing_ok=True)
            raise
    try:
        os.replace(temporary, manifest)
    finally:
        temporary.unlink(missing_ok=True)
    return False

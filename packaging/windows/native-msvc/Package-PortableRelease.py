"""Release-builder only. Stage verified private Python and create an allowlisted ZIP.

The player never downloads or installs a runtime. The builder caches the pinned
CPython archive; no system PATH, registry or global Python changes are made.
"""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import urllib.request
import uuid
import zipfile

VERSION = '3.14.10'
ARCHIVE = f'python-{VERSION}-embed-amd64.zip'
URL = f'https://www.python.org/ftp/python/{VERSION}/{ARCHIVE}'
SHA256 = '90905e64a840557d8c1bc4f5b74db3d7ee85e3ffb217611cac1c7813acea4159'
NATIVE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('stage_python', NATIVE / 'Stage-PortablePython.py')
staging = importlib.util.module_from_spec(spec)
spec.loader.exec_module(staging)
from PortableData import is_link

AMD_DLL = 'amd_fidelityfx_upscaler_vk.dll'
AMD_SHA256 = '4a7e895af6e0b615d40a84d59eb8c2b1054ad91cdd0c739567940270d51bdab7'

# Release assets are explicit; never walk the developer's game or live output.
SCRIPTS = ('content_profile', 'cosmetics', 'd3_cpk', 'd3_glyphs', 'discord_presence',
           'function_starts', 'game_profiles', 'game_update', 'gamepad', 'gen_import_names',
           'graphics_options', 'guest_memory', 'isa_rewrite', 'link_libc', 'link_modules',
           'mods', 'patches', 'preparation_cache', 'prepare', 'save_backup', 'steam_shortcut')
SUPPORT = ('run.py', 'LICENSE', 'patches/Diablo_III.xml',
           'assets/glyphs/d3_xbox.spg', 'assets/glyphs/d3_xbox_prompt.spg',
           'assets/cosmetics/diablo3.json', 'assets/trophies/Diablo_III.json') + tuple(
               f'scripts/{name}.py' for name in SCRIPTS) + tuple(
               f'packaging/windows/native-msvc/{name}.py' for name in
               ('Launch-NativeGame', 'NativePkgFolder', 'PortableData'))
CRT_NAME = re.compile(r'(?:msvcp140(?:_[a-z0-9]+)*|vcruntime140(?:_[a-z0-9]+)*|concrt140|vccorlib140)\.dll', re.I)


def digest(path):
    with Path(path).open('rb') as f:
        h = hashlib.sha256()
        for block in iter(lambda: f.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def fetch(cache):
    cache.mkdir(parents=True, exist_ok=True)
    target = cache / ARCHIVE
    if target.exists():
        if is_link(target) or not target.is_file() or digest(target) != SHA256:
            raise ValueError(f'Pinned Python archive checksum mismatch: {target}; move it aside and retry')
        return target
    print(f'Fetching pinned Windows x64 Python {VERSION} (builder only)', flush=True)
    with tempfile.TemporaryDirectory(prefix='.python-download-', dir=cache) as temp:
        pending = Path(temp) / ARCHIVE
        with urllib.request.urlopen(URL, timeout=90) as response, pending.open('wb') as out:
            total = 0
            for block in iter(lambda: response.read(1024 * 1024), b''):
                total += len(block)
                if total > 32 * 1024 * 1024:
                    raise ValueError('Unexpected Python archive size')
                out.write(block)
        if digest(pending) != SHA256:
            raise ValueError('Downloaded Python archive SHA-256 mismatch')
        if target.exists():
            if digest(target) != SHA256:
                raise ValueError('Conflicting cached Python download')
        else:
            pending.rename(target)
    return target


def flat_files(folder):
    if is_link(folder) or not folder.is_dir():
        raise ValueError(f'Invalid payload directory: {folder}')
    files = {}
    for p in folder.iterdir():
        if is_link(p) or not p.is_file() or p.name.casefold() in files:
            raise ValueError(f'Unexpected payload entry: {p}')
        files[p.name.casefold()] = p
    return files


def same_payload(a, b):
    try:
        left, right = flat_files(a), flat_files(b)
        return left.keys() == right.keys() and all(digest(left[k]) == digest(right[k]) for k in left)
    except (OSError, ValueError):
        return False


def smoke(executable, support=None):
    if os.name != 'nt':
        raise ValueError('The actual portable Python smoke test requires Windows')
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith('PYTHON')}
    env['PATH'] = str(Path(os.environ['SystemRoot']) / 'System32')
    subprocess.run([str(executable), '-I', '-B', '-c',
                    'import ctypes, hashlib, json, ssl, struct, subprocess, xml.etree.ElementTree, zipfile; '
                    f'assert tuple(__import__("sys").version_info[:3]) == {tuple(map(int, VERSION.split(".")))}; '
                    'assert struct.calcsize("P") == 8'], env=env, check=True, timeout=60)
    if support is not None:
        subprocess.run([str(executable), '-I', '-B', str(support / 'packaging/windows/native-msvc/Launch-NativeGame.py'),
                        '--help'], env=env, check=True, timeout=60)


def ensure_python(archive, destination, check=smoke):
    # The candidate is staged in a sibling temporary directory, tested before
    # replacing anything. Unknown previous Python installations are retained.
    if digest(archive) != SHA256:
        raise ValueError('Unverified Python archive')
    with tempfile.TemporaryDirectory(prefix='.python-release-', dir=destination.parent) as temp:
        pending = Path(temp) / 'python'
        staging.stage(archive, pending)
        check(pending / 'python.exe')
        if destination.exists() or destination.is_symlink():
            if same_payload(destination, pending):
                return destination
            if is_link(destination) or not destination.is_dir():
                raise ValueError(f'Invalid existing Python location: {destination}')
            backup = destination.with_name('python.previous-' + uuid.uuid4().hex)
            destination.rename(backup)
            try:
                pending.rename(destination)
            except OSError:
                backup.rename(destination)
                raise
            print(f'Previous Python retained: {backup}', flush=True)
        else:
            pending.rename(destination)
    return destination


def regular(path):
    if not path.is_file() or is_link(path):
        raise ValueError(f'Missing or non-regular release input: {path}')
    return path


def release_files(root, publish, names, crt, python):
    result = {}
    def add(name, path):
        regular(path)
        if name.casefold() in {x.casefold() for x in result}:
            raise ValueError(f'Duplicate release filename: {name}')
        result[name] = path
    for name in names:
        if (not re.fullmatch(r'[A-Za-z0-9_.-]+\.(?:dll|exe)', name, re.I)
                or (name.lower().endswith('.exe') and name.casefold() not in
                    {'launcher.exe', 'nephalemruntime.exe', 'nephalemimporter.exe'})
                or name.casefold() == 'amd_fidelityfx_upscaler_vk.dll'):
            raise ValueError(f'Unexpected native release input: {name}')
        add(name, publish / name)
    if not {'launcher.exe', 'nephalemruntime.exe', 'nephalemimporter.exe', 'sdl3.dll'} <= {n.casefold() for n in result}:
        raise ValueError('Release needs current launcher, runtime, SDL3 and native importer')
    for dll in crt:
        if not CRT_NAME.fullmatch(dll.name):
            raise ValueError(f'Unexpected redistributable CRT file: {dll}')
        if dll.name.casefold() not in {n.casefold() for n in result}:
            add(dll.name, dll)
    if not {'msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll'} <= {n.casefold() for n in result}:
        raise ValueError('Missing app-local x64 MSVC redistributable CRT; install the build-tool redistributable component')
    for name in SUPPORT:
        add('Support/' + name, root / name)
    add('THIRD-PARTY.md', root / 'docs/THIRD-PARTY.md')
    # The pinned SDK v2.4.0 license explicitly lists this signed binary under
    # its permissive terms. Include only the exact locally installed binary.
    amd = publish / AMD_DLL
    if amd.exists() or amd.is_symlink():
        if digest(regular(amd)) != AMD_SHA256:
            raise ValueError('Optional AMD SDK DLL SHA-256 mismatch')
        add(AMD_DLL, amd)
        add('Licenses/AMD-FidelityFX-2.4.0.txt', root / 'docs/licenses/AMD-FidelityFX-2.4.0.txt')
    for p in flat_files(python).values():
        add('python/' + p.name, p)
    return result


def package(root, publish, archive, names, crt, destination, check=smoke):
    python = ensure_python(archive, publish / 'python', check)
    check(python / 'python.exe', publish / 'Support')
    files = release_files(root, publish, names, crt, python)
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.nephalem-release-', dir=destination.parent) as temp:
        pending = Path(temp) / destination.name
        inventory = {name: {'sha256': digest(path), 'bytes': path.stat().st_size}
                     for name, path in files.items()}
        with zipfile.ZipFile(pending, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
            for name, path in sorted(files.items()):
                z.write(path, name)
            z.writestr('RELEASE-MANIFEST.json', json.dumps({'schema': 1, 'files': inventory,
                       'optional_amd_fsr316': AMD_DLL in files}, indent=2, sort_keys=True) + '\n')
            z.writestr('START-HERE.txt', 'Extract the entire archive into a writable folder.\n'
                       'Put your own compatible CUSA00242 game (update 01.47) next to Launcher.exe.\n'
                       'Open Launcher.exe and press Play. Keep UserData, Game and Config when upgrading.\n'
                       'Windows 10/11 x64 and a compatible Vulkan graphics driver are required.\n'
                       'Python and app-local native runtimes are included; no runtime installer is needed.\n'
                       'The optional AMD FSR 3.1.6 provider is included when verified at build time; otherwise the built-in fallback is available.\n'
                       'Local test package; third-party distribution terms must be reviewed before publishing.\n')
        with zipfile.ZipFile(pending) as z:
            if z.testzip() is not None:
                raise ValueError('Release ZIP integrity check failed')
        os.replace(pending, destination)
    print(f'Portable release created: {destination}', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--publish', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--native', nargs='+', required=True)
    parser.add_argument('--crt', nargs='*', type=Path, default=[])
    args = parser.parse_args()
    try:
        package(args.root, args.publish, fetch(args.root / 'out/portable-dependencies'),
                args.native, args.crt, args.output)
    except (OSError, ValueError, subprocess.SubprocessError, zipfile.BadZipFile) as error:
        parser.exit(1, f'Portable release: {error}\n')


if __name__ == '__main__':
    main()

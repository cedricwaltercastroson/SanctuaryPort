#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Stage release SDK files without a package manager or shell build tools."""
import argparse
import importlib.util
from pathlib import Path, PurePosixPath
import re
import shutil
import sys
import zipfile

spec = importlib.util.spec_from_file_location('native_deps', Path(__file__).with_name('Check-NativeDependencies.py'))
deps = importlib.util.module_from_spec(spec)
spec.loader.exec_module(deps)


def copy_checked(src, dst):
    if dst.exists():
        if not dst.is_file() or src.read_bytes() != dst.read_bytes():
            raise ValueError(f'Conflicting SDK file: {dst}')
        return
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dst)


def stage_ffmpeg(source, destination):
    # Check the exact header/lib/DLL layout before copying anything.
    errors = []
    for component in deps.FFMPEG:
        for relative in (f'include/lib{component}/{component}.h', f'lib/{component}.lib'):
            if not (source / relative).is_file():
                errors.append(f'Missing FFmpeg file: {source / relative}')
        if not any(re.fullmatch(rf'{component}(?:-\d+)?\.dll', p.name, re.I) for p in (source / 'bin').glob('*.dll')):
            errors.append(f'Missing FFmpeg {component} DLL')
    dlls = sorted((source / 'bin').glob('*.dll'))
    for dll in dlls:
        if deps.pe_machine(dll) != 0x8664:
            errors.append(f'Not an AMD64 DLL: {dll}')
        if re.match(r'^(libgcc|libstdc\+\+|libwinpthread|libc\+\+|msys-|cygwin)', dll.name, re.I):
            errors.append(f'GNU runtime DLL rejected: {dll}')
    if errors:
        raise ValueError('\n'.join(errors))
    for component in deps.FFMPEG:
        for f in sorted((source / 'include' / f'lib{component}').rglob('*')):
            if f.is_file():
                copy_checked(f, destination / f.relative_to(source))
        f = source / 'lib' / f'{component}.lib'
        copy_checked(f, destination / f.relative_to(source))
    for f in dlls:
        copy_checked(f, destination / 'bin' / f.name)


def stage_boost(archive, destination):
    # Only the header tree from the official release archive; no bootstrap/b2.
    with zipfile.ZipFile(archive) as z:
        members = []
        seen = set()
        for entry in z.infolist():
            path = PurePosixPath(entry.filename)
            if len(path.parts) < 3 or path.parts[:2] != ('boost_1_92_0', 'boost') or entry.is_dir():
                continue
            if any(part in ('..', '.') or ':' in part or '\\' in part for part in path.parts):
                raise ValueError(f'Invalid Boost archive member: {entry.filename}')
            relative = Path(*path.parts[1:])
            key = str(relative).casefold()
            if key in seen:
                raise ValueError(f'Duplicate Boost header: {relative}')
            seen.add(key)
            members.append((entry, relative))
        if not any(str(p).replace('\\', '/') == 'boost/version.hpp' for _, p in members):
            raise ValueError('Expected official Boost 1.92.0 release ZIP with boost/version.hpp')
        for entry, relative in members:
            target = destination / 'include' / relative
            data = z.read(entry)
            if target.exists():
                if target.read_bytes() != data:
                    raise ValueError(f'Conflicting Boost header: {target}')
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=['ffmpeg', 'boost'])
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    try:
        if args.kind == 'ffmpeg':
            stage_ffmpeg(args.source.resolve(), args.destination.resolve())
        else:
            stage_boost(args.source.resolve(), args.destination.resolve())
    except (OSError, ValueError, zipfile.BadZipFile) as exc:
        print(str(exc), file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())

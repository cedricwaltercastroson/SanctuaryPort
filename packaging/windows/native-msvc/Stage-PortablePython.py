"""Builder-only: stage a trusted official Windows x64 CPython embeddable ZIP.

No downloads, installation or system PATH changes. Existing python/ is preserved.
"""
import argparse
from pathlib import Path
import re
import stat
import struct
import tempfile
import zipfile


def stage(archive, destination):
    destination = Path(destination)
    if destination.exists() or destination.is_symlink():
        raise ValueError(f'Portable Python already exists; move it aside before updating: {destination}')
    with zipfile.ZipFile(archive) as z:
        members = z.infolist()
        names = {item.filename.casefold() for item in members}
        if len(names) != len(members) or any(not re.fullmatch(r'[A-Za-z0-9_.-]+', item.filename) or
            item.filename in ('.', '..') or stat.S_ISLNK(item.external_attr >> 16) for item in members):
            raise ValueError('Expected a flat Windows embeddable Python ZIP')
        versions = [name for name in names if re.fullmatch(r'python3\d{2}\._pth', name)]
        if len(versions) != 1:
            raise ValueError('Expected CPython 3.10+ embeddable distribution')
        version = versions[0].removesuffix('._pth')
        if not {'python.exe', version + '.zip', version + '.dll', 'license.txt'} <= names:
            raise ValueError('Incomplete CPython embeddable distribution')
        exe = z.read(next(item for item in members if item.filename.casefold() == 'python.exe'))
        if len(exe) < 64 or exe[:2] != b'MZ':
            raise ValueError('Invalid python.exe')
        offset = struct.unpack_from('<I', exe, 60)[0]
        if exe[offset:offset+6] != b'PE\0\0\x64\x86':
            raise ValueError('Expected Windows x64 python.exe')
        destination.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix='.python-stage-', dir=destination.parent) as tmp:
            pending = Path(tmp) / 'python'
            pending.mkdir()
            for item in members:
                # Standard Windows CPython archives have flat regular-file entries.
                (pending / item.filename).write_bytes(z.read(item))
            pth = next(p for p in pending.iterdir() if p.name.casefold() == versions[0])
            pth.write_text(f'{version}.zip\n.\n../Support\n../Support/scripts\n'
                           '../Support/packaging/windows/native-msvc\n', encoding='ascii')
            if destination.exists() or destination.is_symlink():
                raise ValueError(f'Destination appeared: {destination}')
            pending.rename(destination)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--destination', type=Path,
                        default=Path(__file__).resolve().parents[3] / 'x64/Release/python')
    args = parser.parse_args()
    try:
        stage(args.archive, args.destination)
    except (ValueError, OSError, zipfile.BadZipFile) as error:
        parser.exit(1, f'{error}\n')
    print(f'Portable Python staged: {args.destination}')

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Install the pinned official AMD Vulkan DLL from a locally supplied SDK 2.4.0 archive."""
import argparse
import hashlib
from pathlib import Path
import tempfile
import zipfile

DLL_NAME = 'amd_fidelityfx_upscaler_vk.dll'
MEMBER = 'FidelityFX-SDK-2.4.0/Kits/FidelityFX/signedbin/' + DLL_NAME
SHA256 = '4a7e895af6e0b615d40a84d59eb8c2b1054ad91cdd0c739567940270d51bdab7'
SIZE = 36135696


def install(archive: Path, destination: Path) -> Path:
    if not (destination / 'NephalemRuntime.exe').is_file():
        raise ValueError('Build NEPHALEM Release first; NephalemRuntime.exe not found.')
    with zipfile.ZipFile(archive) as sdk:
        entry = sdk.getinfo(MEMBER)
        if entry.file_size != SIZE:
            raise ValueError('Unexpected DLL size; SDK 2.4.0 required.')
        with tempfile.NamedTemporaryFile(dir=destination, prefix='.fsr316-', suffix='.tmp', delete=False) as out:
            temporary = Path(out.name)
            try:
                digest = hashlib.sha256()
                with sdk.open(entry) as stream:
                    for chunk in iter(lambda: stream.read(1024 * 1024), b''):
                        digest.update(chunk)
                        out.write(chunk)
                if digest.hexdigest() != SHA256:
                    raise ValueError('SDK DLL SHA-256 mismatch; existing DLL unchanged.')
                out.close()
                target = destination / DLL_NAME
                temporary.replace(target)
                return target
            finally:
                out.close()
                temporary.unlink(missing_ok=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[3]
    try:
        installed = install(args.archive, root / 'x64' / 'Release')
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
        parser.exit(1, f'FSR 3.1.6 installation failed: {error}\n')
    print(f'Installed verified SDK 2.4.0 Vulkan DLL: {installed}')

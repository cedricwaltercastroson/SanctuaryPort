#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Check explicit SDK layout before starting a large native build; not an ABI proof."""
import argparse
from pathlib import Path
import re
import struct
import sys

FFMPEG = ('avcodec', 'avformat', 'avutil', 'swscale', 'swresample')


def pe_machine(path):
    with path.open('rb') as f:
        if f.read(2) != b'MZ':
            return None
        f.seek(0x3c)
        offset = f.read(4)
        if len(offset) != 4:
            return None
        f.seek(struct.unpack('<I', offset)[0])
        signature = f.read(6)
        return struct.unpack('<H', signature[4:])[0] if len(signature) == 6 and signature[:4] == b'PE\0\0' else None


def check(prefix, sdk, *, renderer=False, media=False, redzone=False, debug=False):
    errors = []
    inc = prefix / 'include'
    lib = prefix / ('debug/lib' if debug else 'lib')
    bin_dir = prefix / ('debug/bin' if debug else 'bin')
    def require(path):
        if not path.is_file():
            errors.append(f'Missing: {path}')
    def require_dll(component):
        # vcpkg's FFmpeg DLL names carry the ABI major; SDL can be SDL3.dll or SDL3d.dll.
        matches = [p for p in bin_dir.glob('*.dll') if re.fullmatch(rf'{component}(?:-\d+|d)?\.dll', p.name, re.I)]
        if not matches:
            errors.append(f'Missing dynamic {component} DLL in {bin_dir}')
        for p in matches:
            if pe_machine(p) != 0x8664:
                errors.append(f'Not an AMD64 PE DLL: {p}')
    if redzone or renderer:
        require(inc / 'Zydis/Zydis.h')
    if media or renderer:
        require(inc / 'SDL3/SDL.h')
        require_dll('SDL3')
        components = FFMPEG if renderer else ('avcodec', 'avutil', 'swscale')
        for component in components:
            require(inc / f'lib{component}/{component}.h')
            require(lib / f'{component}.lib')
            require_dll(component)
    if renderer:
        for header in ('fmt/format.h', 'boost/version.hpp', 'boost/asio/io_context.hpp',
                       'boost/container/flat_map.hpp', 'boost/icl/interval_map.hpp',
                       'boost/intrusive/list.hpp', 'boost/pool/pool.hpp',
                       'boost/container_hash/hash.hpp', 'boost/preprocessor/stringize.hpp',
                       'tsl/robin_map.h', 'xxhash.h'):
            require(inc / header)
        if not any((inc / p).is_file() for p in ('vk_mem_alloc.h', 'vma/vk_mem_alloc.h')):
            errors.append(f'Missing VulkanMemoryAllocator header in {inc}')
        if sdk is None:
            errors.append('Vulkan SDK not specified')
        else:
            for path in ('Include/vulkan/vulkan.h', 'Lib/vulkan-1.lib', 'Bin/glslangValidator.exe'):
                require(sdk / path)
    return errors


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--prefix', required=True, type=Path)
    p.add_argument('--vulkan-sdk', type=Path)
    for name in ('renderer', 'media', 'redzone', 'debug'):
        p.add_argument('--' + name, action='store_true')
    args = p.parse_args()
    try:
        errors = check(args.prefix, args.vulkan_sdk, renderer=args.renderer, media=args.media,
                       redzone=args.redzone, debug=args.debug)
    except OSError as exc:
        errors = [str(exc)]
    if errors:
        print('Native dependency layout check failed:\n' + '\n'.join(errors), file=sys.stderr)
        return 1
    print('Native SDK layout check passed; CMake package discovery and MSVC linking are still required.')
    return 0


if __name__ == '__main__':
    sys.exit(main())

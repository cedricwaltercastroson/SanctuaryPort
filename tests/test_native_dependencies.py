"""Native dependency layout fixtures; no real third-party binary or Windows build."""
import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / 'packaging/windows/native-msvc'
spec = importlib.util.spec_from_file_location('native_deps', NATIVE / 'Check-NativeDependencies.py')
deps = importlib.util.module_from_spec(spec)
spec.loader.exec_module(deps)


class NativeDependencies(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.prefix = Path(tmp.name) / 'prefix with spaces'
        self.sdk = Path(tmp.name) / 'Vulkan SDK'

    def put(self, root, relative, content=b'fixture'):
        p = root / relative
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(content)
        return p

    def dll(self, name, machine=0x8664):
        image = bytearray(128)
        image[:2] = b'MZ'
        struct.pack_into('<I', image, 0x3c, 64)
        image[64:68] = b'PE\0\0'
        struct.pack_into('<H', image, 68, machine)
        return self.put(self.prefix, 'bin/' + name, image)

    def full_fixture(self):
        for h in ('Zydis/Zydis.h', 'SDL3/SDL.h', 'fmt/format.h', 'boost/version.hpp',
                  'boost/asio/io_context.hpp', 'boost/container/flat_map.hpp', 'boost/icl/interval_map.hpp',
                  'boost/intrusive/list.hpp', 'boost/pool/pool.hpp', 'boost/container_hash/hash.hpp',
                  'boost/preprocessor/stringize.hpp', 'tsl/robin_map.h', 'xxhash.h', 'vma/vk_mem_alloc.h'):
            self.put(self.prefix, 'include/' + h)
        self.dll('SDL3.dll')
        for c in deps.FFMPEG:
            self.put(self.prefix, f'include/lib{c}/{c}.h')
            self.put(self.prefix, f'lib/{c}.lib')
            self.dll(c + '-99.dll')
        for p in ('Include/vulkan/vulkan.h', 'Lib/vulkan-1.lib', 'Bin/glslangValidator.exe'):
            self.put(self.sdk, p)

    def test_full_layout(self):
        self.full_fixture()
        self.assertEqual(deps.check(self.prefix, self.sdk, renderer=True), [])

    def test_missing_dependencies_aggregated(self):
        errors = deps.check(self.prefix, None, renderer=True)
        self.assertTrue(any('Zydis' in e for e in errors))
        self.assertTrue(any('avformat.lib' in e for e in errors))
        self.assertIn('Vulkan SDK not specified', errors)

    def test_reject_wrong_arch_and_invalid_pe(self):
        self.full_fixture()
        self.dll('avcodec-99.dll', 0x14c)
        self.put(self.prefix, 'bin/SDL3.dll', b'bad')
        errors = deps.check(self.prefix, self.sdk, renderer=True)
        self.assertEqual(sum('Not an AMD64 PE DLL' in e for e in errors), 2)

    def test_redzone_only_needs_no_media_or_sdk(self):
        self.put(self.prefix, 'include/Zydis/Zydis.h')
        self.assertEqual(deps.check(self.prefix, None, redzone=True), [])

    def test_manifest_and_restore_contract(self):
        manifest = json.loads((NATIVE / 'vcpkg.json').read_text())
        names = [d if isinstance(d, str) else d['name'] for d in manifest['dependencies']]
        for name in ('fmt', 'robin-map', 'xxhash', 'sdl3', 'zydis', 'vulkan-memory-allocator', 'ffmpeg', 'boost-config'):
            self.assertIn(name, names)
        ffmpeg = next(d for d in manifest['dependencies'] if isinstance(d, dict) and d['name'] == 'ffmpeg')
        self.assertEqual(set(ffmpeg['features']), {'avcodec', 'avformat', 'swresample', 'swscale'})
        restore = (NATIVE / 'Restore-NativeDependencies.ps1').read_text()
        self.assertIn("'--only-binarycaching'", restore)
        self.assertIn("'--triplet=x64-windows'", restore)
        self.assertIn("'--binarysource=clear'", restore)
        self.assertNotIn('integrate install', restore)
        build = (NATIVE / 'Build-Native.ps1').read_text()
        self.assertIn('Check-NativeDependencies.py', build)
        self.assertIn("@('--fresh')", build)


if __name__ == '__main__':
    unittest.main()

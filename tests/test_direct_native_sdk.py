"""Direct SDK staging and dependency build contract tests (not Windows builds)."""
import importlib.util
from pathlib import Path
import struct
import tempfile
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / 'packaging/windows/native-msvc'
spec = importlib.util.spec_from_file_location('direct_sdk', NATIVE / 'Prepare-DirectSdk.py')
sdk = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sdk)


class DirectSdk(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.source = Path(tmp.name) / 'external sdk'
        self.dest = Path(tmp.name) / 'project sdk'

    def put(self, relative, data=b'fixture'):
        path = self.source / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def dll(self, name, machine=0x8664):
        image = bytearray(128)
        image[:2] = b'MZ'
        struct.pack_into('<I', image, 0x3c, 64)
        image[64:68] = b'PE\0\0'
        struct.pack_into('<H', image, 68, machine)
        return self.put('bin/' + name, image)

    def fixture(self):
        for c in sdk.deps.FFMPEG:
            self.put(f'include/lib{c}/{c}.h')
            self.put(f'lib/{c}.lib')
            self.dll(f'{c}-99.dll')
        self.dll('dependency.dll')

    def test_stage_repeat_and_collision(self):
        self.fixture()
        sdk.stage_ffmpeg(self.source, self.dest)
        self.assertTrue((self.dest / 'bin/dependency.dll').is_file())
        self.assertTrue((self.dest / 'lib/avcodec.lib').is_file())
        sdk.stage_ffmpeg(self.source, self.dest)
        self.put('lib/avcodec.lib', b'different')
        with self.assertRaisesRegex(ValueError, 'Conflicting SDK file'):
            sdk.stage_ffmpeg(self.source, self.dest)

    def test_missing_and_wrong_arch_rejected_before_copy(self):
        self.fixture()
        (self.source / 'lib/avcodec.lib').unlink()
        self.dll('avformat-99.dll', 0x14c)
        with self.assertRaises(ValueError) as error:
            sdk.stage_ffmpeg(self.source, self.dest)
        self.assertIn('Missing FFmpeg file', str(error.exception))
        self.assertIn('Not an AMD64 DLL', str(error.exception))
        self.assertFalse(self.dest.exists())

    def test_gnu_runtime_rejected(self):
        self.fixture()
        self.dll('libwinpthread-1.dll')
        with self.assertRaisesRegex(ValueError, 'GNU runtime DLL rejected'):
            sdk.stage_ffmpeg(self.source, self.dest)
        self.assertFalse(self.dest.exists())

    def test_boost_extract_header_tree_only(self):
        archive = self.put('boost.zip')
        with zipfile.ZipFile(archive, 'w') as z:
            z.writestr('boost_1_92_0/boost/version.hpp', '#define BOOST_VERSION 109200')
            z.writestr('boost_1_92_0/boost/asio/io_context.hpp', 'fixture')
            z.writestr('boost_1_92_0/bootstrap.bat', 'not executed')
        sdk.stage_boost(archive, self.dest)
        sdk.stage_boost(archive, self.dest)
        self.assertTrue((self.dest / 'include/boost/version.hpp').is_file())
        self.assertFalse((self.dest / 'bootstrap.bat').exists())

    def test_boost_reject_traversal(self):
        archive = self.put('boost.zip')
        with zipfile.ZipFile(archive, 'w') as z:
            z.writestr('boost_1_92_0/boost/version.hpp', 'fixture')
            z.writestr('boost_1_92_0/boost/../../escape', 'bad')
        with self.assertRaisesRegex(ValueError, 'Invalid Boost archive member'):
            sdk.stage_boost(archive, self.dest)
        self.assertFalse(self.dest.exists())

    def test_build_contract(self):
        script = (NATIVE / 'Build-DirectNativeDependencies.ps1').read_text()
        self.assertIn("'Visual Studio 18 2026', '-A', 'x64'", script)
        self.assertIn('Require-NativeCompiler.cmake', script)
        self.assertIn("'--install'", script)
        self.assertIn('ZYAN_SYSTEM_ZYCORE=OFF', script)
        self.assertNotIn('vcpkg.exe', script)
        self.assertNotIn('bash.exe', script)
        self.assertIn('--only-binarycaching', (NATIVE / 'Restore-NativeDependencies.ps1').read_text())


if __name__ == '__main__':
    unittest.main()

import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / 'packaging/windows/native-msvc'
sys.path.insert(0, str(NATIVE))
spec = importlib.util.spec_from_file_location('package_release', NATIVE / 'Package-PortableRelease.py')
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)


class PortableReleaseTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.publish = self.root / 'Release folder'
        self.publish.mkdir()
        self.archive = self.root / release.ARCHIVE
        self.exe = bytearray(80)
        self.exe[:2] = b'MZ'
        struct.pack_into('<I', self.exe, 60, 64)
        self.exe[64:70] = b'PE\0\0\x64\x86'
        with zipfile.ZipFile(self.archive, 'w') as z:
            for name, data in [('python.exe', self.exe), ('python314.dll', b'dll'),
                               ('python314.zip', b'stdlib'), ('python314._pth', b'old'),
                               ('LICENSE.txt', b'license')]:
                z.writestr(name, bytes(data))
        digest = hashlib.sha256(self.archive.read_bytes()).hexdigest()
        mocked = patch.object(release, 'SHA256', digest)
        mocked.start()
        self.addCleanup(mocked.stop)
        self.native = ['Launcher.exe', 'NephalemRuntime.exe', 'NephalemImporter.exe', 'SDL3.dll']
        for name in self.native:
            (self.publish / name).write_text(name)
        self.crt = []
        for name in ['msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll']:
            p = self.root / name
            p.write_text(name)
            self.crt.append(p)
        for name in release.SUPPORT + ('docs/THIRD-PARTY.md',):
            p = self.root / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(name)
        (self.publish / 'Support').mkdir()
        self.output = self.root / 'dist' / 'release.zip'
        self.calls = []

    def check(self, executable, support=None):
        self.assertEqual(executable.read_bytes(), self.exe)
        self.calls.append((executable, support))

    def build(self):
        release.package(self.root, self.publish, self.archive, self.native, self.crt,
                        self.output, self.check)

    def test_clean_archive_and_repeat_build(self):
        for name in ('CUSA00242/eboot.bin', 'UserData/savedata/character.dat',
                     'Game/Imports/secret.pkg', 'Logs/log.txt', 'Config/Controls.ini',
                     'Cache/boot.bin', 'sanctuary.ini', 'NephalemRuntime.pdb',
                     'Support/scripts/private.py'):
            p = self.publish / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text('personal fixture')
        self.build()
        self.build()
        with zipfile.ZipFile(self.output) as z:
            expected = set(self.native) | {p.name for p in self.crt} | {
                'Support/' + name for name in release.SUPPORT} | {
                'THIRD-PARTY.md', 'START-HERE.txt', 'RELEASE-MANIFEST.json', 'python/python.exe', 'python/python314.dll',
                'python/python314.zip', 'python/python314._pth', 'python/LICENSE.txt'}
            self.assertEqual(set(z.namelist()), expected)
            self.assertIsNone(z.testzip())
            self.assertIn(b'../Support/scripts', z.read('python/python314._pth'))
        self.assertTrue((self.publish / 'UserData/savedata/character.dat').exists())
        self.assertFalse(list(self.publish.glob('python.previous-*')))
        self.assertEqual(len(self.calls), 4)

    def test_verified_optional_amd_included_with_notice(self):
        dll = self.publish / release.AMD_DLL
        dll.write_bytes(b'AMD test fixture')
        notice = self.root / 'docs/licenses/AMD-FidelityFX-2.4.0.txt'
        notice.parent.mkdir(parents=True)
        notice.write_text('fixture license')
        with patch.object(release, 'AMD_SHA256', release.digest(dll)):
            self.build()
        with zipfile.ZipFile(self.output) as z:
            self.assertEqual(z.read(release.AMD_DLL), dll.read_bytes())
            self.assertEqual(z.read('Licenses/AMD-FidelityFX-2.4.0.txt'), b'fixture license')
            inventory = json.loads(z.read('RELEASE-MANIFEST.json'))
            self.assertTrue(inventory['optional_amd_fsr316'])
            self.assertEqual(inventory['files'][release.AMD_DLL]['sha256'], release.digest(dll))

    def test_tampered_amd_rejected(self):
        (self.publish / release.AMD_DLL).write_bytes(b'wrong provider')
        with self.assertRaisesRegex(ValueError, 'AMD SDK DLL SHA-256 mismatch'):
            self.build()
        self.assertFalse(self.output.exists())

    def test_preserves_previous_python(self):
        old = self.publish / 'python'
        old.mkdir()
        (old / 'python.exe').write_bytes(b'prior')
        self.build()
        backups = list(self.publish.glob('python.previous-*'))
        self.assertEqual(len(backups), 1)
        self.assertEqual((backups[0] / 'python.exe').read_bytes(), b'prior')
        self.assertEqual((old / 'python.exe').read_bytes(), self.exe)

    def test_invalid_download_and_failed_smoke_leave_old_runtime(self):
        old = self.publish / 'python'
        old.mkdir()
        (old / 'python.exe').write_bytes(b'prior')
        with patch.object(release, 'SHA256', '0' * 64):
            with self.assertRaises(ValueError):
                self.build()
        def fail(*args):
            raise ValueError('smoke failed')
        with self.assertRaises(ValueError):
            release.ensure_python(self.archive, old, fail)
        self.assertEqual((old / 'python.exe').read_bytes(), b'prior')
        self.assertFalse(self.output.exists())

    def test_cached_archive_no_network_and_rejects_tampering(self):
        with patch.object(release.urllib.request, 'urlopen', side_effect=AssertionError('network')):
            self.assertEqual(release.fetch(self.root), self.archive)
            self.archive.write_bytes(b'changed')
            with self.assertRaises(ValueError):
                release.fetch(self.root)

    def test_missing_importer_or_crt_cannot_emit_complete_zip(self):
        self.native.remove('NephalemImporter.exe')
        with self.assertRaisesRegex(ValueError, 'native importer'):
            self.build()
        self.native.append('NephalemImporter.exe')
        self.crt.pop()
        with self.assertRaisesRegex(ValueError, 'redistributable CRT'):
            self.build()
        self.assertFalse(self.output.exists())

    def test_publish_invokes_packaging_for_release_only(self):
        cmake = (NATIVE / 'Publish-NativeRuntime.cmake').read_text()
        self.assertIn('CONFIG STREQUAL "Release" AND DEFINED PORTABLE_PYTHON', cmake)
        self.assertIn('Package-PortableRelease.py', cmake)
        self.assertIn('dist/NEPHALEM_v0.8.79_Windows_x64.zip', cmake)
        self.assertIn('--native ${portable_names} --crt ${PORTABLE_CRT}', cmake)


if __name__ == '__main__':
    unittest.main()

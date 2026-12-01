import sys
from pathlib import Path
import tempfile
import unittest
import importlib.util
import struct
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'scripts'), str(ROOT / 'packaging/windows/native-msvc')]
from PortableData import user_data, copy_new_tree
from preparation_cache import prepare_cached, OUTPUTS
import NativePkgFolder as pkg


class Portability(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.exe = self.root / 'moved folder'
        self.exe.mkdir()
        self.old = self.root / 'dev/out/msvc-game/test-user'

    def test_save_copy_preserves_source_and_active_progress(self):
        self.old.mkdir(parents=True)
        (self.old / 'save').write_bytes(b'old progress')
        target = user_data(self.exe, self.root / 'dev')
        self.assertEqual((target / 'save').read_bytes(), b'old progress')
        (target / 'save').write_bytes(b'new progress')
        self.assertEqual(user_data(self.exe, self.root / 'dev'), target)
        self.assertEqual((target / 'save').read_bytes(), b'new progress')
        self.assertEqual((self.old / 'save').read_bytes(), b'old progress')
        with self.assertRaises(ValueError):
            copy_new_tree(self.old, target)

    def test_multiple_legacy_sources_rejected(self):
        self.old.mkdir(parents=True)
        (self.exe / 'Support/out/msvc-game/test-user').mkdir(parents=True)
        with self.assertRaises(ValueError):
            user_data(self.exe, self.root / 'dev')
        self.assertFalse((self.exe / 'UserData').exists())

    def test_prepared_cache_validation(self):
        out = self.exe / 'Cache'
        out.mkdir()
        calls = []
        def build():
            calls.append(1)
            for name in OUTPUTS + ('functions.bin',):
                (out / name).write_bytes(name.encode())
        key = {'windows': True, 'inputs': {'eboot': 'one'}}
        self.assertFalse(prepare_cached(out, key, build))
        self.assertTrue(prepare_cached(out, key, build))
        (out / 'boot-linked.bin').write_bytes(b'corrupt')
        self.assertFalse(prepare_cached(out, key, build))
        key['inputs']['eboot'] = 'two'
        self.assertFalse(prepare_cached(out, key, build))
        self.assertEqual(len(calls), 3)
        (out / 'boot.bin').unlink()
        def failed():
            raise RuntimeError('failed preparation')
        with self.assertRaises(RuntimeError):
            prepare_cached(out, key, failed)
        self.assertFalse((out / 'prepared.json').exists())

    def test_stage_local_python_layout(self):
        spec = importlib.util.spec_from_file_location('stage', ROOT / 'packaging/windows/native-msvc/Stage-PortablePython.py')
        staging = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(staging)
        archive = self.root / 'embed.zip'
        exe = bytearray(80)
        exe[:2] = b'MZ'
        struct.pack_into('<I', exe, 60, 64)
        exe[64:70] = b'PE\0\0\x64\x86'
        with zipfile.ZipFile(archive, 'w') as z:
            for name, data in [('python.exe', exe), ('python312.dll', b'dll'),
                               ('python312.zip', b'stdlib'), ('python312._pth', b'old'),
                               ('LICENSE.txt', b'license')]:
                z.writestr(name, bytes(data))
        target = self.exe / 'python'
        staging.stage(archive, target)
        self.assertIn('../Support/scripts', (target / 'python312._pth').read_text())
        self.assertEqual((target / 'python.exe').read_bytes(), exe)
        with self.assertRaises(ValueError):
            staging.stage(archive, target)

    def test_import_identity_survives_move_and_importer_rebuild(self):
        source = self.root / 'original'
        source.mkdir()
        rows = []
        for name, kind in [('base.pkg', 'base'), ('update.pkg', 'update')]:
            path = source / name
            path.write_bytes(name.encode())
            rows.append(dict(path=str(path), kind=kind, label='BASEGAME00000000',
                             content_id='UP0002-CUSA00242_00-BASEGAME00000000',
                             size=path.stat().st_size, mtime_ns=path.stat().st_mtime_ns))
        calls = []
        def install(path, dest):
            calls.append(path.name)
            dest.mkdir()
            (dest / 'eboot.bin').write_bytes(path.read_bytes())
        def validate(base, update):
            assert (base / 'eboot.bin').is_file() and (update / 'eboot.bin').is_file()
        cache = self.exe / 'Game/Imports'
        first = pkg.prepare(rows, cache, install, validate, 'old-helper')
        moved = self.root / 'moved source'
        source.rename(moved)
        for row in rows:
            p = moved / Path(row['path']).name
            row.update(path=str(p), mtime_ns=p.stat().st_mtime_ns)
        self.assertEqual(pkg.prepare(rows, cache, install, validate, 'new-helper'), first)
        self.assertEqual(calls, ['base.pkg', 'update.pkg'])
        self.assertEqual(pkg.completed_import(cache), first[0])
        (first[1] / 'eboot.bin').unlink()
        self.assertIsNone(pkg.completed_import(cache))


if __name__ == '__main__':
    unittest.main()

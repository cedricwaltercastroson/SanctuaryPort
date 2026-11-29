import sys
from pathlib import Path
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'packaging/windows/native-msvc'))
import NativePkgFolder as pkg


class FolderTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.folder = self.root / 'CUSA00242'
        self.folder.mkdir()
        self.cache = self.root / 'cache'
        self.info = {}
        self.calls = []
        for file, kind, label in [('z.pkg', 'base', 'BASEGAME00000000'), ('a.PKG', 'update', 'BASEGAME00000000'), ('m.pkg', 'dlc', 'NECROMANCER00000')]:
            path = self.folder / file
            path.write_bytes(file.encode())
            self.info[path] = (kind, pkg.TITLE, label, 'UP0002-CUSA00242_00-' + label)

    def discover(self):
        return pkg.discover(self.folder, self.info.__getitem__)

    def install(self, source, dest):
        self.calls.append(source.name)
        dest.mkdir(parents=True)
        (dest / 'marker').write_bytes(source.read_bytes())

    def validate(self, base, update):
        if not (base / 'marker').is_file() or not (update / 'marker').is_file():
            raise ValueError('incomplete game')

    def test_order_and_cache_reuse(self):
        rows = self.discover()
        self.assertEqual([r['kind'] for r in rows], ['base', 'update', 'dlc'])
        initial = pkg.prepare(rows, self.cache, self.install, self.validate, 'helper')
        self.assertEqual(self.calls, ['z.pkg', 'a.PKG', 'm.pkg'])
        self.assertEqual(initial, pkg.prepare(rows, self.cache, self.install, self.validate, 'helper'))
        self.assertEqual(len(self.calls), 3)
        self.assertTrue((initial[2] / 'NECROMANCER00000/marker').is_file())
        self.assertEqual((self.folder / 'z.pkg').read_bytes(), b'z.pkg')

    def test_changed_package_creates_new_cache(self):
        first = pkg.prepare(self.discover(), self.cache, self.install, self.validate, 'helper')
        (self.folder / 'a.PKG').write_bytes(b'new patch')
        second = pkg.prepare(self.discover(), self.cache, self.install, self.validate, 'helper')
        self.assertNotEqual(first, second)
        self.assertEqual((first[1] / 'marker').read_bytes(), b'a.PKG')
        self.assertEqual((second[1] / 'marker').read_bytes(), b'new patch')

    def test_failed_import_does_not_publish(self):
        def fail(source, dest):
            self.install(source, dest)
            raise ValueError('test failure')
        with self.assertRaises(ValueError):
            pkg.prepare(self.discover(), self.cache, fail, self.validate, 'helper')
        self.assertEqual(list(self.cache.iterdir()), [])
        self.assertEqual((self.folder / 'z.pkg').read_bytes(), b'z.pkg')

    def test_wrong_title_and_bad_label(self):
        file = self.folder / 'm.pkg'
        self.info[file] = ('dlc', 'CUSA00243', 'NECROMANCER00000', 'UP0002-CUSA00243_00-NECROMANCER00000')
        with self.assertRaises(ValueError): self.discover()
        self.info[file] = ('dlc', pkg.TITLE, '../escape', 'UP0002-CUSA00242_00-../escape')
        with self.assertRaises(ValueError): self.discover()

    def test_missing_update(self):
        (self.folder / 'a.PKG').unlink()
        with self.assertRaises(ValueError): self.discover()

    def test_duplicate_base(self):
        p = self.folder / 'another.pkg'
        p.write_bytes(b'base')
        self.info[p] = self.info[self.folder / 'z.pkg']
        with self.assertRaises(ValueError): self.discover()

    def test_existing_cache_incomplete_fails_closed(self):
        rows = self.discover()
        target = pkg.prepare(rows, self.cache, self.install, self.validate, 'helper')
        (target[0] / 'marker').unlink()
        with self.assertRaises(ValueError):
            pkg.prepare(rows, self.cache, self.install, self.validate, 'helper')
        self.assertEqual(len(self.calls), 3)


if __name__ == '__main__': unittest.main()

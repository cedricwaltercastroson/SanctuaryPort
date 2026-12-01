import sys
import hashlib
import json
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


    def test_renamed_packages_reuse_content_and_keep_dlc(self):
        rows = self.discover()
        first = pkg.prepare(rows, self.cache, self.install, self.validate, 'helper')
        for row in rows:
            original = Path(row['path'])
            renamed = original.with_name('renamed-' + original.name)
            original.rename(renamed)
            row.update(path=str(renamed), mtime_ns=renamed.stat().st_mtime_ns)
        self.assertEqual(pkg.prepare(rows, self.cache, self.install, self.validate, 'new-helper'), first)
        self.assertEqual(len(self.calls), 3)
        self.assertEqual(pkg.imported_dlc(first[0], self.cache, self.validate), first[2])
        self.assertIsNone(pkg.imported_dlc(self.folder, self.cache, self.validate))

    def test_legacy_manifest_can_be_migrated_after_helper_rebuild(self):
        rows = self.discover()
        legacy = self.root / 'legacy'
        raw = json.dumps({'schema': 1, 'importer': 'a' * 64, 'packages': rows}, sort_keys=True)
        target = legacy / hashlib.sha256(raw.encode()).hexdigest()[:24]
        base, update, dlc = pkg.paths(target)
        for row in rows:
            dest = base if row['kind'] == 'base' else update if row['kind'] == 'update' else dlc / row['label']
            self.install(Path(row['path']), dest)
        (target / 'complete.json').write_text(raw)
        self.calls.clear()
        copied = pkg.prepare(rows, self.cache, self.install, self.validate, 'b' * 64, legacy)
        self.assertEqual(self.calls, [])
        self.assertEqual((target / 'complete.json').read_text(), raw)
        self.assertEqual((copied[0] / 'marker').read_bytes(), (base / 'marker').read_bytes())
        self.assertEqual(pkg.read_manifest(copied[0].parent, 2)['schema'], 2)

    def legacy_fixture(self):
        rows = self.discover()
        old = self.root / 'legacy'
        raw = json.dumps({'schema': 1, 'importer': 'a' * 64, 'packages': rows}, sort_keys=True)
        target = old / hashlib.sha256(raw.encode()).hexdigest()[:24]
        base, update, dlc = pkg.paths(target)
        for row in rows:
            dest = base if row['kind'] == 'base' else update if row['kind'] == 'update' else dlc / row['label']
            self.install(Path(row['path']), dest)
        for folder in (base, update):
            (folder / 'eboot.bin').write_bytes(b'fixture')
        (target / 'complete.json').write_text(raw)
        return target, raw

    def test_source_free_legacy_adoption_and_reuse(self):
        old, raw = self.legacy_fixture()
        for path in self.folder.iterdir():
            path.unlink()
        self.calls.clear()
        self.assertEqual(pkg.legacy_candidates(old.parent, self.validate), [old])
        migrated = pkg.adopt_legacy(old, self.cache, self.validate)
        self.assertEqual(pkg.adopt_legacy(old, self.cache, self.validate), migrated)
        self.assertEqual(pkg.completed_import(self.cache), migrated[0])
        self.assertEqual(pkg.imported_dlc(migrated[0], self.cache, self.validate), migrated[2])
        manifest = pkg.read_manifest(migrated[0].parent, 3)
        self.assertTrue(all('path' not in row and 'sha256' not in row for row in manifest['packages']))
        self.assertEqual((old / 'complete.json').read_text(), raw)
        self.assertEqual(self.calls, [])
        self.assertTrue((migrated[2] / 'NECROMANCER00000/marker').is_file())

    def test_invalid_legacy_import_cannot_migrate(self):
        old, _ = self.legacy_fixture()
        (pkg.paths(old)[1] / 'marker').unlink()
        self.assertEqual(pkg.legacy_candidates(old.parent, self.validate), [])
        with self.assertRaises(ValueError):
            pkg.adopt_legacy(old, self.cache, self.validate)
        self.assertFalse(self.cache.exists())

    def test_legacy_manifest_tamper_rejected(self):
        old, raw = self.legacy_fixture()
        (old / 'complete.json').write_text(raw + ' ')
        self.assertEqual(pkg.legacy_candidates(old.parent, self.validate), [])
        with self.assertRaises(ValueError):
            pkg.adopt_legacy(old, self.cache, self.validate)
        self.assertFalse(self.cache.exists())

    def test_manifest_identity_checked_for_cached_dlc(self):
        first = pkg.prepare(self.discover(), self.cache, self.install, self.validate, 'helper')
        complete = first[0].parent / 'complete.json'
        complete.write_text(complete.read_text() + ' ')
        with self.assertRaisesRegex(ValueError, 'identity mismatch'):
            pkg.imported_dlc(first[0], self.cache, self.validate)

if __name__ == '__main__': unittest.main()

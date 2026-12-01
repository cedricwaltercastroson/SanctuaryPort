"""Host tests of archive invalidation and the scoped Visual Studio clean hook."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / 'packaging/windows/native-msvc'
ZIP = 'NEPHALEM_v0.8.79_Windows_x64.zip'


class ReleaseLifecycleTest(unittest.TestCase):
    def test_msbuild_clean_is_scoped_to_current_release(self):
        xml = ET.parse(ROOT / 'Directory.Build.targets').getroot()
        self.assertEqual(xml.findtext('./PropertyGroup/NephalemPortableReleaseZip'),
                         '$(MSBuildThisFileDirectory)dist\\' + ZIP)
        target = xml.find('./Target')
        self.assertEqual(target.get('BeforeTargets'), 'Clean;CoreClean')
        self.assertEqual(target.get('Condition'),
                         "'$(MSBuildProjectName)' == 'nephalem-native-stage' And "
                         "'$(MSBuildProjectExtension)' == '.vcxproj' And "
                         "'$(Configuration)|$(Platform)' == 'Release|x64'")
        self.assertEqual(target.find('Delete').attrib,
                         {'Files': '$(NephalemPortableReleaseZip)', 'TreatErrorsAsWarnings': 'false'})
        self.assertEqual(target.find('Error').get('Condition'), "Exists('$(NephalemPortableReleaseZip)')")
        self.assertEqual(len(list(xml.iter('Delete'))), 1)
        self.assertIn('dist/' + ZIP, (NATIVE / 'Publish-NativeRuntime.cmake').read_text())

    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix='nephalem lifecycle ')
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.archive = self.root / 'dist' / ZIP
        self.archive.parent.mkdir()
        self.archive.write_bytes(b'old release')
        self.keep = [self.root / p for p in ('dist/NEPHALEM_v0.8.75_Windows_x64.zip',
                     'dist/custom.zip', 'x64/Release/UserData/savedata/save.dat',
                     'x64/Release/Game/Imports/complete.json', 'x64/Release/sanctuary.ini',
                     'out/portable-dependencies/python.zip')]
        for path in self.keep:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b'keep')

    def stage(self, config='Release', python='builder-python'):
        cmake = shutil.which('cmake')
        if not cmake:
            self.skipTest('CMake not available')
        # Deliberately omit PROBE: staging must invalidate old output before
        # reporting a missing build input, without affecting unrelated files.
        result = subprocess.run([cmake, f'-DCONFIG={config}', f'-DNEPHALEM_ROOT={self.root}',
                                 f'-DPORTABLE_PYTHON={python}', '-P',
                                 str(NATIVE / 'Stage-NativeRuntime.cmake')],
                                capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        for path in self.keep:
            self.assertEqual(path.read_bytes(), b'keep')
        return result.stdout + result.stderr

    def test_failed_release_staging_invalidates_only_current_archive(self):
        output = self.stage()
        self.assertIn('Removed previous portable release', output)
        self.assertIn('Missing PROBE', output)
        self.assertFalse(self.archive.exists())

    def test_debug_does_not_invalidate_release(self):
        self.assertIn('Missing PROBE', self.stage(config='Debug'))
        self.assertEqual(self.archive.read_bytes(), b'old release')

    def test_nonpackaging_stage_does_not_invalidate_release(self):
        self.assertIn('Missing PROBE', self.stage(python=''))
        self.assertEqual(self.archive.read_bytes(), b'old release')

    def test_missing_archive_is_harmless(self):
        self.archive.unlink()
        self.assertIn('Missing PROBE', self.stage())
        self.assertFalse(self.archive.exists())

    def test_directory_at_archive_path_is_rejected_not_deleted(self):
        self.archive.unlink()
        self.archive.mkdir()
        data = self.archive / 'data'
        data.write_bytes(b'keep')
        self.assertIn('Expected a generated ZIP, not a directory', self.stage())
        self.assertEqual(data.read_bytes(), b'keep')


if __name__ == '__main__':
    unittest.main()

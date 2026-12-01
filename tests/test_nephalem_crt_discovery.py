from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RESOLVER = ROOT / 'packaging/windows/native-msvc/Resolve-PortableCRT.cmake'
CRT = ('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll')

@unittest.skipUnless(shutil.which('cmake'), 'CMake is required')
class CRTDiscoveryTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name) / 'Program Files' / 'Visual Studio' / '18' / 'Community'
        self.tool = self.root / 'VC/Tools/MSVC/14.52.37025/bin/HostX64/x64/dumpbin.exe'
        self.tool.parent.mkdir(parents=True)
        self.tool.touch()
        self.redist = self.root / 'VC/Redist/MSVC'
        self.script = Path(tmp.name) / 'check.cmake'
        self.script.write_text(f'cmake_minimum_required(VERSION 3.24)\ninclude("{RESOLVER.as_posix()}")\nnephalem_resolve_portable_crt("{self.tool.as_posix()}" crt)\nmessage(STATUS "CRT_RESULT=${{crt}}")\n')

    def create(self, version, arch='x64', files=CRT):
        dest = self.redist / version / arch / 'Microsoft.VC145.CRT'
        dest.mkdir(parents=True)
        for name in files:
            (dest / name).write_bytes(b'fixture')
        return dest

    def run_script(self):
        return subprocess.run(['cmake', '-P', str(self.script)], capture_output=True, text=True)

    def test_selects_newest_complete_x64(self):
        self.create('14.9.1')
        selected = self.create('14.52.10', files=CRT + ('msvcp140_1.dll',))
        self.create('14.52.100', files=CRT[:2])
        self.create('14.53.1', arch='x86')
        result = self.run_script()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(str(selected), result.stdout)
        self.assertIn('msvcp140_1.dll', result.stdout)
        self.assertNotIn('14.52.100', result.stdout)

    def test_incomplete_or_wrong_arch_fails(self):
        self.create('14.52.100', files=CRT[:2])
        self.create('14.53.1', arch='x86')
        result = self.run_script()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('No complete app-local x64 MSVC CRT', result.stderr)

if __name__ == '__main__':
    unittest.main()

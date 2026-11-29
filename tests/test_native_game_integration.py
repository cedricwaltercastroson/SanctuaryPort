"""Source/build graph contracts; not a Windows compile or game test."""
from pathlib import Path
import os
import re
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import run


class NativeGameIntegration(unittest.TestCase):
    def test_all_production_runtime_sources_are_in_graph(self):
        cmake = (ROOT / 'packaging/windows/native-msvc/CMakeLists.txt').read_text()
        for source in (ROOT / 'src').glob('runtime*.c'):
            self.assertIn('${ROOT}/src/' + source.name, cmake, source.name)
        link = re.search(r'target_link_libraries\(nephalem-runtime PRIVATE ([^)]+)\)', cmake).group(1)
        for target in ('nephalem-native-runtime-integrated', 'nephalem-native-loader', 'nephalem-native-redzone', 'nephalemgpu'):
            self.assertIn(target, link)
        self.assertNotIn('fixture', link)
        self.assertIn('/STACK:16777216,16777216', cmake)
        self.assertIn('/HIGHENTROPYVA:NO', cmake)

    def test_native_does_not_add_legacy_dll_search_path(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(run, 'WINDOWS', True):
            root = Path(tmp)
            legacy = root / 'clang64/bin'
            legacy.mkdir(parents=True)
            probe = root / 'native/sanctuary-probe.exe'
            env = {'PATH': 'original', 'MSYS2_ROOT': str(root), 'SANCTUARY_NATIVE_MSVC': '1'}
            run.configure_windows_probe_environment(probe, env)
            self.assertEqual(env['PATH'], 'original')
            env.pop('SANCTUARY_NATIVE_MSVC')
            run.configure_windows_probe_environment(probe, env)
            self.assertEqual(env['PATH'], str(legacy) + os.pathsep + 'original')

    def test_stage_fails_without_explicit_prefix(self):
        import shutil
        if not shutil.which('cmake'):
            self.skipTest('cmake unavailable')
        result = subprocess.run(['cmake', '-DPROBE=placeholder', '-DATRAC9=placeholder', '-P',
            str(ROOT / 'packaging/windows/native-msvc/Stage-NativeRuntime.cmake')], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('Missing PREFIX', result.stderr)


if __name__ == '__main__':
    unittest.main()

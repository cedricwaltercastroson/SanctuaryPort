"""Native build retirement checks (source contracts, not Windows compilation)."""
from pathlib import Path
import unittest

NATIVE = Path(__file__).resolve().parents[1] / 'packaging/windows/native-msvc'

class ProductionCleanup(unittest.TestCase):
    def test_legacy_targets_removed(self):
        cmake = (NATIVE / 'CMakeLists.txt').read_text()
        self.assertNotIn('add_custom_target(sanctuary-launcher-msvc', cmake)
        self.assertNotIn('add_executable(sanctuary-play', cmake)
        self.assertIn('add_executable(nephalem-launcher', cmake)
        self.assertIn('if(SANC_NATIVE_LAUNCHER)', cmake)
        for name in ('Build-Clang64-Game.sh', 'Prepare-Fsr.sh'):
            self.assertFalse((NATIVE / name).exists())
            self.assertNotIn(name, cmake)
        self.assertIn('Prepare-Fsr.py', cmake)

    def test_production_target_branding(self):
        import re
        root = NATIVE.parents[2]
        native = (NATIVE / 'CMakeLists.txt').read_text()
        gpu = (root / 'gpu/CMakeLists.txt').read_text()
        preflight = (NATIVE.parent / 'msvc-preflight/CMakeLists.txt').read_text()
        self.assertIn('project(NephalemNative LANGUAGES', native)
        self.assertIn('set(NEPHALEM_GPU_TARGET nephalemgpu)', gpu)
        self.assertIn('set(NEPHALEM_GPU_TARGET sanctuarygpu)', gpu)
        self.assertIn('add_library(${NEPHALEM_GPU_TARGET}', gpu)
        declared = set(re.findall(r'(?:add_library|add_executable|add_custom_target)\((nephalem-[\w-]+)', native + gpu + preflight))
        referenced = set(re.findall(r'\bnephalem-native-[\w-]+', native + gpu + preflight))
        self.assertFalse(referenced - declared)
        self.assertIn('OUTPUT_NAME sanc-native-atrac9', native)
        self.assertIn('OUTPUT_NAME NephalemRuntime', native)
        self.assertNotIn('add_executable(sanctuary-probe', native)
        self.assertNotIn('add_custom_target(sanctuary-native-stage', native)

    def test_retired_settings_are_not_propagated(self):
        build = (NATIVE / 'Build-Native.ps1').read_text()
        generate = (NATIVE / 'Create-VisualStudioSolution.ps1').read_text()
        for script in (build, generate):
            self.assertIn('-DSANC_NATIVE_LAUNCHER=OFF', script)
            self.assertIn('-DSANC_ENABLE_CLANG64_GAME=OFF', script)
        self.assertNotIn("@('SANC_NATIVE_LAUNCHER'", generate)
        self.assertIn('if ($BuildLauncher) { throw', build)
        self.assertIn('if ($GameBackend -eq \'Clang64\') { throw', build)

if __name__ == '__main__':
    unittest.main()

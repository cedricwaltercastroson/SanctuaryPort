"""Exercise Windows shell orchestration with fake toolchain executables (not a PE/game test)."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(os.name == 'posix' and shutil.which('bash'), 'POSIX orchestration fixtures')
class WindowsBuildWorkflow(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix='sanctuary build ')
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name) / 'repo with spaces'
        self.root.mkdir()
        self.msys = Path(self.tmp.name) / 'msys64'
        self.bin = self.msys / 'clang64/bin'
        self.bin.mkdir(parents=True)
        (self.msys / 'usr/bin').mkdir(parents=True)
        self.game = self.root / 'out/native game'
        self.dist = self.root / 'out/hybrid package'
        self.fsr = self.root / 'out/fsr source'
        self.env = os.environ.copy()
        for k in list(self.env):
            if k.startswith('SANCTUARY_'):
                self.env.pop(k)
        self.env.update(MSYS2_ROOT=str(self.msys), PATH=str(self.bin)+os.pathsep+os.environ['PATH'],
                        SANCTUARY_WINDOWS_BUILD_DIR=str(self.game), SANCTUARY_FSR_SOURCE_DIR=str(self.fsr))
        for f in ('build.sh', 'msys2-env.sh', 'packaging/windows/package.sh'):
            self.put(f, (ROOT / f).read_text())
        for f in ('gpu/third_party/fsr-vulkan/CMakeLists.txt', 'gpu/third_party/imgui/imgui.h',
                  'gpu/third_party/xbyak/xbyak/xbyak.h', 'out/fsr source/CMakeLists.txt'):
            self.put(f, '# fixture')
        for f in ('launcher/sanctuaryport.png', 'launcher/sanctuary.png', 'launcher/sanctuary.ico',
                  'launcher/Cinzel-Black.ttf', 'launcher/OFL-Cinzel.txt', 'launcher-rust/assets/OFL-AlegreyaSC.txt',
                  'launcher-rust/assets/OFL-AlegreyaSans.txt', 'assets/glyphs/glyph.png', 'assets/trophies/trophy.png',
                  'assets/cosmetics/cosmetic.png', 'scripts/test.py', 'patches/test.xml', 'run.py', 'LICENSE',
                  'README.md', 'COMO_JOGAR.md', 'packaging/windows/README-Windows.txt', 'recomplauncher.json'):
            self.put(f, 'fixture')
        self.put('packaging/windows/fetch_python.py', "import sys\nfrom pathlib import Path\np=Path(sys.argv[2]); p.mkdir(parents=True); (p/'python.exe').write_text('python fixture')\n")
        self.put('out/launcher.exe', 'native launcher')
        self.put('out/play.exe', 'native shortcut')
        self.put('dist/SanctuaryPort-windows/user/savedata/keep.dat', 'original save')
        self.put('dist/SanctuaryPort-windows.zip', 'original archive')
        self.tool('uname', 'echo MINGW64_NT-10.0')
        self.tool('clang', 'echo x86_64-w64-windows-gnu')
        self.tool('pkg-config', 'exit 0')
        self.tool('git', 'echo "Unexpected Git invocation" >&2; exit 91')
        self.tool('cmake', '''
set -eu
found=0
while [[ $# -gt 0 ]]; do
  if [[ $1 == -B ]]; then shift; mkdir -p "$1"; printf '%s\\n' "$1" > "$1/configured"; fi
  if [[ $1 == "-DSANCTUARY_FSR_SOURCE_DIR=$SANCTUARY_FSR_SOURCE_DIR" ]]; then found=1; fi
  shift
done
[[ $found == 1 ]]
''')
        self.tool('ninja', '''
set -eu
[[ $1 == -C ]]; dir=$2
[[ -f $dir/configured ]]
[[ ${FAIL_NINJA:-0} != 1 ]] || exit 7
shift 2
for f in "$@"; do printf '%s\\n' "$f" > "$dir/$f.exe"; done
''')
        self.tool('llvm-strip', '''
set -eu
if [[ $1 == --strip-debug ]]; then shift; fi
[[ $1 == -o ]]; cp "$3" "$2"
''')
        self.tool('llvm-objdump', '''
set -eu
[[ $1 == -p ]]; [[ ${FAIL_OBJDUMP:-0} != 1 ]] || exit 8
case "$(basename "$2")" in
sanctuary-probe.exe|sanctuary-gpu-capabilities.exe) echo 'DLL Name: SDL3.dll';;
SDL3.dll) echo 'DLL Name: helper.dll';;
esac
''')
        self.tool('cargo', 'mkdir -p target/release; echo upstream launcher > target/release/sanctuaryport-launcher.exe')
        (self.bin / 'SDL3.dll').write_text('SDL fixture')
        (self.bin / 'helper.dll').write_text('transitive fixture')

    def put(self, path, content):
        p = self.root / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(content, encoding='utf-8', newline='\n')

    def tool(self, name, body):
        p = self.bin / name
        p.write_text('#!/bin/bash\n'+body+'\n', encoding='utf-8', newline='\n')
        p.chmod(0o755)

    def run_script(self, script, env=None, ok=True):
        result = subprocess.run(['bash', str(self.root / script)], cwd=self.root,
                                env=env or self.env, capture_output=True, text=True)
        self.assertEqual(result.returncode == 0, ok, result.stdout+'\n'+result.stderr)
        return result

    def package_env(self):
        return dict(self.env, SANCTUARY_WINDOWS_PACKAGE_OUTPUT=str(self.dist),
                    SANCTUARY_WINDOWS_LAUNCHER=str(self.root/'out/launcher.exe'),
                    SANCTUARY_WINDOWS_PLAY_EXE=str(self.root/'out/play.exe'),
                    SANCTUARY_WINDOWS_BACKEND_LABEL='CLANG64 runtime; MSVC launcher')

    def test_build_uses_isolated_output_and_fsr(self):
        self.run_script('build.sh')
        self.assertTrue((self.game/'sanctuary-probe.exe').is_file())
        self.assertFalse((self.root/'out/sanctuary-probe.exe').exists())
        self.assertFalse((self.root/'out/gpu').exists())

    def test_build_failure_is_not_reported_as_success(self):
        self.run_script('build.sh', dict(self.env, FAIL_NINJA='1'), ok=False)
        self.assertFalse((self.game/'sanctuary-probe.exe').exists())

    def test_hybrid_package_native_exes_dlls_and_save_isolation(self):
        self.run_script('build.sh')
        self.run_script('packaging/windows/package.sh', self.package_env())
        with zipfile.ZipFile(self.dist/'SanctuaryPort-windows.zip') as z:
            p='SanctuaryPort-windows/'
            self.assertEqual(z.read(p+'SanctuaryPort.exe'), b'native launcher')
            self.assertEqual(z.read(p+'Play SanctuaryPort.exe'), b'native shortcut')
            self.assertIn(p+'bin/sanctuary-probe.exe', z.namelist())
            self.assertIn(p+'bin/SDL3.dll', z.namelist())
            self.assertIn(p+'bin/helper.dll', z.namelist())
            self.assertIn(p+'BUILD-BACKEND.txt', z.namelist())
            self.assertFalse(any('/user/' in x for x in z.namelist()))
        self.assertEqual((self.root/'dist/SanctuaryPort-windows/user/savedata/keep.dat').read_text(), 'original save')
        self.assertEqual((self.root/'dist/SanctuaryPort-windows.zip').read_text(), 'original archive')
        self.assertFalse(list(self.dist.glob('.stage.*')))

    def test_reject_forbidden_files_without_overwriting_previous_archive(self):
        self.run_script('build.sh')
        self.run_script('packaging/windows/package.sh', self.package_env())
        archive=self.dist/'SanctuaryPort-windows.zip'
        previous=archive.read_bytes()
        self.put('patches/forbidden.pkg', 'not allowed')
        self.run_script('packaging/windows/package.sh', self.package_env(), ok=False)
        self.assertEqual(archive.read_bytes(), previous)
        self.assertFalse(list(self.dist.glob('.stage.*')))

    def test_missing_launcher_or_invalid_import_scan_fails(self):
        self.run_script('build.sh')
        self.run_script('packaging/windows/package.sh', dict(self.package_env(), SANCTUARY_WINDOWS_LAUNCHER='missing'), ok=False)
        self.run_script('packaging/windows/package.sh', dict(self.package_env(), FAIL_OBJDUMP='1'), ok=False)
        self.assertFalse((self.dist/'SanctuaryPort-windows.zip').exists())

    def test_default_package_keeps_existing_save(self):
        env=dict(self.env, SANCTUARY_WINDOWS_BUILD_DIR='out')
        self.run_script('build.sh', env)
        self.run_script('packaging/windows/package.sh', env)
        self.assertEqual((self.root/'dist/SanctuaryPort-windows/user/savedata/keep.dat').read_text(), 'original save')
        with zipfile.ZipFile(self.root/'dist/SanctuaryPort-windows.zip') as z:
            self.assertIn('SanctuaryPort-windows/bin/sanctuary-probe.exe', z.namelist())
            self.assertNotIn('SanctuaryPort-windows/BUILD-BACKEND.txt', z.namelist())


if __name__ == '__main__':
    unittest.main()

import importlib.util
from pathlib import Path
import shutil
import subprocess
import tempfile
import sys
import unittest
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / 'packaging/windows/native-msvc'
sys.path.insert(0, str(NATIVE))
spec = importlib.util.spec_from_file_location('launch', NATIVE / 'Launch-NativeGame.py')
launch = importlib.util.module_from_spec(spec)
spec.loader.exec_module(launch)


class LaunchTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.base = self.root / 'game folder'
        self.update = self.root / 'update folder'
        self.versions = {}
        for folder, version in [(self.base, '01.00'), (self.update, '01.47')]:
            (folder / 'sce_sys').mkdir(parents=True)
            (folder / 'sce_sys/param.sfo').write_bytes(b'fixture')
            (folder / 'eboot.bin').write_bytes(b'fixture')
            self.versions[folder] = {'TITLE_ID': 'CUSA00242', 'APP_VER': version}
        (self.base / 'sce_module').mkdir()
        (self.base / 'sce_module/libc.prx').write_bytes(b'fixture')

    def sfo(self, path):
        return self.versions[path.parent.parent]

    def test_merged(self):
        self.versions[self.base]['APP_VER'] = '01.47'
        self.assertEqual(launch.check_dump(self.base, None, self.sfo), (self.base, None))

    def test_update(self):
        self.assertEqual(launch.check_dump(self.base, self.update, self.sfo), (self.base, self.update))

    def test_wrong_version_or_title(self):
        with self.assertRaises(ValueError):
            launch.check_dump(self.base, None, self.sfo)
        self.versions[self.update]['TITLE_ID'] = 'CUSA00243'
        with self.assertRaises(ValueError):
            launch.check_dump(self.base, self.update, self.sfo)

    def test_missing_libc(self):
        (self.base / 'sce_module/libc.prx').unlink()
        with self.assertRaises(ValueError):
            launch.check_dump(self.base, self.update, self.sfo)

    def test_environment(self):
        env = launch.launch_environment(self.base, self.update, self.root / 'probe.exe', self.root,
                                       {'PATH': 'keep', 'SANCTUARY_USER_DIR': 'old', 'SANCTUARY_APP0_LOWER': 'old'})
        self.assertEqual(env['PATH'], 'keep')
        self.assertEqual(env['SANCTUARY_USER_DIR'], str(self.root / 'UserData'))
        self.assertNotIn('SANCTUARY_APP0_LOWER', env)
        self.assertEqual(env['SANCTUARY_UPDATE_VIEW'], '1')
        self.assertEqual(env['SANCTUARY_NATIVE_MSVC'], '1')
        self.assertEqual(env['SANCTUARY_CONFIG'], str(self.root / 'sanctuary.ini'))

    def test_log_mode_is_explicit_and_defaults_off(self):
        args = (self.base, self.update, self.root / 'probe.exe', self.root,
                {'SANCTUARY_LOG_MODE': '1', 'SANCTUARY_GPU_LOG': 'trace', 'SANCTUARY_FRAME_STATS': '1'})
        off = launch.launch_environment(*args)
        self.assertEqual(off['SANCTUARY_LOG_MODE'], '0')
        self.assertEqual(off['SANCTUARY_GPU_LOG'], 'off')
        self.assertNotIn('SANCTUARY_FRAME_STATS', off)
        on = launch.launch_environment(*args, log_mode=True)
        self.assertEqual(on['SANCTUARY_LOG_MODE'], '1')
        self.assertEqual(on['SANCTUARY_GPU_LOG'], 'warning')

    def test_portable_detection_priority(self):
        probe = self.root / 'portable' / 'NephalemRuntime.exe'
        probe.parent.mkdir()
        repo_game = self.root / 'CUSA00242'
        repo_game.mkdir()
        (repo_game / 'base.pkg').touch()
        self.assertEqual(launch.detect_game(probe, self.root), repo_game)
        (probe.parent / 'base.PKG').touch()
        self.assertEqual(launch.detect_game(probe, self.root), probe.parent)
        local = probe.parent / 'CUSA00242'
        local.mkdir()
        self.assertEqual(launch.detect_game(probe, self.root), probe.parent)
        (local / 'eboot.bin').touch()
        self.assertEqual(launch.detect_game(probe, self.root), local)

    def test_source_free_legacy_detection(self):
        import hashlib, json
        probe = self.root / 'portable' / 'NephalemRuntime.exe'
        probe.parent.mkdir()
        old = self.root / 'out/native-pkg/imports'
        rows = [dict(kind=k, label='BASEGAME00000000', content_id='UP0002-CUSA00242_00-BASEGAME00000000',
                     size=123, path='old.pkg', mtime_ns=1) for k in ('base', 'update')]
        raw = json.dumps({'schema': 1, 'importer': 'a'*64, 'packages': rows}, sort_keys=True)
        target = old / hashlib.sha256(raw.encode()).hexdigest()[:24]
        for name in ('CUSA00242', 'CUSA00242-UPDATE'):
            folder = target / name
            folder.mkdir(parents=True)
            (folder / 'eboot.bin').write_bytes(b'fixture')
        (target / 'complete.json').write_text(raw)
        def validate(base, update):
            if not all((folder / 'eboot.bin').is_file() for folder in (base, update)):
                raise ValueError('missing executable')
        self.assertEqual(launch.detect_game(probe, self.root, validate), target / 'CUSA00242')
        self.assertFalse((probe.parent / 'Game').exists())  # detection is read-only
        raw2 = raw.replace('a'*64, 'b'*64)
        duplicate = old / hashlib.sha256(raw2.encode()).hexdigest()[:24]
        shutil.copytree(target, duplicate)
        (duplicate / 'complete.json').write_text(raw2)
        with self.assertRaisesRegex(ValueError, 'Multiple legacy imports'):
            launch.detect_game(probe, self.root, validate)
        (duplicate / 'CUSA00242/eboot.bin').unlink()
        self.assertEqual(launch.detect_game(probe, self.root, validate), target / 'CUSA00242')

    def test_keyboard_preset(self):
        bindings = dict(item.split('=') for item in launch.KEYBOARD_PRESET.split(','))
        self.assertEqual(bindings['cross'], 'Mouse Left|Space')
        self.assertEqual(bindings['square'], 'Mouse Right|E')
        self.assertEqual(bindings['options'], 'Escape|Return')
        self.assertNotIn('move_up', bindings)  # preserve WASD defaults
        keys = [key for value in bindings.values() for key in value.split('|')]
        self.assertEqual(len(keys), len(set(keys)))

    def test_custom_controls_environment(self):
        args = SimpleNamespace(keyboard_preset=False, key_map='cross=Space',
                               disable_controller=True, controller_only=False)
        env = {}
        launch.apply_input_options(env, args)
        self.assertEqual(env, {'SANCTUARY_KEY_MAP': 'cross=Space', 'SANCTUARY_DISABLE_GAMEPAD': '1'})
        args.controller_only = True
        with self.assertRaises(ValueError):
            launch.apply_input_options({}, args)
        args.disable_controller = False
        launch.apply_input_options(env := {}, args)
        self.assertEqual(env, {'SANCTUARY_KEY_MAP': 'cross=Space', 'SANCTUARY_DISABLE_KEYBOARD': '1'})
        args.controller_only = False
        args.key_map = None
        args.keyboard_preset = True
        launch.apply_input_options(env := {}, args)
        self.assertEqual(env, {'SANCTUARY_KEY_MAP': launch.KEYBOARD_PRESET})

    @unittest.skipUnless(shutil.which('cmake'), 'CMake unavailable')
    def test_stage_missing_runtime_precedes_pe_scan(self):
        runtime = self.root / 'x64/Release/NephalemRuntime.exe'
        runtime.parent.mkdir(parents=True)
        atrac = self.root / 'sanc-native-atrac9.dll'
        atrac.write_bytes(b'fixture')
        result = subprocess.run(['cmake', f'-DPROBE={runtime}', f'-DATRAC9={atrac}',
                                 f'-DPREFIX={self.root}', '-DDUMPBIN=not-a-real-tool',
                                 '-DCONFIG=Release', '-P', str(NATIVE / 'Stage-NativeRuntime.cmake')],
                                capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('Native build output missing (PROBE)', result.stderr)
        self.assertFalse((runtime.parent / atrac.name).exists())
        self.assertNotIn('Failed to run dumpbin', result.stderr)

    @unittest.skipUnless(shutil.which('cmake'), 'CMake unavailable')
    def test_nephalem_publish(self):
        dest = self.root / 'x64/Release'
        dest.mkdir(parents=True)
        marker = 'NEPHALEM_RUNTIME_UPSTREAM_0860'
        runtime = dest / 'NephalemRuntime.exe'
        launcher = dest / 'Launcher.exe'
        files = {'PROBE': runtime, 'ATRAC9': self.root / 'sanc-native-atrac9.dll',
                 'PLAY': launcher, 'IMPORTER': self.root / 'sanctuary-native-pkg.exe',
                 'resolved': self.root / 'SDL3.dll'}
        for path in files.values():
            path.write_bytes(path.name.encode())
        runtime.write_bytes(b'MZ\x00' + marker.encode())
        (dest / 'NephalemRuntime.pdb').write_bytes(b'debug symbols')
        for name in ('run.py', 'LICENSE'):
            (self.root / name).write_text(name)
        for name in ('scripts', 'assets', 'patches'):
            (self.root / name).mkdir()
            (self.root / name / 'fixture').touch()
        (dest / 'owned.pkg').write_bytes(b'original')
        (dest / 'Config').mkdir()
        (dest / 'Config/Controls.ini').write_bytes(b'user controls')
        script = self.root / 'publish.cmake'
        lines = ['cmake_minimum_required(VERSION 3.24)']
        lines += [f'set({key} "{path.as_posix()}")' for key, path in files.items()]
        lines += [f'set(PUBLISH "{dest.as_posix()}")', f'set(NEPHALEM_ROOT "{self.root.as_posix()}")',
                  f'set(RUNTIME_MARKER "{marker}")',
                  f'include("{(NATIVE / "Publish-NativeRuntime.cmake").as_posix()}")']
        script.write_text('\n'.join(lines))
        command = ['cmake', '-P', str(script)]
        result = subprocess.run(command, check=True, capture_output=True, text=True)
        self.assertIn('Verified runtime build marker:', result.stdout)
        self.assertIn('Verified runtime:', result.stdout)
        self.assertIn('Verified launcher:', result.stdout)
        self.assertEqual(runtime.read_bytes(), b'MZ\x00' + marker.encode())
        self.assertEqual((dest / 'NephalemRuntime.pdb').read_bytes(), b'debug symbols')
        self.assertEqual((dest / 'NephalemImporter.exe').read_bytes(), b'sanctuary-native-pkg.exe')
        self.assertTrue((dest / 'Support/packaging/windows/native-msvc/Launch-NativeGame.py').is_file())
        self.assertTrue((dest / 'Support/scripts/fixture').is_file())
        self.assertEqual((dest / 'owned.pkg').read_bytes(), b'original')
        self.assertEqual((dest / 'Config/Controls.ini').read_bytes(), b'user controls')
        self.assertFalse((dest / 'sanctuary-probe.exe').exists())
        self.assertFalse((dest / 'Play-DiabloIII.cmd').exists())
        # Subsequent publishing must preserve directly linked fresh outputs.
        launcher.write_bytes(b'new dark launcher')
        runtime.write_bytes(b'new runtime ' + marker.encode())
        subprocess.run(command, check=True, capture_output=True)
        self.assertEqual(launcher.read_bytes(), b'new dark launcher')
        self.assertEqual(runtime.read_bytes(), b'new runtime ' + marker.encode())
        # Optional AMD DLL: absent is permitted; an unverified file is never accepted.
        amd = dest / 'amd_fidelityfx_upscaler_vk.dll'
        amd.write_bytes(b'not the pinned SDK DLL')
        result = subprocess.run(command, capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('FSR 3.1.6 DLL SHA256 mismatch', result.stderr)
        self.assertEqual(amd.read_bytes(), b'not the pinned SDK DLL')
        amd.unlink()
        # Opt-in positive check with the original vendor binary (not redistributed).
        import os
        sdk_dll = os.environ.get('NEPHALEM_TEST_FSR316_DLL')
        if sdk_dll:
            shutil.copyfile(sdk_dll, amd)
            original = amd.read_bytes()
            for _ in range(2):
                result = subprocess.run(command, check=True, capture_output=True, text=True)
                self.assertIn('Verified optional FSR 3.1.6 DLL:', result.stdout)
                self.assertEqual(amd.read_bytes(), original)
            stale = dest / 'stale.dll'
            stale.write_bytes(b'unrelated')
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn('Unexpected DLL in publish directory', result.stderr)
            self.assertEqual(amd.read_bytes(), original)
            stale.unlink()
            amd.unlink()
        subprocess.run(command, check=True, capture_output=True)
        # A stale binary at the right path must fail, not silently pass.
        runtime.write_bytes(b'old runtime')
        result = subprocess.run(command, capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('Outdated NephalemRuntime.exe', result.stderr)
        runtime.write_bytes(b'fresh ' + marker.encode())
        # Even a marked legacy intermediate cannot overwrite the canonical binary.
        legacy = self.root / 'sanctuary-probe.exe'
        legacy.write_bytes(b'legacy ' + marker.encode())
        script.write_text(script.read_text().replace(f'set(PROBE "{runtime.as_posix()}")',
                                                     f'set(PROBE "{legacy.as_posix()}")'))
        result = subprocess.run(command, capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('must link directly', result.stderr)
        self.assertEqual(runtime.read_bytes(), b'fresh ' + marker.encode())

    def test_launcher_links_directly_to_release_output(self):
        cmake = (NATIVE / 'CMakeLists.txt').read_text()
        for target in ('nephalem-runtime', 'nephalem-launcher'):
            props = cmake.split(f'set_target_properties({target} PROPERTIES', 1)[1].split(')\n', 1)[0]
            self.assertIn('RUNTIME_OUTPUT_DIRECTORY "${ROOT}/x64/$<CONFIG>"', props)
        self.assertIn('OUTPUT_NAME NephalemRuntime', cmake)
        self.assertIn('add_dependencies(nephalem-launcher nephalem-runtime)', cmake)
        self.assertIn('/INCLUDE:nephalem_runtime_build_marker', cmake)
        self.assertIn('NEPHALEM_RUNTIME_BUILD_MARKER', cmake)
        self.assertIn('nephalem_runtime_build_marker[] = NEPHALEM_RUNTIME_BUILD_MARKER',
                      (ROOT / 'src/runtime_pad.c').read_text())
        self.assertIn('x64\\$Configuration\\NephalemRuntime.exe',
                      (NATIVE / 'Build-Native.ps1').read_text())
        source = (NATIVE / 'NephalemLauncher.cpp').read_text()
        for marker in ('navigation[page]', 'L"Home",L"Controls",L"Settings"',
                       'L"NEPHALEM Launcher | v0.8.79"', 'WM_DRAWITEM', 'bytes.find(NEPHALEM_RUNTIME_BUILD_MARKER)'):
            self.assertIn(marker, source)

    def test_launcher_reaper_theme_keeps_native_controls(self):
        source = (NATIVE / 'NephalemLauncher.cpp').read_text()
        cmake = (NATIVE / 'CMakeLists.txt').read_text()
        resource = (NATIVE / 'NephalemLauncher.rc').read_text()
        bitmap = (NATIVE / 'NephalemLauncherBanner.bmp').read_bytes()
        self.assertIn('101 BITMAP "NephalemLauncherBanner.bmp"', resource)
        self.assertIn('NephalemLauncher.rc', cmake)
        self.assertEqual(bitmap[:2], b'BM')
        self.assertEqual(int.from_bytes(bitmap[18:22], 'little'), 1000)
        self.assertEqual(int.from_bytes(bitmap[22:26], 'little'), 138)
        for token in ('bannerResourceId=101', 'LoadBitmapW', 'DeleteObject(bannerBitmap)',
                      'currentPage=page', 'const int page=currentPage;',
                      'EnableWindow(play,!active)', 'id==exitId', 'WM_CLOSE',
                      'TBM_GETTHUMBRECT', 'TBM_GETCHANNELRECT', 'SetWindowSubclass(edit,sliderPaint',
                      'CreateCompatibleBitmap', 'InvalidateRect(sender,nullptr,FALSE)',
                      'x+pageOffsetX,y+pageOffsetY', 'BS_AUTOCHECKBOX', 'CBS_OWNERDRAWFIXED'):
            self.assertIn(token, source)
        self.assertNotIn('TabCtrl_GetCurSel', source)
        self.assertIn('constexpr int order[]={0,3,4,5,6,1,2}', source)

    def test_native_executables_share_approved_icon(self):
        import struct
        data = (NATIVE / 'Nephalem.ico').read_bytes()
        self.assertEqual(struct.unpack_from('<HHH', data), (0, 1, 7))
        sizes = (16, 24, 32, 48, 64, 128, 256)
        expected_offset = 6 + 16 * len(sizes)
        for i, size in enumerate(sizes):
            w, h, colours, reserved, planes, depth, length, offset = struct.unpack_from('<BBBBHHII', data, 6 + 16*i)
            self.assertEqual((w or 256, h or 256, colours, reserved, planes, depth), (size, size, 0, 0, 1, 32))
            self.assertEqual(offset, expected_offset)
            self.assertGreater(length, 33)
            png = data[offset:offset+length]
            self.assertEqual(png[:8], b'\x89PNG\r\n\x1a\n')
            self.assertEqual(struct.unpack_from('>IIBB', png, 16), (size, size, 8, 6))
            expected_offset += length
        self.assertEqual(expected_offset, len(data))
        self.assertIn('#define NEPHALEM_APP_ICON_ID 1', (NATIVE / 'NephalemAppIcon.h').read_text())
        self.assertIn('NEPHALEM_APP_ICON_ID ICON "Nephalem.ico"', (NATIVE / 'NephalemLauncher.rc').read_text())
        runtime = (ROOT / 'packaging/windows/NephalemRuntime.rc').read_text()
        self.assertIn('NEPHALEM_APP_ICON_ID ICON "native-msvc/Nephalem.ico"', runtime)
        self.assertIn('CREATEPROCESS_MANIFEST_RESOURCE_ID RT_MANIFEST "sanctuary-probe.manifest"', runtime)
        self.assertIn('NephalemRuntime.rc', (NATIVE / 'CMakeLists.txt').read_text())
        launcher = (NATIVE / 'NephalemLauncher.cpp').read_text()
        for token in ('wc.hIcon=', 'wc.hIconSm=', 'RegisterClassExW', 'NEPHALEM_APP_ICON_ID'):
            self.assertIn(token, launcher)
        window = (ROOT / 'gpu/shim/window.cpp').read_text()
        for token in ('WM_SETICON, ICON_BIG', 'WM_SETICON, ICON_SMALL', 'if (!branded_icon)', 'SDL_SetWindowIcon', 'NEPHALEM_APP_ICON_ID'):
            self.assertIn(token, window)

    @unittest.skipUnless(shutil.which('cmake'), 'CMake unavailable')
    def test_publish(self):
        names = ['sanctuary-probe.exe', 'sanc-native-atrac9.dll', 'sanctuary-play.exe', 'Play-DiabloIII.cmd', 'SDL3.dll']
        sources = [self.root / name for name in names]
        for source in sources:
            source.write_bytes(source.name.encode())
        dest = self.root / 'x64/Release'
        script = self.root / 'publish.cmake'
        script.write_text('cmake_minimum_required(VERSION 3.24)\n' + '\n'.join(
            f'set({key} "{value.as_posix()}")' for key, value in zip(
                ['PROBE', 'ATRAC9', 'PLAY', 'LAUNCH_SCRIPT', 'resolved', 'PUBLISH'], [*sources, dest]))
            + f'\ninclude("{(NATIVE / "Publish-NativeRuntime.cmake").as_posix()}")\n')
        cmd = ['cmake', '-P', str(script)]
        subprocess.run(cmd, check=True, capture_output=True)
        self.assertEqual(sorted(p.name for p in dest.iterdir()), sorted(names))
        (dest / 'stale.dll').write_bytes(b'unrelated')
        self.assertNotEqual(subprocess.run(cmd, capture_output=True).returncode, 0)
        self.assertEqual((dest / 'stale.dll').read_bytes(), b'unrelated')

if __name__ == '__main__':
    unittest.main()

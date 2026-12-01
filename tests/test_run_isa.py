from paths import ROOT
import sys
import unittest
from unittest.mock import Mock, patch
import ctypes
import tempfile
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0, str(ROOT))
import run


class RunIsaTests(unittest.TestCase):
    def test_parse_cpu_features(self):
        self.assertEqual(run.parse_cpu_features('CPU: missing MOVBE, BMI1, LZCNT\n'), ['MOVBE', 'BMI1', 'LZCNT'])
        self.assertEqual(run.parse_cpu_features('CPU: complete\n'), [])

    def test_rewrite_wanted_follows_cpu_by_default(self):
        self.assertTrue(run.isa_rewrite_wanted(['MOVBE'], {}))
        self.assertFalse(run.isa_rewrite_wanted([], {}))

    def test_rewrite_forced(self):
        self.assertTrue(run.isa_rewrite_wanted([], {'SANCTUARY_ISA_REWRITE': '1'}))

    def test_rewrite_disabled(self):
        self.assertFalse(run.isa_rewrite_wanted(['MOVBE', 'BMI1'], {'SANCTUARY_ISA_REWRITE': '0'}))


class PrimaryDisplayTests(unittest.TestCase):
    def test_queries_current_physical_desktop_each_time(self):
        dimensions = iter(((3440, 1440), (2560, 1080)))

        def enum_display(device, mode_number, pointer):
            mode = pointer._obj
            self.assertIsNone(device)
            self.assertEqual(mode_number, 0xffffffff)
            self.assertEqual(mode.size, 220)
            self.assertEqual(type(mode).width.offset, 172)
            self.assertEqual(type(mode).height.offset, 176)
            mode.width, mode.height = next(dimensions)
            return 1

        query = Mock(side_effect=enum_display)
        with patch.object(run, 'WINDOWS', True), patch.object(run, 'ctypes', ctypes, create=True), \
                patch.object(ctypes, 'windll', SimpleNamespace(user32=SimpleNamespace(EnumDisplaySettingsW=query)), create=True):
            self.assertEqual(run.primary_display_size(), '3440x1440')
            self.assertEqual(run.primary_display_size(), '2560x1080')
        self.assertEqual(query.call_count, 2)

    def test_named_primary_fallback(self):
        def enumerate_device(_device, index, pointer, _flags):
            self.assertEqual(index, 0)
            device = pointer._obj
            self.assertEqual(device.size, 840)
            device.flags = 4
            for i, char in enumerate('PRIMARY'):
                device.name[i] = ord(char)
            return 1

        def enum_display(device, _mode, pointer):
            if device is None:
                return 0
            self.assertEqual(device, 'PRIMARY')
            pointer._obj.width, pointer._obj.height = 3440, 1440
            return 1

        user32 = SimpleNamespace(EnumDisplaySettingsW=Mock(side_effect=enum_display),
                                 EnumDisplayDevicesW=Mock(side_effect=enumerate_device))
        with patch.object(run, 'WINDOWS', True), patch.object(run, 'ctypes', ctypes, create=True), \
                patch.object(ctypes, 'windll', SimpleNamespace(user32=user32), create=True):
            self.assertEqual(run.primary_display_size(), '3440x1440')

    def test_detection_failure(self):
        query = Mock(return_value=0)
        with patch.object(run, 'WINDOWS', True), patch.object(run, 'ctypes', ctypes, create=True), \
                patch.object(ctypes, 'windll', SimpleNamespace(user32=SimpleNamespace(EnumDisplaySettingsW=query)), create=True):
            self.assertIsNone(run.primary_display_size())


class AutomaticResolutionVerificationTests(unittest.TestCase):
    def test_disabled_log_preserves_resolution_verification(self):
        with patch('builtins.print'):
            run.display_matching_log(None, 'quiet start', reset=True)
            run.verify_automatic_resolution(None, 'native', [], {})
            with self.assertRaises(SystemExit) as error:
                run.verify_automatic_resolution(None, '2150x900', [], {'Resolution Patch': 'signature mismatch'})
            self.assertEqual(error.exception.code, 1)

    def test_log_and_require_guest_patch_on_every_launch(self):
        with tempfile.TemporaryDirectory() as folder:
            log = Path(folder) / 'display_matching.log'
            with patch('builtins.print'):
                run.display_matching_log(log, 'test start', reset=True)
                run.verify_automatic_resolution(log, 'native', [], {})
                run.verify_automatic_resolution(log, '2150x900', ['Resolution Patch - 2150x900'], {})
                with self.assertRaises(SystemExit) as error:
                    run.verify_automatic_resolution(log, '2150x900', [], {'Resolution Patch': 'signature mismatch'})
                self.assertEqual(error.exception.code, 1)
            content = log.read_text()
            self.assertIn('Resolution Patch - 2150x900 selected (guest patch check passed)', content)
            self.assertIn('FAILED: Resolution Patch - 2150x900 (signature mismatch)', content)
            with patch('builtins.print'):
                run.display_matching_log(log, 'new start', reset=True)
            self.assertNotIn('signature mismatch', log.read_text())


if __name__ == '__main__':
    unittest.main()

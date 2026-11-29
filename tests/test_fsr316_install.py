# SPDX-License-Identifier: GPL-2.0-or-later
import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('install_fsr316', ROOT / 'packaging/windows/native-msvc/Install-Fsr316.py')
installer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installer)


class Fsr316InstallTest(unittest.TestCase):
    def test_verified_install_and_rejection_preserve_old_dll(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / 'NephalemRuntime.exe').touch()
            archive = root / 'sdk.zip'
            target = root / installer.DLL_NAME
            expected = b'good'
            with patch.object(installer, 'SIZE', len(expected)), patch.object(installer, 'SHA256', hashlib.sha256(expected).hexdigest()):
                with zipfile.ZipFile(archive, 'w') as sdk:
                    sdk.writestr(installer.MEMBER, expected)
                    sdk.writestr('../unwanted', b'ignored')
                self.assertEqual(installer.install(archive, root), target)
                self.assertEqual(target.read_bytes(), expected)
                with zipfile.ZipFile(archive, 'w') as sdk:
                    sdk.writestr(installer.MEMBER, b'evil')
                with self.assertRaises(ValueError):
                    installer.install(archive, root)
                self.assertEqual(target.read_bytes(), expected)
                self.assertFalse(list(root.glob('.fsr316-*')))

    def test_missing_runtime_refuses_install(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            with self.assertRaises(ValueError):
                installer.install(root / 'sdk.zip', root)

    def test_all_three_dispatch_paths_use_shared_adapter(self):
        source = (ROOT / 'gpu/shadps4/video_core/renderer_vulkan/vk_temporal_upscaler.cpp').read_text()
        self.assertEqual(source.count('!RecordFsr3(info)'), 3)
        self.assertEqual(source.count('ffxVkPortableUpscaleContextRecordDispatch(context, &info)'), 1)
        self.assertIn('fsr316_ticks.size() >= 3', source)
        self.assertIn('fsr316_ticks.front() >= tick', source)
        self.assertIn('!fsr316 && ffxVkPortableUpscaleContextCreate', source)
        adapter = (ROOT / 'gpu/shadps4/video_core/renderer_vulkan/vk_fsr316.cpp').read_text()
        self.assertIn('std::strcmp(names[i], "3.1.6") == 0', adapter)
        self.assertIn('actual.versionId != id', adapter)
        self.assertIn('std::strcmp(actual.versionName, "3.1.6") != 0', adapter)
        self.assertIn('LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR', adapter)

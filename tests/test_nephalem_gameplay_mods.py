from paths import ROOT
import itertools
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path
import patches

XML = ROOT / 'patches/Diablo_III.xml'
MODS = patches.NATIVE_GAMEPLAY_MODS
SFO = {'TITLE_ID': 'CUSA00242', 'APP_VER': '01.47'}


class NativeGameplayModsTest(unittest.TestCase):
    def test_all_toggle_combinations_and_defaults(self):
        old = ['PC Camera Zoom', *MODS.values()]
        self.assertEqual(patches.native_gameplay_names(old, {}, SFO, None), ['PC Camera Zoom'])
        self.assertEqual(patches.native_gameplay_names(old, dict.fromkeys(MODS, 'true'), SFO, None), ['PC Camera Zoom'])
        for bits in itertools.product(('0', '1'), repeat=len(MODS)):
            ini = dict(zip(MODS, bits))
            expected = ['PC Camera Zoom', *(name for key, name in MODS.items() if ini[key] == '1')]
            self.assertEqual(patches.native_gameplay_names(old, ini, SFO, '0'), expected)

    def test_actual_title_version_and_lan_gate(self):
        ini = dict.fromkeys(MODS, '1')
        for sfo in ({}, {'TITLE_ID': 'CUSA00243', 'APP_VER': '01.47'},
                    {'TITLE_ID': 'CUSA00242', 'APP_VER': '01.46'}):
            with self.assertRaisesRegex(ValueError, 'CUSA00242 update 01.47'):
                patches.native_gameplay_names([], ini, sfo, None)
        for lan in ('1', '10', '1yes'):
            with self.assertRaisesRegex(ValueError, 'offline play'):
                patches.native_gameplay_names([], ini, SFO, lan)
        self.assertEqual(patches.native_gameplay_names([], {}, {}, '1'), [])

    def test_original_signature_definitions_and_synthetic_compilation(self):
        legacy = set(MODS.values()) - {patches.GOD_MODE, patches.RESOURCE_MODE, patches.KADALA_MODE}
        metas = {m.get('Name'): m for m in ET.parse(XML).getroot().iter('Metadata') if m.get('Name') in legacy}
        self.assertEqual(set(metas), legacy)
        image = bytearray(4096)
        locations = {}
        cursor = 128
        for name, meta in metas.items():
            self.assertEqual(meta.get('AppVer'), '01.47')
            self.assertEqual(meta.get('isEnabled'), 'false')
            locations[name] = []
            for line in meta.iter('Line'):
                if not line.get('Pattern'):
                    self.assertTrue(line.get('Target'))
                    continue
                pattern = bytes.fromhex(line.get('Pattern').replace('??', 'ab'))
                image[cursor:cursor+len(pattern)] = pattern
                locations[name].append((cursor, pattern))
                cursor += 128
        segments = [(0, len(image))]
        regions = {'code': (2048, 4096)}
        skipped = {}
        writes = patches.compile_patches(XML, list(metas), '01.47', segments, bytes(image), skipped, regions)
        self.assertFalse(skipped)
        self.assertEqual(len(writes), 7)
        self.assertEqual(patches.compile_patches(XML, [], '01.47', segments, bytes(image)), [])
        for name, sites in locations.items():
            at, pattern = sites[-1]
            damaged = bytearray(image)
            damaged[at] ^= 1
            skipped = {}
            self.assertEqual(patches.compile_patches(XML, [name], '01.47', segments, bytes(damaged), skipped, regions), [])
            self.assertIn(name, skipped)
            ambiguous = bytearray(image)
            ambiguous[1500:1500+len(pattern)] = pattern
            skipped = {}
            self.assertEqual(patches.compile_patches(XML, [name], '01.47', segments, bytes(ambiguous), skipped, regions), [])
            self.assertIn(name, skipped)

    def test_native_merge_keeps_managed_definitions(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            extra = folder / 'extra.xml'
            extra.write_text('<Patch><Metadata Name="Cheat: Auto pickup" AppVer="01.47" isEnabled="true"/><Metadata Name="Other" AppVer="01.47"/></Patch>')
            merged = patches.merge_patch_files(XML, [extra], folder / 'merged.xml', protect_native_gameplay=True)
            metas = {m.get('Name'): m for m in ET.parse(merged).getroot().iter('Metadata')}
            self.assertEqual(metas['Cheat: Auto pickup'].get('isEnabled'), 'false')
            self.assertIsNotNone(metas['Cheat: Auto pickup'].find('.//Line'))
            self.assertIn('Other', metas)

    def test_launcher_startup_contract(self):
        launcher = (ROOT / 'packaging/windows/native-msvc/NephalemLauncher.cpp').read_text()
        schema = (ROOT / 'packaging/windows/native-msvc/NephalemGameSettings.h').read_text()
        run = (ROOT / 'run.py').read_text()
        for key in MODS:
            self.assertRegex(schema, r'\{"' + key + r'",L"[^"\n]+",6,"0",toggle\}')
        self.assertIn('pageCount=7', launcher)
        self.assertIn('exitId=607', launcher)
        self.assertIn('L"Gameplay Mods"', launcher)
        self.assertIn('patches.native_gameplay_names(names, ini, patches.game_sfo(game)', run)
        self.assertIn('active_gameplay != native_gameplay_requested', run)
        self.assertIn('Gameplay Mods: selection was not fully verified', run)

"""Host-side checks of the exact-build dynamic health lock, not gameplay validation."""
from paths import ROOT
import ctypes
import hashlib
import mmap
import os
import platform
import struct
import unittest
from pathlib import Path
from unittest.mock import patch
import xml.etree.ElementTree as ET
import patches

XML = ROOT / 'patches/Diablo_III.xml'
SFO = {'TITLE_ID': 'CUSA00242', 'APP_VER': '01.47'}
NAME = patches.GOD_MODE


class GodModeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.meta = next(m for m in ET.parse(XML).getroot().iter('Metadata') if m.get('Name') == NAME)
        cls.image = bytearray(0xad0000)
        cls.sites = []
        for node in list(cls.meta.iter('Line')) + list(cls.meta.iter('Target')):
            if node.get('Pattern'):
                start = int(node.get('Address'), 0) - patches.EBOOT_BASE - int(node.get('At', '0'))
                data = bytes.fromhex(node.get('Pattern'))
                cls.image[start:start+len(data)] = data
                cls.sites.append(start)
        cls.image = bytes(cls.image)
        cls.segments = [(0, len(cls.image))]
        cls.regions = {'code': (0xacf000, len(cls.image))}

    def compile(self, image=None, regions=None):
        caves, skipped = {}, {}
        writes = patches.compile_patches(XML, [NAME], '01.47', self.segments,
            self.image if image is None else image, skipped, self.regions if regions is None else regions, caves=caves)
        return writes, caves, skipped

    def test_default_and_offline_gate(self):
        self.assertEqual(self.meta.get('isEnabled'), 'false')
        self.assertNotIn(NAME, patches.native_gameplay_names([NAME], {}, SFO, None))
        self.assertIn(NAME, patches.native_gameplay_names([], {'mod_god_mode':'1'}, SFO, '0'))
        for bad_sfo, lan in [(SFO,'1'), ({'TITLE_ID':'CUSA00243','APP_VER':'01.47'}, '0'),
                             ({'TITLE_ID':'CUSA00242','APP_VER':'01.46'}, '0')]:
            with self.assertRaises(ValueError):
                patches.native_gameplay_names([], {'mod_god_mode':'1'}, bad_sfo, lan)
        with self.assertRaisesRegex(ValueError, 'native'):
            patches.verify_god_elf([NAME], b'fixture', False)
        with self.assertRaisesRegex(ValueError, 'fingerprint'):
            patches.verify_god_elf([NAME], b'fixture', True)
        with patch.object(patches, 'NATIVE_XP_ELF_SHA256', hashlib.sha256(b'fixture').hexdigest()):
            patches.verify_god_elf([NAME], b'fixture', True)

    def test_exact_redirect_and_conflicts(self):
        writes, caves, skipped = self.compile()
        self.assertFalse(skipped)
        self.assertEqual(len(writes), 3)
        patches.verify_god_writes(writes, caves)
        for site in (0x4e8990, 0x4f4730, 0x5b1190, 0xa8b4f0, 0x4e8940, caves['god_combat_guard']+159):
            with self.assertRaisesRegex(ValueError, 'conflicts'):
                patches.verify_god_conflicts([(site, b'\x90')], caves['god_combat_guard'])
        with self.assertRaisesRegex(ValueError, 'unexpected'):
            patches.verify_god_writes(writes[:-1], caves)
        patches.verify_god_conflicts([(0xac6714, b'\0'*4)], caves['god_combat_guard'])

    def test_missing_signature_or_cave_fails_closed(self):
        for start in self.sites:
            altered = bytearray(self.image)
            altered[start] ^= 1
            writes, caves, skipped = self.compile(bytes(altered))
            self.assertEqual(writes, [])
            self.assertIn(NAME, skipped)
            with self.assertRaisesRegex(ValueError, 'unavailable'):
                patches.verify_god_writes(writes, caves)
        writes, caves, skipped = self.compile(regions={'code':(0xacf000,0xacf010)})
        self.assertFalse(writes)
        self.assertIn(NAME, skipped)

    @unittest.skipUnless(platform.system() == 'Linux' and platform.machine() in ('x86_64','AMD64'), 'SysV x64 native stub test')
    def test_native_stub_player_nonplayer_and_original_result(self):
        # Execute the actual relocated entry stubs with synthetic game helpers.
        # The original continuation checks preservation of actor/key/flags.
        mem = mmap.mmap(-1, 0xad0000, prot=mmap.PROT_READ|mmap.PROT_WRITE|mmap.PROT_EXEC)
        try:
            cave = 0x10000
            for at, data in patches.god_expected_writes(cave):
                mem[at:at+len(data)] = data
            # Mock native index: ID 42 -> slot 0, ID 43 -> slot 3, else -1.
            # Fail if call stack alignment is wrong; clobber volatile args.
            index = bytes.fromhex('4889e083e00f83f808750a83ff2a740c83ff2b740bb8ffffffffeb0931c0eb05b803000000bfccccccccbeccccccccbaccccccccc5f857c0c3')
            getter = bytes.fromhex('4889e083e00f83f808751281fe7cf0ffff750ac5fa108754010000eb04c5f857c0bfccccccccbeccccccccbaccccccccc3')
            resume = bytes.fromhex('897704895708415f5dc3')
            for at, data in [(0xa8b4f0,index),(0x4e8940,getter),(0x4e8996,resume),(0x4f4736,resume)]:
                mem[at:at+len(data)] = data
            addr = ctypes.addressof(ctypes.c_char.from_buffer(mem))
            typ = ctypes.CFUNCTYPE(ctypes.c_float, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_float)
            attr = typ(addr+patches.GOD_ATTR_ENTRY)
            health = typ(addr+patches.GOD_HEALTH_ENTRY)
            class Actor(ctypes.Structure):
                _fields_ = [('ident',ctypes.c_uint32),('key',ctypes.c_uint32),('flags',ctypes.c_uint32),
                            ('padding',ctypes.c_char*(0x150-12)),('hp',ctypes.c_float),('max_hp',ctypes.c_float)]
            for call,key in [(attr,0xfffff073),(health,1)]:
                for ident, hp, maximum, requested, expected in [
                    (42,100.,100.,65.,100.),(43,50.,300.,65.,300.),(42,80.,125.,0.,125.),
                    (42,80.,125.,100.,125.),(17,100.,100.,65.,65.),(0xffffffff,100.,100.,65.,65.),
                    (42,0.,100.,0.,0.),(42,-1.,100.,20.,20.),(42,float('nan'),100.,25.,25.),
                    (42,100.,0.,25.,25.),(42,100.,-10.,25.,25.),
                    (42,100.,float('inf'),25.,25.),(42,100.,float('nan'),25.,25.)]:
                    actor=Actor(ident,0,0,b'',hp,maximum)
                    self.assertEqual(call(ctypes.byref(actor),key,0x12345678,requested),expected)
                    self.assertEqual((actor.ident,actor.key,actor.flags),(ident,key,0x12345678))
                actor=Actor(42,0,0,b'',100.,100.)
                self.assertEqual(attr(ctypes.byref(actor),0xfffff07a,17,23.),23.)
                self.assertEqual((actor.key,actor.flags),(0xfffff07a,17))
        finally:
            mem.close()

    @unittest.skipUnless(os.environ.get('NEPHALEM_AUDIT_ELF'), 'local owned audit ELF not supplied')
    def test_actual_elf_combined_mods(self):
        elf = Path(os.environ['NEPHALEM_AUDIT_ELF']).read_bytes()
        image, segments, regions = patches.eboot_image(elf), patches.eboot_segments(elf), patches.cave_regions(elf)
        for ini in ({'mod_god_mode':'1'}, {**dict.fromkeys(patches.NATIVE_GAMEPLAY_MODS,'1'),
                    **dict.fromkeys(('xp_multiplier','gold_multiplier','damage_multiplier','legendary_multiplier','set_multiplier'),'1000')}):
            names = patches.native_gameplay_names([],ini,SFO,'0')
            patches.verify_god_elf(names, elf, True)
            skipped,caves={},{}
            writes = patches.compile_patches(XML,names,'01.47',segments,image,skipped,regions,caves=caves)
            self.assertFalse(skipped)
            patches.verify_god_writes(writes,caves)
            patches.verify_reward_multiplier_writes(patches.reward_multiplier_requests(names),writes,caves,names)


if __name__ == '__main__':
    unittest.main()

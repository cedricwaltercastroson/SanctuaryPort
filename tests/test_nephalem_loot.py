"""Host-only tests for the experimental audited loot candidate (not gameplay)."""
from paths import ROOT
import ctypes
import hashlib
import mmap
import platform
import struct
import sys
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET
import patches

XML = ROOT / 'patches/Diablo_III.xml'
SFO = {'TITLE_ID': 'CUSA00242', 'APP_VER': '01.47'}
CHOICES = patches.NATIVE_LOOT_CHOICES

class LootTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = bytearray(0x9e0000)
        metas = {m.get('Name'): m for m in ET.parse(XML).getroot().iter('Metadata')}
        for group in CHOICES.values():
            for name in group.values():
                meta = metas[name]
                assert meta.get('isEnabled') == 'false'
                for node in list(meta.iter('Line')) + list(meta.iter('Target')):
                    if node.get('Pattern'):
                        at = int(node.get('Address'), 0)-patches.EBOOT_BASE-int(node.get('At','0'))
                        sig = bytes.fromhex(node.get('Pattern'))
                        cls.image[at:at+len(sig)] = sig
        cls.image = bytes(cls.image)
        cls.regions = {'code': (0x9df000, len(cls.image))}

    def compile(self, names, image=None):
        skipped, caves = {}, {}
        writes = patches.compile_patches(XML, names, '01.47', [(0,len(self.image))], self.image if image is None else image, skipped, self.regions, caves)
        return writes, caves, skipped

    def test_settings_and_fingerprint(self):
        all_names = list(patches.native_gameplay_patch_names())
        self.assertEqual(patches.native_gameplay_names(all_names, {}, {}, '1'), [])
        for key, group in CHOICES.items():
            for n, name in group.items():
                self.assertEqual(patches.native_gameplay_names([], {key:n}, SFO, '0'), [name])
                with self.assertRaises(ValueError): patches.native_gameplay_names([], {key:n}, SFO, '1')
                with self.assertRaises(ValueError): patches.native_gameplay_names([], {key:n}, {}, '0')
            with self.assertRaises(ValueError): patches.verify_native_gameplay(list(group.values()), SFO, '0')
        self.assertEqual(patches.native_gameplay_names(all_names, {'legendary_multiplier':'101'}, {}, '1'), [])
        req = set(CHOICES)
        with self.assertRaises(ValueError): patches.verify_reward_multiplier_elf(req,b'fixture',True)
        with self.assertRaises(ValueError): patches.verify_reward_multiplier_elf(req,b'fixture',False)
        with patch.object(patches,'NATIVE_XP_ELF_SHA256',hashlib.sha256(b'fixture').hexdigest()):
            patches.verify_reward_multiplier_elf(req,b'fixture',True)

    def test_all_factors_and_rejection(self):
        for n in CHOICES['legendary_multiplier']:
            names = [g[n] for g in CHOICES.values()]
            writes,caves,skipped = self.compile(names)
            self.assertFalse(skipped)
            requests = patches.reward_multiplier_requests(names)
            patches.verify_reward_multiplier_writes(requests,writes,caves,names)
            self.assertEqual(len(writes),6)
            for site in (0x9cdea0,0x9d5e31,0x9d1e1b):
                corrupt = bytearray(self.image); corrupt[site] ^= 1
                broken,bc,sk = self.compile(names,bytes(corrupt))
                self.assertTrue(sk)
                with self.assertRaises(ValueError): patches.verify_reward_multiplier_writes(requests,broken,bc,names)
                with self.assertRaises(ValueError): patches.verify_reward_external_writes(requests,[(site,b'\x90')],caves)
            for cave in caves.values():
                tampered=[(at,bytes([data[0]^1])+data[1:] if at==cave else data) for at,data in writes]
                with self.assertRaises(ValueError): patches.verify_reward_multiplier_writes(requests,tampered,caves,names)
            patches.verify_reward_external_writes(requests,[(0x100,b'\x90')],caves)
        self.assertEqual(self.compile([])[0],[])

    def test_relative_balance_all_pairs(self):
        # Every combination: same names pass through launcher/availability,
        # exact expected Q16.16 code, stock balance for equal settings,
        # set-only compatibility, no set hook for legendary-only.
        all_values = ['1', *CHOICES['set_multiplier']]
        available = patches.available_patches(XML, '01.47')
        for legendary in all_values:
            for sets in all_values:
                with self.subTest(legendary=legendary, sets=sets):
                    names = patches.native_gameplay_names([], {'legendary_multiplier': legendary,
                                                              'set_multiplier': sets}, SFO, '0')
                    self.assertTrue(set(names) <= available)
                    caves = {}
                    writes = patches.compile_patches(XML, names, '01.47', [(0, len(self.image))],
                                                     regions=self.regions, caves=caves)
                    patches.verify_reward_multiplier_writes(patches.reward_multiplier_requests(names), writes, caves, names)
                    if sets == '1':
                        self.assertNotIn('set_pool_a_scale', caves)
                        continue
                    stub = dict(writes)[caves['set_pool_a_scale']]
                    sq, oq = struct.unpack_from('<I', stub, 12)[0], struct.unpack_from('<I', stub, 21)[0]
                    base = min(int(sets), int(legendary))
                    self.assertEqual((sq, oq), (int(sets)*65536//base, int(legendary)*65536//base))
                    self.assertEqual(min(sq, oq), 65536)
                    self.assertLessEqual(max(sq, oq), 1000*65536)
                    self.assertEqual(patches.patch_requirements(XML, names, '01.47'), (None, None))
        with self.assertRaises(ValueError):
            patches.compile_patches(XML, [CHOICES['set_multiplier']['1000']], '01.47', [(0,len(self.image))],
                                    regions=self.regions, params={'other_balance_q16':'0'})

    def test_combined_existing_multipliers(self):
        groups = (patches.NATIVE_XP_CHOICES, patches.NATIVE_GOLD_CHOICES,
                  patches.NATIVE_DAMAGE_CHOICES, *CHOICES.values())
        metas = {m.get('Name'): m for m in ET.parse(XML).getroot().iter('Metadata')}
        image = bytearray(0xad0000)
        for group in groups:
            m = metas[group['1000']]
            for node in list(m.iter('Line')) + list(m.iter('Target')):
                if node.get('Pattern'):
                    at = int(node.get('Address'), 0)-patches.EBOOT_BASE-int(node.get('At','0'))
                    sig = bytes.fromhex(node.get('Pattern'))
                    image[at:at+len(sig)] = sig
        names = [g['1000'] for g in groups]
        caves, skipped = {}, {}
        writes = patches.compile_patches(XML,names,'01.47',[(0,len(image))],bytes(image),skipped,
                                         {'code':(0xacf000,len(image))},caves)
        self.assertFalse(skipped)
        self.assertEqual(len(caves),6)
        req = patches.reward_multiplier_requests(names)
        patches.verify_reward_multiplier_writes(req,writes,caves,names)
        xp = caves['xp_award_scale']
        self.assertIn((0x8d3bb0, struct.pack('<i',xp-0x8d3bb4)),writes)
        self.assertIn((0x8d3cb4, struct.pack('<i',xp-0x8d3cb8)),writes)
        self.assertEqual(dict(writes)[xp][-5:], b'\xe9'+struct.pack('<i',0x8d2ea0-(xp+32)))

    @unittest.skipUnless(sys.platform.startswith('linux') and platform.machine().lower() in ('x86_64','amd64'),'Linux x64 host harness')
    def test_executable_stubs(self):
        from pathlib import Path
        if ' avx ' not in Path('/proc/cpuinfo').read_text().replace('\n',' '): self.skipTest('AVX unavailable')
        def execute(code, sig, args):
            with mmap.mmap(-1,4096,prot=mmap.PROT_READ|mmap.PROT_WRITE|mmap.PROT_EXEC) as mem:
                mem.write(code)
                addr=ctypes.addressof(ctypes.c_char.from_buffer(mem))
                return sig(addr)(*args)
        for n in CHOICES['legendary_multiplier']:
            names=[g[n] for g in CHOICES.values()]
            writes,caves,_=self.compile(names); writes=dict(writes)
            # Same cave bytes, with only the return edge changed to a local harness.
            for kind,size in (('legendary_a_scale',8),('legendary_b_scale',5)):
                stub=bytearray(writes[caves[kind]])
                ret=21+size
                stub[ret-4:ret]=struct.pack('<i',len(stub)-ret)
                code=bytes.fromhex('554889e54881ecc0000000')+stub+bytes.fromhex('c9c3')
                fn=ctypes.CFUNCTYPE(ctypes.c_float,ctypes.c_float)
                for value in (0.00001,0.001,0.1,0.5,1.0,2.0):
                    expected=min(1.0,ctypes.c_float(ctypes.c_float(value).value*int(n)).value)
                    self.assertAlmostEqual(execute(code,fn,(value,)),expected,places=7)
            stub=bytearray(writes[caves['set_pool_a_scale']]); stub[-4:]=bytes(4)
            # SysV RDI=positive stock weight, RSI=definition pointer. Preserve callee-saved registers.
            code=bytes.fromhex('554889e553415441564889f089fb')+stub+bytes.fromhex('89d8415e415c5b5dc3')
            fn=ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_int,ctypes.c_void_p)
            for set_id in (-1,0,42):
                definition=ctypes.create_string_buffer(0x168)
                struct.pack_into('<i',definition,0x84,set_id)
                for weight in (1,100,2097151,2147483647):
                    expected=min(2097151,weight)  # equal controls retain stock relative weight
                    self.assertEqual(execute(code,fn,(weight,ctypes.addressof(definition))),expected)
        # Execute all 110 set-active combinations from the actual generated
        # machine code, including asymmetric fractional ratios and set-only.
        for legendary in ['1', *CHOICES['legendary_multiplier']]:
            for sets in CHOICES['set_multiplier']:
                names = patches.native_gameplay_names([], {'legendary_multiplier':legendary,
                                                          'set_multiplier':sets}, SFO, '0')
                caves = {}
                writes = dict(patches.compile_patches(XML, names, '01.47', [(0,len(self.image))],
                              regions=self.regions, caves=caves))
                stub = bytearray(writes[caves['set_pool_a_scale']]); stub[-4:]=bytes(4)
                code = bytes.fromhex('554889e553415441564889f089fb')+stub+bytes.fromhex('89d8415e415c5b5dc3')
                fn = ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_int,ctypes.c_void_p)
                for set_id in (-1,42):
                    definition = ctypes.create_string_buffer(0x168)
                    struct.pack_into('<i',definition,0x84,set_id)
                    factor = int(legendary if set_id == -1 else sets)
                    q = factor*65536//min(int(legendary),int(sets))
                    for weight in (1,100,123456,2097151,2147483647):
                        expected = min(2097151,weight*q//65536)
                        self.assertEqual(execute(code,fn,(weight,ctypes.addressof(definition))),expected,
                                         (legendary,sets,set_id,weight))
        self.assertLessEqual(1024*2097151,2**31-1)
        self.assertLess(2147483647*1000*65536,2**63)

if __name__=='__main__': unittest.main()

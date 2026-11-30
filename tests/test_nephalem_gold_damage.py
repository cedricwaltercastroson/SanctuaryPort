from paths import ROOT
import hashlib
import itertools
import struct
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET
import patches

XML = ROOT / 'patches/Diablo_III.xml'
SFO = {'TITLE_ID': 'CUSA00242', 'APP_VER': '01.47'}


class NativeGoldDamageTest(unittest.TestCase):
    def test_independent_selection(self):
        groups = patches.NATIVE_REWARD_CHOICES
        all_names = list(patches.native_gameplay_patch_names())
        self.assertEqual(patches.native_gameplay_names(all_names, {}, {}, '1'), [])
        for key, choices in groups.items():
            self.assertEqual(set(choices), {'2','3','5','10','25','50','100','250','500','1000'})
            for invalid in ('1','0','101','1001','invalid'):
                self.assertEqual(patches.native_gameplay_names(all_names, {key:invalid}, {}, '1'), [])
            for value, name in choices.items():
                self.assertEqual(patches.native_gameplay_names([], {key:value}, SFO, '0'), [name])
                for sfo, lan in (({}, '0'), (SFO, '1')):
                    with self.assertRaises(ValueError):
                        patches.native_gameplay_names([], {key:value}, sfo, lan)
            with self.assertRaises(ValueError):
                patches.verify_native_gameplay(list(choices.values()), SFO, '0')
        for xp, gold, damage in itertools.product(('1','2','100','250','500','1000'), repeat=3):
            ini = dict(xp_multiplier=xp, gold_multiplier=gold, damage_multiplier=damage)
            expected = [group[value] for group,value in (
                (patches.NATIVE_XP_CHOICES,xp),(patches.NATIVE_GOLD_CHOICES,gold),
                (patches.NATIVE_DAMAGE_CHOICES,damage)) if value != '1']
            self.assertEqual(patches.native_gameplay_names(all_names, ini, SFO, '0'), expected)
        requests = set(groups)
        with self.assertRaisesRegex(ValueError, 'fingerprint mismatch'):
            patches.verify_reward_multiplier_elf(requests, b'fixture', True)
        with self.assertRaisesRegex(ValueError, 'native NEPHALEM'):
            patches.verify_reward_multiplier_elf(requests, b'fixture', False)
        with patch.object(patches, 'NATIVE_XP_ELF_SHA256', hashlib.sha256(b'fixture').hexdigest()):
            patches.verify_reward_multiplier_elf(requests, b'fixture', True)

    def test_compilation_and_edges(self):
        groups = (patches.NATIVE_XP_CHOICES, patches.NATIVE_GOLD_CHOICES, patches.NATIVE_DAMAGE_CHOICES)
        metas = {m.get('Name'):m for m in ET.parse(XML).getroot().iter('Metadata')}
        image = bytearray(0xad0000)
        for group in groups:
            for name in group.values():
                m = metas[name]
                self.assertEqual(m.get('isEnabled'), 'false')
                for elem in list(m.iter('Line')) + list(m.iter('Target')):
                    if elem.get('Pattern'):
                        at = int(elem.get('Address'),0)-patches.EBOOT_BASE-int(elem.get('At','0'))
                        p = bytes.fromhex(elem.get('Pattern'))
                        image[at:at+len(p)] = p
        regions = {'code':(0xacf000,len(image))}
        segments = [(0,len(image))]
        for n in ('2','3','5','10','25','50','100','250','500','1000'):
            names = [group[n] for group in groups]
            caves, skipped = {}, {}
            writes = patches.compile_patches(XML,names,'01.47',segments,bytes(image),skipped,regions,caves)
            self.assertFalse(skipped)
            requests = patches.reward_multiplier_requests(names)
            patches.verify_reward_multiplier_writes(requests,writes,caves)
            gold = dict(writes)[caves['gold_award_scale']]
            damage = dict(writes)[caves['player_damage_scale']]
            if int(n) <= 127:
                self.assertEqual(gold[55:59], bytes.fromhex('48 6b d3')+bytes([int(n)]))
                self.assertEqual(len(gold),77)
            else:
                self.assertEqual(gold[55:62], bytes.fromhex('48 69 d3')+struct.pack('<i',int(n)))
                self.assertEqual(len(gold),80)
            self.assertEqual(struct.unpack_from('<Q',gold,42)[0],(2**63-1)//int(n))
            self.assertEqual(struct.unpack_from('<f',damage,50)[0],float(n))
            self.assertLessEqual(struct.unpack_from('<f',damage,46)[0]*int(n),struct.unpack('<f',b'\xff\xff\x7f\x7f')[0])
            for site in (0x4f9f85,0xac6713,0xac6e92):
                damaged = bytearray(image); damaged[site] ^= 1
                name = patches.NATIVE_GOLD_CHOICES[n] if site == 0x4f9f85 else patches.NATIVE_DAMAGE_CHOICES[n]
                self.assertEqual(patches.compile_patches(XML,[name],'01.47',segments,bytes(damaged),{},regions),[])
            for at in (0x4f9f85,0xac6713,0x5b1210,caves['gold_award_scale'],caves['player_damage_scale']):
                with self.assertRaisesRegex(ValueError,'conflicts'):
                    patches.verify_reward_external_writes(requests,[(at,b'\x90')],caves)
            patches.verify_reward_external_writes(requests,[(0x100,b'\x90')],caves)
        self.assertEqual(patches.compile_patches(XML,[],'01.47',segments,bytes(image)),[])

    @unittest.skipUnless(__import__('sys').platform.startswith('linux') and
                         __import__('platform').machine().lower() in ('x86_64','amd64'),
                         'native executable-memory test requires Linux x64')
    def test_native_stub_arithmetic(self):
        import ctypes
        import math
        import mmap
        from pathlib import Path
        if ' avx ' not in Path('/proc/cpuinfo').read_text(encoding='utf-8').replace('\n',' '):
            self.skipTest('AVX not available')
        metas = {m.get('Name'):m for m in ET.parse(XML).getroot().iter('Metadata')}
        image = bytearray(0xad0000)
        for group in (patches.NATIVE_GOLD_CHOICES, patches.NATIVE_DAMAGE_CHOICES):
            for name in group.values():
                for elem in list(metas[name].iter('Line')) + list(metas[name].iter('Target')):
                    if elem.get('Pattern'):
                        at = int(elem.get('Address'),0)-patches.EBOOT_BASE-int(elem.get('At','0'))
                        sig = bytes.fromhex(elem.get('Pattern'))
                        image[at:at+len(sig)] = sig
        regions = {'code':(0xacf000,len(image))}
        maxint = (1<<63)-1
        for n in (2,3,5,10,25,50,100,250,500,1000):
            names = [patches.NATIVE_GOLD_CHOICES[str(n)], patches.NATIVE_DAMAGE_CHOICES[str(n)]]
            caves = {}
            writes = dict(patches.compile_patches(XML,names,'01.47',[(0,len(image))],bytes(image),{},regions,caves))
            gold = bytearray(writes[caves['gold_award_scale']])
            # SysV harness supplies the audited live register state, returns RBX,
            # and uses a local stand-in for the original continuation.
            prologue = bytes.fromhex('53 41 56 41 57 48 89 fb 48 89 f0 41 89 d7 41 89 ce')
            continuation = bytes.fromhex('48 89 d8 41 5f 41 5e 5b c3')
            gold[-4:] = struct.pack('<i',0)
            code = prologue + gold + continuation
            damage = bytearray(writes[caves['player_damage_scale']])
            # Local attribute getter returns its scalar input unchanged in XMM0.
            damage[5:9] = struct.pack('<i',len(damage)-9)
            damage += b'\xc3'
            for kind, native_code in (('gold',code),('damage',damage)):
                try:
                    mem = mmap.mmap(-1,4096,prot=mmap.PROT_READ|mmap.PROT_WRITE|mmap.PROT_EXEC)
                except (OSError,PermissionError):
                    self.skipTest('executable mmap not available')
                try:
                    mem.write(native_code)
                    addr = ctypes.addressof(ctypes.c_char.from_buffer(mem))
                    if kind == 'gold':
                        f = ctypes.CFUNCTYPE(ctypes.c_int64,ctypes.c_int64,ctypes.c_int64,ctypes.c_uint32,ctypes.c_uint32)(addr)
                        for amount,balance,currency,reason,expected in (
                            (10,100,0,1,10*n),(10,100,0,2,10*n),(10,100,0,3,10*n),(10,100,0,4,10*n),
                            (10,100,1,2,10),(10,100,20,2,10),(10,100,0,0,10),
                            (10,100,0,5,10),(10,100,0,10,10),(10,100,0,20,10),
                            (-10,100,0,3,-10),(0,100,0,3,0),(10,-1,0,3,10),
                            (maxint//n,0,0,3,(maxint//n)*n),
                            (maxint//n+1,0,0,3,maxint//n+1),
                            (10,maxint-10*n,0,3,10*n),(10,maxint-10*n+1,0,3,10)):
                            self.assertEqual(f(amount,balance,currency,reason),expected)
                    else:
                        f = ctypes.CFUNCTYPE(ctypes.c_float,ctypes.c_float)(addr)
                        upper = struct.unpack_from('<f',damage,46)[0]
                        for value,expected in ((0.,0.),(-2.,-2.),(1.,float(n)),(1.5,1.5*n),
                                               (float('inf'),float('inf')),(float('-inf'),float('-inf')),
                                               (upper,ctypes.c_float(upper*n).value)):
                            self.assertEqual(f(value),expected)
                        self.assertTrue(math.isnan(f(float('nan'))))
                        high = struct.unpack('<f',b'\xff\xff\x7f\x7f')[0]
                        self.assertEqual(f(high),high)
                        next_bits = struct.unpack('<I',struct.pack('<f',upper))[0]+1
                        above = struct.unpack('<f',struct.pack('<I',next_bits))[0]
                        self.assertEqual(f(above),above)
                finally:
                    mem.close()

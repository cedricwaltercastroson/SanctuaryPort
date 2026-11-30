from paths import ROOT
import hashlib
import struct
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET
import patches

XML = ROOT / 'patches/Diablo_III.xml'
SFO = {'TITLE_ID': 'CUSA00242', 'APP_VER': '01.47'}
XP = patches.NATIVE_XP_CHOICES


class NativeXPTest(unittest.TestCase):
    def test_selection_and_restrictions(self):
        self.assertEqual(set(XP), {'2', '3', '5', '10', '25', '50', '100', '250', '500', '1000'})
        all_names = list(XP.values())
        for value in ('1', '0', '101', '128', '1001', 'invalid'):
            self.assertEqual(patches.native_gameplay_names(all_names, {'xp_multiplier':value}, {}, '1'), [])
        for value, name in XP.items():
            self.assertEqual(patches.native_gameplay_names(all_names, {'xp_multiplier':value}, SFO, '0'), [name])
            for sfo, lan in (({}, '0'), (SFO, '1')):
                with self.assertRaises(ValueError):
                    patches.native_gameplay_names([], {'xp_multiplier':value}, sfo, lan)
        with self.assertRaises(ValueError):
            patches.verify_native_gameplay(all_names, SFO, '0')
        data = b'fixture'
        with self.assertRaisesRegex(ValueError, 'fingerprint mismatch'):
            patches.verify_xp_elf([XP['2']], data, True)
        with self.assertRaisesRegex(ValueError, 'native NEPHALEM'):
            patches.verify_xp_elf([XP['2']], data, False)
        with patch.object(patches, 'NATIVE_XP_ELF_SHA256', hashlib.sha256(data).hexdigest()):
            patches.verify_xp_elf([XP['2']], data, True)
        patches.verify_xp_elf([], data, False)

    def test_compiled_edges_and_stub(self):
        metas = {m.get('Name'):m for m in ET.parse(XML).getroot().iter('Metadata') if m.get('Name') in XP.values()}
        self.assertEqual(set(metas), set(XP.values()))
        image = bytearray(0x8d5000)
        cave_region = {'code': (0x8d4000, len(image))}
        segments = [(0, len(image))]
        for value, name in XP.items():
            meta = metas[name]
            self.assertEqual(meta.get('isEnabled'), 'false')
            self.assertEqual(meta.get('AppVer'), '01.47')
            for elem in list(meta.iter('Line')) + list(meta.iter('Target')):
                if elem.get('Pattern'):
                    addr = int(elem.get('Address'), 0) - patches.EBOOT_BASE - int(elem.get('At','0'))
                    pattern = bytes.fromhex(elem.get('Pattern'))
                    image[addr:addr+len(pattern)] = pattern
            caves, skipped = {}, {}
            writes = dict(patches.compile_patches(XML, [name], '01.47', segments, bytes(image), skipped, cave_region, caves))
            self.assertFalse(skipped)
            cave = caves['xp_award_scale']
            self.assertEqual(set(writes), {0x8d3bb0, 0x8d3cb4, cave})
            for addr in (0x8d3bb0, 0x8d3cb4):
                self.assertEqual(addr+4+struct.unpack('<i',writes[addr])[0], cave)
            stub = writes[cave]
            n = int(value)
            self.assertEqual(stub[:7], bytes.fromhex('48 85 f6 7e 13 48 b8' if n <= 127 else '48 85 f6 7e 16 48 b8'))
            self.assertEqual(struct.unpack_from('<Q',stub,7)[0], (2**63-1)//n)
            body = (bytes.fromhex('48 39 c6 77 04 48 6b f6') + bytes([n]) if n <= 127
                    else bytes.fromhex('48 39 c6 77 07 48 69 f6') + struct.pack('<i',n))
            self.assertEqual(stub[15:-4], body+b'\xe9')
            self.assertEqual(len(stub),29 if n <= 127 else 32)
            self.assertEqual(cave+len(stub)+struct.unpack_from('<i',stub,len(stub)-4)[0], 0x8d2ea0)
            self.check_native_arithmetic(stub,n)
            for at in (0x8d3baf, 0x8d3cb3, 0x8d2ea0):
                damaged = bytearray(image); damaged[at] ^= 1
                self.assertEqual(patches.compile_patches(XML, [name], '01.47', segments, bytes(damaged), {}, cave_region), [])
            self.assertEqual(patches.compile_patches(XML, [name], '01.47', segments, bytes(image), {}, {'code':(cave,cave)}), [])
        self.assertEqual(patches.compile_patches(XML, [], '01.47', segments, bytes(image)), [])

    def check_native_arithmetic(self, stub, n):
        import ctypes, mmap, platform, sys
        if not sys.platform.startswith('linux') or platform.machine().lower() not in ('x86_64','amd64'):
            return
        # Local continuation returns the scaled RSI; no original game code executed.
        try:
            mem = mmap.mmap(-1,4096,prot=mmap.PROT_READ|mmap.PROT_WRITE|mmap.PROT_EXEC)
        except (OSError, PermissionError):
            return
        try:
            mem.write(stub[:-4] + bytes(4) + bytes.fromhex('48 89 f0 c3'))
            fn = ctypes.CFUNCTYPE(ctypes.c_int64,ctypes.c_int64,ctypes.c_int64)(ctypes.addressof(ctypes.c_char.from_buffer(mem)))
            limit = ((1<<63)-1)//n
            for value in (-(1<<63),-1,0,1,123456,limit-1,limit,limit+1,(1<<63)-1):
                self.assertEqual(fn(0,value), value*n if 0 < value <= limit else value)
        finally:
            mem.close()

    def test_external_overlap(self):
        cave = 0x8d4000
        for at in (0x8d2ea0, 0x8d30b1, 0x8d3baf, 0x8d3cb3, cave+31):
            with self.assertRaisesRegex(ValueError, 'conflicts'):
                patches.verify_xp_external_writes([(at,b'\\x90')], cave)
        patches.verify_xp_external_writes([(0x100,b'\\x90')], cave)

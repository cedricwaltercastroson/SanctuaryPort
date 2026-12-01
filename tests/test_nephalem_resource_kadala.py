"""Exact-build patch tests; not a substitute for live skill/vendor testing."""
import ctypes
import itertools
import mmap
import os
import platform
import struct
import unittest
from pathlib import Path
from paths import ROOT
import patches

XML = ROOT / 'patches/Diablo_III.xml'
SFO = {'TITLE_ID':'CUSA00242','APP_VER':'01.47'}
R, K = patches.RESOURCE_MODE, patches.KADALA_MODE

class ResourceKadalaTests(unittest.TestCase):
    def test_default_off_independent_and_offline(self):
        for key, name in [('mod_unlimited_resources',R),('mod_free_kadala',K)]:
            self.assertNotIn(name,patches.native_gameplay_names([name],{},SFO,'0'))
            self.assertEqual(patches.native_gameplay_names([],{key:'1'},SFO,'0'),[name])
            with self.assertRaises(ValueError):
                patches.native_gameplay_names([],{key:'1'},SFO,'1')
            with self.assertRaises(ValueError):
                patches.verify_resource_kadala_elf([name],b'wrong',True)

    @unittest.skipUnless(os.environ.get('NEPHALEM_AUDIT_ELF'),'local owned ELF required')
    def test_actual_elf_every_toggle_combination(self):
        elf=Path(os.environ['NEPHALEM_AUDIT_ELF']).read_bytes()
        image,segments,regions=patches.eboot_image(elf),patches.eboot_segments(elf),patches.cave_regions(elf)
        for god,res,kad in itertools.product(('0','1'),repeat=3):
            ini={**dict.fromkeys(('xp_multiplier','gold_multiplier','damage_multiplier','legendary_multiplier','set_multiplier'),'1000'),
                 'mod_god_mode':god,'mod_unlimited_resources':res,'mod_free_kadala':kad}
            names=patches.native_gameplay_names([],ini,SFO,'0')
            patches.verify_resource_kadala_elf(names,elf,True)
            skipped,caves={},{}
            writes=patches.compile_patches(XML,names,'01.47',segments,image,skipped,regions,caves=caves)
            self.assertFalse(skipped)
            patches.verify_resource_kadala_writes(names,writes,caves)
            patches.verify_reward_multiplier_writes(patches.reward_multiplier_requests(names),writes,caves,names)
            self.assertEqual('resource_lock' in caves,res=='1')
            self.assertEqual((patches.KADALA_PRICE,b'\x31\xdb\x90') in writes,kad=='1')
            if god=='1': patches.verify_god_writes(writes,caves)
            if res=='1' or kad=='1':
                expected=patches.resource_kadala_expected(names,caves)
                with self.assertRaises(ValueError):
                    patches.verify_resource_kadala_writes(names,[w for w in writes if w!=expected[0]],caves)
                with self.assertRaises(ValueError):
                    patches.verify_resource_kadala_conflicts(names,[(expected[0][0],b'\x90')],caves)
        for name,site in [(R,patches.RESOURCE_OPERAND),(K,patches.KADALA_PRICE)]:
            altered=bytearray(image); altered[site]^=1
            skipped,caves={},{}
            writes=patches.compile_patches(XML,[name],'01.47',segments,bytes(altered),skipped,regions,caves=caves)
            self.assertIn(name,skipped)
            with self.assertRaises(ValueError): patches.verify_resource_kadala_writes([name],writes,caves)

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','AMD64'),'SysV x64')
    def test_native_resource_stub(self):
        mem=mmap.mmap(-1,0xad0000,prot=mmap.PROT_READ|mmap.PROT_WRITE|mmap.PROT_EXEC)
        try:
            cave=0x10000
            # Synthetic caller sets the two native callee-saved registers (pool/type).
            # Helpers enforce stack alignment, clobber volatile registers, and
            # return different maxima per pool; setter records original arguments.
            wrapper=bytearray.fromhex('5341574883ec0889f34189d7c1e60c09d6e8000000004883c408415f5bc3')
            struct.pack_into('<i',wrapper,0x12,cave-(0x20000+0x16))
            index=bytes.fromhex('4889e083e00f83f808750983ff2a750431c0eb05b8ffffffffbfccccccccbeccccccccbaccccccccc5f857c0c3')
            getter=bytes.fromhex('4889e083e00f83f808752189f025ff0f00003d990000007513c1ee0c83fe08770bc5fa1084b754010000eb04c5f857c0bfccccccccbeccccccccbaccccccccc3')
            setter=bytes.fromhex('897704895708c3')
            for at,data in [(cave,patches.resource_stub(cave)),(0x20000,wrapper),(0xa8b4f0,index),(0x4e8940,getter),(0x4e8990,setter)]:
                mem[at:at+len(data)]=data
            addr=ctypes.addressof(ctypes.c_char.from_buffer(mem))
            call=ctypes.CFUNCTYPE(ctypes.c_float,ctypes.c_void_p,ctypes.c_uint32,ctypes.c_uint32,ctypes.c_float)(addr+0x20000)
            class Actor(ctypes.Structure):
                _fields_=[('ident',ctypes.c_uint32),('key',ctypes.c_uint32),('flag',ctypes.c_uint32),('pad',ctypes.c_char*(0x150-12)),('hp',ctypes.c_float),('maxima',ctypes.c_float*9)]
            for pool in range(9):
                actor=Actor(42,0,0,b'',100.,(ctypes.c_float*9)(*range(100,109)))
                self.assertEqual(call(ctypes.byref(actor),pool,0x96,0.),100.+pool)
                self.assertEqual((actor.key,actor.flag),(pool<<12|0x96,0x96))
            for ident,hp,maximum,pool,attr in [(17,100.,100.,1,0x96),(42,0.,100.,1,0x96),(42,100.,0.,1,0x96),(42,100.,-1.,1,0x96),(42,100.,float('inf'),1,0x96),(42,100.,float('nan'),1,0x96),(42,100.,100.,9,0x96),(42,100.,100.,1,0x97)]:
                actor=Actor(ident,0,0,b'',hp,(ctypes.c_float*9)(*([maximum]*9)))
                self.assertEqual(call(ctypes.byref(actor),pool,attr,25.),25.)
                self.assertEqual((actor.key,actor.flag),(pool<<12|attr,attr))
        finally: mem.close()

"""Host tests for the native conditional Ancient/Primal quality multipliers."""
import ctypes
import math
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
SITES = {'ancient_multiplier': (0x9cc086,'ancient_scale'), 'primal_multiplier': (0x9cc186,'primal_scale')}

class QualityTests(unittest.TestCase):
    def test_selection_and_gates(self):
        for key, choices in patches.NATIVE_QUALITY_CHOICES.items():
            self.assertEqual(patches.native_gameplay_names(list(choices.values()), {}, SFO, '0'), [])
            for n, name in choices.items():
                self.assertEqual(patches.native_gameplay_names([], {key:n}, SFO, '0'), [name])
                self.assertIn(name, patches.available_patches(XML,'01.47'))
                with self.assertRaises(ValueError): patches.native_gameplay_names([], {key:n}, SFO, '1')
                with self.assertRaises(ValueError): patches.native_gameplay_names([], {key:n}, {}, '0')
            with self.assertRaises(ValueError): patches.verify_native_gameplay(list(choices.values()), SFO, '0')
            with self.assertRaises(ValueError): patches.verify_reward_multiplier_elf({key}, b'wrong', True)
            with self.assertRaises(ValueError): patches.verify_reward_multiplier_elf({key}, b'wrong', False)

    @unittest.skipUnless(os.environ.get('NEPHALEM_AUDIT_ELF'), 'local owned audit ELF required')
    def test_actual_elf(self):
        elf=Path(os.environ['NEPHALEM_AUDIT_ELF']).read_bytes()
        image,segments,regions=patches.eboot_image(elf),patches.eboot_segments(elf),patches.cave_regions(elf)
        old={**dict.fromkeys(patches.NATIVE_GAMEPLAY_MODS,'1'), **dict.fromkeys(('xp_multiplier','gold_multiplier','damage_multiplier','legendary_multiplier','set_multiplier'),'1000')}
        def compile(ini, img=image):
            names=patches.native_gameplay_names([],ini,SFO,'0')
            requests=patches.reward_multiplier_requests(names)
            patches.verify_reward_multiplier_elf(requests,elf,True)
            caves,skipped={},{}
            writes=patches.compile_patches(XML,names,'01.47',segments,img,skipped,regions,caves=caves)
            return names,requests,writes,caves,skipped
        base,_,bw,bc,sk=compile(old); self.assertFalse(sk)
        for key,choices in patches.NATIVE_QUALITY_CHOICES.items():
            site,cname=SITES[key]
            for n in choices:
                names,req,w,c,sk=compile({key:n})
                self.assertFalse(sk); self.assertEqual(len(w),3 if key=='primal_multiplier' else 2)
                self.assertEqual((0x9cc168,b'\x90\x90') in w,key=='primal_multiplier')
                if key=='primal_multiplier':
                    with self.assertRaises(ValueError): patches.verify_reward_multiplier_writes(req,[x for x in w if x[0]!=0x9cc168],c,names)
                patches.verify_reward_multiplier_writes(req,w,c,names)
                self.assertEqual(dict(w)[c[cname]],patches.quality_stub(key,int(n),c[cname]))
                with self.assertRaises(ValueError): patches.verify_reward_multiplier_writes(req,w[:-1],c,names)
                with self.assertRaises(ValueError): patches.verify_reward_external_writes(req,[(site,b'\x90')],c)
            changed=bytearray(image); changed[site]^=1
            names,req,w,c,sk=compile({key:'1000'},bytes(changed))
            self.assertTrue(sk)
            with self.assertRaises(ValueError): patches.verify_reward_multiplier_writes(req,w,c,names)
        changed=bytearray(image); changed[0x9cc168]^=1
        names,req,w,c,sk=compile({'primal_multiplier':'1000'},bytes(changed))
        self.assertTrue(sk); self.assertFalse(w)
        with self.assertRaises(ValueError): patches.verify_reward_multiplier_writes(req,w,c,names)
        for a,p in [('1','1'),('1000','1'),('1','1000'),('1000','1000')]:
            names,req,w,c,sk=compile({**old,'ancient_multiplier':a,'primal_multiplier':p})
            self.assertFalse(sk)
            patches.verify_reward_multiplier_writes(req,w,c,names)
            patches.verify_god_writes(w,c)
            patches.verify_resource_kadala_writes(names,w,c)
            self.assertTrue(all(x in w for x in bw))
            self.assertTrue(all(c[k]==v for k,v in bc.items()))
            self.assertEqual('ancient_scale' in c,a!='1')
            self.assertEqual('primal_scale' in c,p!='1')
            self.assertEqual((0x9cc168,b'\x90\x90') in w,p!='1')

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','AMD64'),'SysV x64')
    def test_native_threshold_stubs(self):
        if ' avx ' not in Path('/proc/cpuinfo').read_text().replace('\n',' '): self.skipTest('AVX unavailable')
        fn=ctypes.CFUNCTYPE(ctypes.c_float,ctypes.c_float)
        for key, choices in patches.NATIVE_QUALITY_CHOICES.items():
            for n in choices:
                stub=bytearray(patches.quality_stub(key,int(n),0x10000))
                struct.pack_into('<i',stub,32,48-36)
                epilogue=(b'\xc5\xf8\x28\xc1' if key=='primal_multiplier' else b'')+b'\xc9\xc3'
                code=bytes.fromhex('554889e54883ec30c5fa1145dc')+stub+epilogue
                with mmap.mmap(-1,4096,prot=mmap.PROT_READ|mmap.PROT_WRITE|mmap.PROT_EXEC) as mem:
                    mem.write(code)
                    call=fn(ctypes.addressof(ctypes.c_char.from_buffer(mem)))
                    for value in (-1.,-0.,0.,0.00001,0.001,0.1,0.5,1.,2.,float('nan')):
                        actual=call(value)
                        if math.isnan(value): self.assertTrue(math.isnan(actual))
                        else:
                            stock=ctypes.c_float(value).value
                            expected=min(1.,ctypes.c_float(stock*int(n)).value) if stock>0 else stock
                            self.assertEqual(actual,expected)

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','AMD64'),'SysV x64')
    def test_native_progression_branch(self):
        fn=ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_int,ctypes.c_int)
        # cmp edi,esi; jl (or nop nop); return 1 on fallthrough, 0 on reject.
        for branch in (b'\x7c\x06', b'\x90\x90'):
            code=b'\x39\xf7'+branch+b'\xb8\x01\x00\x00\x00\xc3\x31\xc0\xc3'
            with mmap.mmap(-1,4096,prot=mmap.PROT_READ|mmap.PROT_WRITE|mmap.PROT_EXEC) as mem:
                mem.write(code); call=fn(ctypes.addressof(ctypes.c_char.from_buffer(mem)))
                for value in (0,69,70,71):
                    self.assertEqual(call(value,70),int(branch==b'\x90\x90' or value>=70))

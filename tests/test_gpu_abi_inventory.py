"""Static inventory checks: not a renderer build or a GPU execution test."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]


class GpuAbiInventory(unittest.TestCase):
    def test_registered_exports_match_source_and_assembly(self):
        expected = {}
        for group, relative in (
            ('gnm', 'gnmdriver/gnmdriver.cpp'),
            ('videoout', 'videoout/video_out.cpp'),
            ('equeue', 'kernel/equeue.cpp'),
            ('avplayer', 'avplayer/avplayer.cpp'),
        ):
            source = (ROOT / 'gpu/shadps4/core/libraries' / relative).read_text()
            source = re.sub(r'//[^\n]*|/\*.*?\*/', '', source, flags=re.S)
            registered = set(re.findall(r'(?:LIB_FUNCTION\(|SANC_GPU_REGISTER\(\w+,\s*)"[^"\n]+"[^;]+?,\s*(\w+)\s*\);', source))
            signatures = dict(re.findall(r'PS4_SYSV_ABI\s+(\w+)\s*\(([^)]*)\)\s*\{', source))
            if group == 'avplayer':
                self.assertIn('sceAvPlayerVprintf(const char* format, const void* args)', source)
                signatures['sceAvPlayerVprintf'] = 'const char* format, const void* args'
            entries = re.findall(r'SANC_GPU_(SCALAR|MIXED)\(' + group + r', (\w+), (\d+)\)', source)
            self.assertEqual(len(entries), len(registered))
            self.assertEqual({name for _, name, _ in entries}, registered)
            for mode, name, count in entries:
                args = signatures[name].strip()
                self.assertEqual(int(count), len(args.split(',')) if args else 0)
                mixed = bool(re.search(r'\b(float|f32|double|f64|va_list)\b|\.\.\.', args))
                self.assertEqual(mode == 'MIXED', mixed)
                expected[f'{group}_{name}'] = (mode, int(count))
        asm = (ROOT / 'src/abi/gpu_driver_bridge.asm').read_text()
        actual = {}
        for name, host, count in re.findall(r'SANC_SCALAR_BRIDGE sanc_gpu_guest_(\w+), sanc_gpu_host_(\w+), (\d+)', asm):
            self.assertEqual(name, host)
            self.assertNotIn(name, actual)
            actual[name] = ('SCALAR', int(count))
        for name, host in re.findall(r'SANC_GPU_GAMMA_BRIDGE sanc_gpu_guest_(\w+), sanc_gpu_host_(\w+)', asm):
            self.assertEqual(name, host)
            self.assertNotIn(name, actual)
            actual[name] = ('MIXED', 2)
        self.assertEqual(actual, expected)
        self.assertEqual(len(actual), 321)


if __name__ == '__main__':
    unittest.main()

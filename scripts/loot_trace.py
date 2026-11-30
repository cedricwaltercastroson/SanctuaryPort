#!/usr/bin/env python3
"""NEPHALEM v0.8.67 diagnostic candidate; no gameplay modifications.
Run in repository root while offline game is loaded, using 64-bit Python.
Requires x64 CDB (Windows SDK Debugging Tools), not a runtime rebuild.
"""
import argparse
import ctypes as C
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

SHA256 = '6583c597564656ea4b8014cfd19d2516504894a109b517bed98794ebbbd1574b'
ANCHOR = 0x9d1ce0
# Audited ELF virtual addresses, not preferred host addresses.
SIGNATURES = {
    ANCHOR: '55 48 89 e5 41 57 41 56 41 55 41 54 53 48 83 ec 48 48 8b 05 d0 68 a3 00',
    0x9cde0e: '83 78 24 00 c5 fa 11 85 50 ff ff ff 48 89 85 38 ff ff ff',
    0x9d5d98: 'c5 fa 11 45 bc 41 83 7f 24 00 0f 94 c0 20 d0',
    0x9d1dfa: '8b 98 64 01 00 00 83 fa 06 77 12 8b 4d 30 85 c9',
    0x9d1e52: '44 89 f8 48 83 c4 48 5b 41 5c 41 5d 41 5e 41 5f 5d c3',
    0x9d67a3: '83 7d d4 00 b8 ff ff ff ff 0f 8e c1 00 00 00',
    0x9d6cf6: '83 bd 5c ff ff ff 00 41 bd ff ff ff ff 0f 8e 6f 01 00 00',
}
SIGNATURES = {k: bytes.fromhex(v) for k, v in SIGNATURES.items()}
MODES = {
    'legendary': [
        (0x9cde0e, r'.printf \"LEG_A ip=%p contextflag=%x\\n\", @rip, dwo(@rax+0x24); r xmm0'),
        (0x9d5d98, r'.printf \"LEG_B ip=%p contextflag=%x\\n\", @rip, dwo(@r15+0x24); r xmm0'),
    ],
    'set': [
        (0x9d1dfa, r'.printf \"DEF id=%08x set=%08x raw=%d caller=%p\\n\", dwo(@rbp-0x3c), dwo(@rax+0x84), dwo(@rax+0x164), poi(@rbp+8)'),
        (0x9d1e52, r'.printf \"WEIGHT accepted=%d caller=%p\\n\", @r15d, poi(@rbp+8)'),
        (0x9d67a3, r'.printf \"POOL_A count=%d total=%d\\n\", dwo(@rbp-0x2c), dwo(@rbp-0x50)'),
        (0x9d6cf6, r'.printf \"POOL_B count=%d total=%d\\n\", dwo(@rbp-0xa4), dwo(@rbp-0xb8)'),
    ],
}


def verify_elf(path):
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != SHA256:
        raise ValueError('ELF fingerprint mismatch; refusing trace')
    for addr, sig in SIGNATURES.items():
        if raw[0x4000+addr:0x4000+addr+len(sig)] != sig:
            raise ValueError(f'ELF signature mismatch at {addr:#x}')


def commands(base, mode, limit):
    lines = ['.expr /s masm', f'.echo NEPHALEM loot diagnostic: {mode} base={base:#x} samples/site={limit}']
    for i, (addr, body) in enumerate(MODES[mode]):
        lines.append(f'r @$t{i} = 0')
        lines.append(f'ba{i} e 1 {base+addr:#x} "{body}; r @$t{i} = @$t{i}+1; .if (@$t{i} >= 0n{limit}) {{bd {i}}}; gc"')
    return '\n'.join(lines + ['bl', '.echo Verify all breakpoints are enabled before typing g.', ''])


def process_base(pid, explicit=None):
    if os.name != 'nt' or C.sizeof(C.c_void_p) != 8:
        raise ValueError('Requires 64-bit Python on Windows')
    from ctypes import wintypes as W
    k = C.WinDLL('kernel32', use_last_error=True)
    class MBI(C.Structure):
        _fields_ = [('BaseAddress', C.c_void_p), ('AllocationBase', C.c_void_p),
                    ('AllocationProtect', W.DWORD), ('PartitionId', W.WORD),
                    ('RegionSize', C.c_size_t), ('State', W.DWORD),
                    ('Protect', W.DWORD), ('Type', W.DWORD)]
    k.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
    k.OpenProcess.restype = W.HANDLE
    k.CloseHandle.argtypes = [W.HANDLE]
    k.QueryFullProcessImageNameW.argtypes = [W.HANDLE,W.DWORD,W.LPWSTR,C.POINTER(W.DWORD)]
    k.ReadProcessMemory.argtypes = [W.HANDLE,C.c_void_p,C.c_void_p,C.c_size_t,C.POINTER(C.c_size_t)]
    k.VirtualQueryEx.argtypes = [W.HANDLE,C.c_void_p,C.POINTER(MBI),C.c_size_t]
    k.VirtualQueryEx.restype = C.c_size_t
    h = k.OpenProcess(0x1000 | 0x400 | 0x10, False, pid)
    if not h:
        raise OSError(C.get_last_error(), 'OpenProcess failed')
    def read(addr, size):
        buf = C.create_string_buffer(size)
        got = C.c_size_t()
        if not k.ReadProcessMemory(h, addr, buf, size, C.byref(got)) or got.value != size:
            return b''
        return buf.raw
    def matches(base):
        return base >= 0 and all(read(base+a,len(s)) == s for a,s in SIGNATURES.items())
    try:
        name = C.create_unicode_buffer(32768)
        n = W.DWORD(len(name))
        if not k.QueryFullProcessImageNameW(h,0,name,C.byref(n)) or Path(name.value).name.lower() != 'nephalemruntime.exe':
            raise ValueError('PID is not NephalemRuntime.exe')
        if explicit is not None:
            if not matches(explicit):
                raise ValueError('Explicit base failed live signature checks')
            return explicit
        # Search only committed readable executable regions, with bounded chunks.
        sig = SIGNATURES[ANCHOR]
        found = set()
        pos = 0
        while pos < 0x800000000000:
            mbi = MBI()
            if not k.VirtualQueryEx(h,pos,C.byref(mbi),C.sizeof(mbi)):
                break
            start = int(mbi.BaseAddress or 0)
            end = start + mbi.RegionSize
            if end <= pos:
                break
            if mbi.State == 0x1000 and not mbi.Protect & 0x100 and mbi.Protect & 0xff in (0x20,0x40,0x80):
                tail = b''
                for offset in range(start,end,1024*1024):
                    chunk = read(offset,min(1024*1024,end-offset))
                    blob = tail + chunk
                    ix = blob.find(sig)
                    while ix >= 0:
                        base = offset-len(tail)+ix-ANCHOR
                        if matches(base):
                            found.add(base)
                        ix = blob.find(sig,ix+1)
                    tail = blob[-(len(sig)-1):] if chunk else b''
            pos = end
        if len(found) != 1:
            raise ValueError(f'Expected one signature-verified guest base; found {len(found)}')
        return found.pop()
    finally:
        k.CloseHandle(h)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--pid',type=int)
    p.add_argument('--mode', choices=MODES, default='legendary')
    p.add_argument('--label', default='natural')
    p.add_argument('--limit',type=int,default=32)
    p.add_argument('--base',type=lambda s:int(s,0))
    p.add_argument('--cdb',type=Path)
    p.add_argument('--elf',type=Path,default=Path('out/eboot.elf'))
    p.add_argument('--self-test',action='store_true')
    a = p.parse_args()
    if a.self_test:
        for mode, sites in MODES.items():
            assert 0 < len(sites) <= 4
            s = commands(0x400000,mode,32)
            for i,(addr,_) in enumerate(sites):
                assert addr in SIGNATURES and f'ba{i} e 1 {0x400000+addr:#x}' in s
                assert f'bd {i}' in s
            assert s.count('; gc"') == len(sites)
        print('PASS: command generation, address relocation and breakpoint cap')
        return
    if not a.pid or a.pid <= 0 or not 1 <= a.limit <= 128:
        p.error('positive --pid and --limit 1..128 required')
    if not a.label.isascii() or not a.label.replace('-','').replace('_','').isalnum():
        p.error('label must be ASCII alphanumeric, hyphen or underscore')
    verify_elf(a.elf)
    cdb = a.cdb or shutil.which('cdb.exe')
    if not cdb:
        cdb = Path(os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)'))/'Windows Kits/10/Debuggers/x64/cdb.exe'
    if not Path(cdb).is_file():
        raise ValueError('x64 CDB not found; install Windows SDK Debugging Tools or pass --cdb')
    base = process_base(a.pid,a.base)
    log = Path(f'NEPHALEM_Loot_{a.mode}_{a.label}.log').resolve()
    if log.exists():
        raise ValueError(f'Log already exists: {log}; choose another label')
    print(f'Verified guest base {base:#x}; attaching to PID {a.pid}.',flush=True)
    print('Offline disposable save only. At CDB prompt inspect bl, then type g. Break with Ctrl+C in CDB; type bc * then qd to detach. Do not use q.',flush=True)
    with tempfile.TemporaryDirectory(prefix='nephalem-loot-') as tmp:
        script = Path(tmp)/'trace.txt'
        script.write_text(commands(base,a.mode,a.limit),encoding='ascii')
        return subprocess.call([str(cdb),'-pd','-p',str(a.pid),'-cf',str(script),'-logo',str(log)])


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ValueError,OSError) as e:
        raise SystemExit(str(e))

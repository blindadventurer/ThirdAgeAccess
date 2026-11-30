"""fdump.py: copy the 32 MB guest RAM of the running TEST copy to a file, through Frida (about a second).

  python tools\\fdump.py PID OUT.bin
Catches the rdram pointer at the camera update func_0x1aabb8 (called every frame), then reads it all.
"""
import os
import subprocess
import sys
import time

import frida

NM = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\kit\ucrt64\bin\nm.exe'
EXE = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game_test\tta.exe'
MANGLED = '_Z13func_0x1aabb8PhP12R5900ContextP7Runtime'


def rva_of(name):
    for line in subprocess.run([NM, EXE], capture_output=True, text=True).stdout.splitlines():
        if line.endswith(' ' + name):
            return int(line.split()[0], 16) - 0x140000000
    sys.exit('no symbol ' + name)


def main():
    pid, out = int(sys.argv[1]), sys.argv[2]
    js = '''
    const addr = Process.getModuleByName('tta.exe').base.add(%d);
    let rd = null;
    const h = Interceptor.attach(addr, { onEnter(args) { if (rd === null) rd = args[0]; } });
    rpc.exports = {
      ready() { return rd !== null; },
      unhook() { h.detach(); },
      chunk(off, n) { return rd.add(off).readByteArray(n); },
    };
    ''' % rva_of(MANGLED)
    s = frida.attach(pid)
    sc = s.create_script(js)
    sc.load()
    t0 = time.time()
    while not sc.exports_sync.ready() and time.time() - t0 < 10:
        time.sleep(0.05)
    sc.exports_sync.unhook()
    chunks = {}
    for off in range(0, 0x2000000, 0x100000):
        chunks[off] = sc.exports_sync.chunk(off, 0x100000)
    with open(out, 'wb') as f:
        for off in sorted(chunks):
            f.write(chunks[off])
    print('wrote', out, sum(len(c) for c in chunks.values()), 'bytes', flush=True)
    os._exit(0)  # session.detach() hung after an Interceptor detach (2026-11-28); the agent goes with the session


main()

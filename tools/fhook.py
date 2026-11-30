"""fhook.py: Frida probe of a recompiled guest function in the running TEST copy (never the player's game).

  python tools\\fhook.py PID FUNC_HEX SECONDS [JS_FILE]
Hooks func_0x<FUNC>(rdram, ctx, rt) in game_test\\tta.exe (the port build keeps symbols; nm gives the address).
Default handler prints the guest argument registers a0..t1 once per distinct a2 value. A JS_FILE replaces the
onEnter body; it sees `rd` (rdram NativePointer), `ctx`, helpers `g(n)` (guest register low word), `r32(a)`,
`rf(a)`, `seen` (an object), and send().
R5900Context: r[32] of 16 bytes each from offset 0 (a0 = r4 at 0x40).
"""
import subprocess
import sys
import time

import frida

NM = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\kit\ucrt64\bin\nm.exe'
EXE = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game_test\tta.exe'

pid, func, secs = int(sys.argv[1]), sys.argv[2].lower().removeprefix('0x'), float(sys.argv[3])
body = open(sys.argv[4], encoding='utf-8').read() if len(sys.argv) > 4 else '''
  const k = g(6).toString(16);
  if (!seen[k]) { seen[k] = 1; send([g(4), g(5), g(6), g(7), g(8), g(9)].map(x => x.toString(16)).join(' ')); }
'''
mangled = '_Z%dfunc_0x%sPhP12R5900ContextP7Runtime' % (len('func_0x' + func), func)
rva = None
for line in subprocess.run([NM, EXE], capture_output=True, text=True).stdout.splitlines():
    if line.endswith(' ' + mangled):
        rva = int(line.split()[0], 16) - 0x140000000
if rva is None:
    sys.exit('no symbol ' + mangled)

js = '''
const addr = Process.getModuleByName('tta.exe').base.add(%d);
const seen = {};
let rd = null, ctx = null;
function g(n) { return ctx.add(n * 16).readU32(); }
function r32(a) { return rd.add(a & 0x1ffffff).readU32(); }
function rf(a) { return rd.add(a & 0x1ffffff).readFloat(); }
send('hook at ' + addr);
Interceptor.attach(addr, { onEnter(args) { rd = args[0]; ctx = args[1];
%s
} });
''' % (rva, body)

session = frida.attach(pid)
script = session.create_script(js)
script.on('message', lambda m, d: print(m.get('payload', m), flush=True))
script.load()
time.sleep(secs)
import os
os._exit(0)  # session.detach() can hang after hooks; leaving ends the agent

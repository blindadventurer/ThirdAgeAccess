"""fcount.py: count calls of several recompiled guest functions in the running TEST copy, through Frida.

  python tools\\fcount.py PID SECONDS FUNC_HEX [FUNC_HEX ...]
Prints each function's call count and the first distinct a0..a2 guest arguments (up to 4 per function).
"""
import os
import subprocess
import sys
import time

import frida

NM = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\kit\ucrt64\bin\nm.exe'
EXE = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game_test\tta.exe'

pid, secs = int(sys.argv[1]), float(sys.argv[2])
funcs = [f.lower().removeprefix('0x').lstrip('0') for f in sys.argv[3:]]
syms = {}
for line in subprocess.run([NM, EXE], capture_output=True, text=True).stdout.splitlines():
    parts = line.split()
    if len(parts) == 3 and parts[2].startswith('_Z') and 'func_0x' in parts[2] and parts[2].endswith('PhP12R5900ContextP7Runtime'):
        name = parts[2].split('func_0x', 1)[1].split('Ph', 1)[0]
        syms[name] = int(parts[0], 16) - 0x140000000
hooks = [(f, syms[f]) for f in funcs if f in syms]
missing = [f for f in funcs if f not in syms]
if missing:
    print('no symbol:', ' '.join(missing))
js = '''
const base = Process.getModuleByName('tta.exe').base;
const counts = {}, args = {};
for (const [name, rva] of %s) {
  counts[name] = 0; args[name] = [];
  Interceptor.attach(base.add(rva), { onEnter(a) {
    counts[name]++;
    if (args[name].length < 4) {
      const c = a[1];
      const s = [4, 5, 6].map(n => c.add(n * 16).readU32().toString(16)).join(' ');
      if (args[name].indexOf(s) < 0) args[name].push(s);
    }
  } });
}
rpc.exports = { get() { return [counts, args]; } };
''' % repr([list(h) for h in hooks]).replace("'", '"')
s = frida.attach(pid)
sc = s.create_script(js)
sc.load()
time.sleep(secs)
counts, args = sc.exports_sync.get()
for f, _ in hooks:
    print('%8s %7d  %s' % (f, counts[f], ' | '.join(args[f])))
sys.stdout.flush()
os._exit(0)  # session.detach() can hang after hooks

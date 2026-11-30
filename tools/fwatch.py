"""fwatch.py: which recompiled guest functions write a guest RAM range, in the running TEST copy (Frida).

  python tools\\fwatch.py PID GUEST_ADDR LENGTH SECONDS
Arms MemoryAccessMonitor on the native page of the range again after every hit, keeps accesses that write inside the
range, maps the native instruction to its func_0x/body_0x symbol (nm of game_test\\tta.exe) and prints the counts.
Each hit costs a page fault: keep SECONDS short.
"""
import bisect
import os
import subprocess
import sys
import time

import frida

NM = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\kit\ucrt64\bin\nm.exe'
EXE = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game_test\tta.exe'

pid, guest, length, secs = int(sys.argv[1]), int(sys.argv[2], 16), int(sys.argv[3], 0), float(sys.argv[4])
syms = []
for line in subprocess.run([NM, '-C', EXE], capture_output=True, text=True).stdout.splitlines():
    parts = line.split(' ', 2)
    if len(parts) == 3 and parts[1] in ("t", "T") and parts[0]:
        syms.append((int(parts[0], 16) - 0x140000000, parts[2]))
syms.sort()
starts = [s[0] for s in syms]

js = '''
const base = Process.getModuleByName('tta.exe').base;
let rd = null;
const cam = base.add(%d);
const h = Interceptor.attach(cam, { onEnter(a) { if (rd === null) rd = a[0]; } });
const hits = {};
let total = 0;
function arm() {
  const lo = rd.add(%d), hi = lo.add(%d);
  MemoryAccessMonitor.enable({ base: lo, size: %d }, { onAccess(d) {
    if (d.operation === 'write' && d.address.compare(lo) >= 0 && d.address.compare(hi) < 0) {
      const k = d.from.sub(base).toString();
      hits[k] = (hits[k] || 0) + 1; total++;
    }
    setTimeout(arm, 0);
  } });
}
rpc.exports = {
  start() { if (rd === null) return false; h.detach(); arm(); return true; },
  stop() { MemoryAccessMonitor.disable(); return [total, hits]; },
};
''' % (0, guest & 0x1ffffff, length, length)


def rva_of(name):
    for a, n in syms:
        if n.startswith(name + '('):
            return a
    sys.exit('no symbol ' + name)


js = js.replace('base.add(0)', 'base.add(%d)' % rva_of('func_0x1aabb8'), 1)
s = frida.attach(pid)
sc = s.create_script(js)
sc.load()
t0 = time.time()
while not sc.exports_sync.start():
    time.sleep(0.05)
    if time.time() - t0 > 10:
        sys.exit('no rdram')
time.sleep(secs)
total, hits = sc.exports_sync.stop()
print('writes in range:', total)
byfunc = {}
for k, n in hits.items():
    r = int(k, 16)
    i = bisect.bisect_right(starts, r) - 1
    name = syms[i][1] if i >= 0 else '?'
    byfunc.setdefault(name, []).append((n, '%x+%x' % (syms[i][0], r - syms[i][0])))
for name, v in sorted(byfunc.items(), key=lambda kv: -sum(n for n, _ in kv[1])):
    print('%6d  %s  %s' % (sum(n for n, _ in v), name[:70], ' '.join(x for _, x in v[:4])))
sys.stdout.flush()
os._exit(0)

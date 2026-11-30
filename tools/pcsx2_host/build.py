"""build.py: builds pcsx2_host.exe and our xinput1_3.dll (PCSX2's XInput wrapper) with the port kit's g++.

  python -I tools\\pcsx2_host\\build.py            build both into tools\\pcsx2_host
  python -I tools\\pcsx2_host\\build.py --dev      also copy them into the dev emulator (tools\\pcsx2_dev)
  python -I tools\\pcsx2_host\\build.py --player   also copy them into the player's emulator (pcsx2\\host, pcsx2\\)

pcsx2_host.exe cannot be replaced while it runs: close that emulator first (the host quits with it).
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
KIT = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\kit\ucrt64\bin'


def env():
    e = dict(os.environ, PATH=KIT + os.pathsep + os.environ.get('PATH', ''))
    prefix = os.path.dirname(KIT)
    gcc = os.path.join(prefix, 'lib', 'gcc')
    versions = sorted(os.path.join(gcc, t, v) for t in os.listdir(gcc) for v in os.listdir(os.path.join(gcc, t)))
    e['GCC_EXEC_PREFIX'] = gcc.replace('\\', '/') + '/'
    e['LIBRARY_PATH'] = os.pathsep.join(p.replace('\\', '/') for p in versions + [
        os.path.join(prefix, 'x86_64-w64-mingw32', 'lib'), os.path.join(prefix, 'lib')] if os.path.isdir(p))
    return e


def run(cmd):
    r = subprocess.run(cmd, env=env(), capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
        sys.exit('build failed: ' + os.path.basename(cmd[-1]))
    if r.stderr.strip():
        print(r.stderr)


def main():
    gpp = os.path.join(KIT, 'g++.exe')
    common = ['-std=c++20', '-O2', '-Wall', '-static', '-static-libgcc', '-static-libstdc++']
    host = os.path.join(HERE, 'pcsx2_host.exe')
    run([gpp, *common, '-municode', '-mwindows', os.path.join(HERE, 'pcsx2_host.cpp'), '-lpsapi', '-lws2_32', '-o', host])
    wrap = os.path.join(HERE, 'xinput1_3.dll')
    run([gpp, *common, '-shared', os.path.join(HERE, 'xinput_wrap.cpp'), os.path.join(HERE, 'xinput1_3.def'),
         '-o', wrap])
    print('built', host, 'and', wrap)
    targets = []
    if '--dev' in sys.argv:
        targets.append((os.path.join(ROOT, 'tools', 'pcsx2_dev'), os.path.join(HERE)))
    if '--player' in sys.argv:
        targets.append((os.path.join(ROOT, 'pcsx2'), os.path.join(ROOT, 'pcsx2', 'host')))
    for emu, hostdir in targets:
        shutil.copy2(wrap, os.path.join(emu, 'xinput1_3.dll'))
        if os.path.normcase(hostdir) != os.path.normcase(HERE):
            shutil.copy2(host, os.path.join(hostdir, 'pcsx2_host.exe'))
        print('copied into', emu)


if __name__ == '__main__':
    main()

"""deploy.py: builds access.dll with the port's own compiler kit and puts the mod into the game folder.

  python -I tools\\deploy.py          build + copy (works while the game runs: the loader hot-reloads access.dll)
  python -I tools\\deploy.py --dev    also turn the dev server on (game\\access\\dev.on)
  python -I tools\\deploy.py --nodev  turn it off

Files it places (Game folder changes in NOTEBOOK.md): game\\access\\access.dll, prism.dll,
third-party\\prism\\ (MPL-2.0 licence). The loader writes access\\loader.log and keeps copies in access\\loaded\\.
"""
import datetime
import hashlib
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KIT = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\kit\ucrt64\bin'
GAME = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game'
ACCESS = os.path.join(GAME, 'access')
SRC = os.path.join(ROOT, 'mod', 'src')
OUT = os.path.join(ROOT, 'mod', 'build')


def main():
    global ACCESS
    if '--test' in sys.argv:
        ACCESS = os.path.join(os.path.dirname(GAME), 'game_test', 'access')
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(ACCESS, exist_ok=True)
    sources = sorted(os.path.join(SRC, f) for f in os.listdir(SRC) if f.endswith('.cpp'))
    digest = hashlib.sha1(b''.join(open(s, 'rb').read() for s in sources)).hexdigest()[:10]
    stamp = datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S') + ' ' + digest
    dll = os.path.join(OUT, 'access.dll')
    env = dict(os.environ, PATH=KIT + os.pathsep + os.environ.get('PATH', ''))
    # As tta_build.py's configure_gcc_paths: the kit's GCC finds its startup objects and libraries only this way.
    prefix = os.path.dirname(KIT)
    gcc = os.path.join(prefix, 'lib', 'gcc')
    versions = sorted(os.path.join(gcc, t, v) for t in os.listdir(gcc) for v in os.listdir(os.path.join(gcc, t)))
    env['GCC_EXEC_PREFIX'] = gcc.replace('\\', '/') + '/'
    env['LIBRARY_PATH'] = os.pathsep.join(p.replace('\\', '/') for p in versions + [
        os.path.join(prefix, 'x86_64-w64-mingw32', 'lib'), os.path.join(prefix, 'lib')] if os.path.isdir(p))
    cmd = [os.path.join(KIT, 'g++.exe'), '-std=c++20', '-O2', '-shared', '-static-libgcc', '-static-libstdc++',
           '-finput-charset=UTF-8', '-fexec-charset=UTF-8', '-Wall', '-Wno-unused-function', '-I' + os.path.join(ROOT, 'lib', 'prism', 'include'),
           f'-DACCESS_BUILD_STAMP="{stamp}"', *sources, '-o', dll, '-lws2_32', '-Wl,-Bstatic', '-lwinpthread']
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
        sys.exit('build failed')
    if r.stderr.strip():
        print(r.stderr)
    print('built', dll, 'stamp', stamp)
    if '--build-only' in sys.argv:  # compile check while a test walk runs (a deploy would hot-reload mid-walk)
        return
    # access.dll last: the loader reloads when its time changes, so everything it needs is in place first.
    prism = os.path.join(ROOT, 'lib', 'prism')
    if not os.path.isfile(os.path.join(ACCESS, 'prism.dll')):
        shutil.copy2(os.path.join(prism, 'prism.dll'), os.path.join(ACCESS, 'prism.dll'))
        shutil.copytree(os.path.join(prism, 'third-party'), os.path.join(ACCESS, 'third-party'), dirs_exist_ok=True)
        print('copied prism.dll and its licence')
    if '--dev' in sys.argv:
        open(os.path.join(ACCESS, 'dev.on'), 'w').close()
        print('dev server on (access\\dev.on)')
    if '--nodev' in sys.argv and os.path.exists(os.path.join(ACCESS, 'dev.on')):
        os.remove(os.path.join(ACCESS, 'dev.on'))
        print('dev server off')
    # Baked maps of walked places (mod\maps\<level>.json): replaced on each deploy; the player's own
    # <level>.walked.json files are never touched.
    maps = os.path.join(ROOT, 'mod', 'maps')
    if os.path.isdir(maps):
        os.makedirs(os.path.join(ACCESS, 'maps'), exist_ok=True)
        for f in os.listdir(maps):
            if f.endswith('.json') and not f.endswith('.walked.json'):
                shutil.copy2(os.path.join(maps, f), os.path.join(ACCESS, 'maps', f))
                print('baked map', f)
    shutil.copy2(dll, os.path.join(ACCESS, 'access.dll'))
    # A fresh write time even when copy2 kept the build's: the loader compares it.
    os.utime(os.path.join(ACCESS, 'access.dll'))
    print('deployed', os.path.join(ACCESS, 'access.dll'))


if __name__ == '__main__':
    main()

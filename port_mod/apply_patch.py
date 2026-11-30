"""apply_patch.py: puts the access mod's loader into the port's source and rebuilds the game.

  python -I port_mod\\apply_patch.py            copy, patch, rebuild (the launcher's own build, incremental)
  python -I port_mod\\apply_patch.py --no-build copy and patch only

Run it again after every port update (unzipping a new release restores tta_port.cpp and tta_main.cpp). Idempotent:
each patch is marked "ThirdAgeAccess" and applied once. Refuses to run while tta.exe is running.
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
RELEASE = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo'
SOURCE = os.path.join(RELEASE, 'source')
RUNTIME = os.path.join(SOURCE, 'runtime')
DISC = r'C:\Games\TheThirdAge\disc\Lord of the Rings, The - The Third Age (USA).iso'
MARK = '// ThirdAgeAccess'


def patch(path, edits):
    text = open(path, encoding='utf-8').read()
    changed = False
    for anchor, insert, where in edits:
        if insert.strip() in text:
            continue
        if anchor not in text:
            sys.exit(f'{path}: anchor not found: {anchor!r} (the port changed: update apply_patch.py)')
        if where == 'after':
            text = text.replace(anchor, anchor + insert, 1)
        else:
            text = text.replace(anchor, insert + anchor, 1)
        changed = True
    if changed:
        open(path, 'w', encoding='utf-8', newline='\n').write(text)
    print(('patched ' if changed else 'already patched ') + path)


def game_running():
    out = subprocess.run(['tasklist', '/fi', 'imagename eq tta.exe', '/fo', 'csv', '/nh'], capture_output=True, text=True).stdout
    return 'tta.exe' in out.lower()


def main():
    no_stage = '--no-stage' in sys.argv
    if game_running() and not no_stage:
        sys.exit('tta.exe is running: close the game first (its exe cannot be replaced while it runs)')
    for name in ('tta_access.cpp', 'tta_access_api.h'):
        shutil.copy2(os.path.join(HERE, 'runtime', name), os.path.join(RUNTIME, name))
        print('copied', name)
    # tta_build.py deletes every source file its release list does not name (remove_stale_sources): list ours.
    listing = os.path.join(SOURCE, 'release_files.txt')
    names = open(listing, encoding='utf-8').read().split('\n')
    extra = [n for n in ('runtime/tta_access.cpp', 'runtime/tta_access_api.h') if n not in names]
    if extra:
        with open(listing, 'a', encoding='utf-8', newline='\n') as f:
            if names and names[-1] != '':
                f.write('\n')
            f.write('\n'.join(extra) + '\n')
        print('listed in release_files.txt:', ', '.join(extra))
    patch(os.path.join(RUNTIME, 'tta_port.cpp'), [
        ('    void installVu0Check(bozo::port::Registry &registry); // tta_vu0_check.cpp\n',
         f'    void installAccess(bozo::port::Registry &registry); {MARK}: tta_access.cpp\n', 'after'),
        ('        installDebug(registry); // 0x216118 (the graphics paths\' wait) is its once-a-frame hook\n',
         f'        installAccess(registry); {MARK}: after installDebug, its tick chained\n', 'after'),
    ])
    patch(os.path.join(RUNTIME, 'tta_main.cpp'), [
        ('int main(int argc, char **argv)\n',
         f'namespace tta {MARK}\n{{\n    void accessSetRam(uint8_t *rdram);\n'
         '    void accessWrapPad(bozo::libs::PadState &pad);\n}\n\n', 'before'),
        ('    tta::install(d.runtime(), registry);\n',
         f'    tta::accessSetRam(d.runtime().memory.ram()); {MARK}\n', 'after'),
        ('    auto run = [&]() -> int\n',
         f'    tta::accessWrapPad(host.libraries().pad); {MARK}: the mod may steer the controller\n\n', 'before'),
    ])
    if '--no-build' in sys.argv:
        return
    py = os.path.join(RELEASE, 'kit', 'python', 'python.exe')
    cmd = [py, '-I', '-X', 'utf8', os.path.join(SOURCE, 'tools', 'tta_build.py'), '--disc', DISC,
           '--out', os.path.join(RELEASE, 'build'), '--game', os.path.join(RELEASE, 'game')]
    if no_stage:
        cmd += ['--stop-after', 'compile']
    log = os.path.join(RELEASE, 'build', 'logs', 'access_build.log')
    print('building (log', log + ')')
    with open(log, 'w', encoding='utf-8') as out:
        r = subprocess.run(cmd, cwd=SOURCE, stdout=out, stderr=subprocess.STDOUT)
    tail = open(log, encoding='utf-8', errors='replace').read().splitlines()[-25:]
    print('\n'.join(tail))
    sys.exit(r.returncode)


if __name__ == '__main__':
    main()

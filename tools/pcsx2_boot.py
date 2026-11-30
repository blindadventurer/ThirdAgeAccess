r"""pcsx2_boot.py: bring the dev PCSX2 (US disc) from boot to free roam in the Eregion forest by replaying the port's
tools/pads/pad_explore.txt (frame:BUTTON/frames) in real time, then save a PCSX2 savestate.

  python -I tools\pcsx2_boot.py [SLOT]       (default slot 1)
Frames are taken at 60 a second from the moment the game's entry code is in RAM. Only the presses up to frame 13100
are replayed (after that the script walks the hero about); the US game state word 0x3a5294 (6 = exploring) is
read through PINE every few seconds and reported.
"""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'companion'))
import dev  # noqa: E402
import pine  # noqa: E402

PAD = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\source\tools\pads\pad_explore.txt'
NAMES = {'CROSS': 'cross', 'DOWN': 'down', 'UP': 'up', 'LEFT': 'left', 'RIGHT': 'right', 'START': 'start',
         'CIRCLE': 'circle', 'TRIANGLE': 'triangle'}


def main():
    slot = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    steps = []
    for line in open(PAD, encoding='utf-8'):
        line = line.strip()
        if not line or ':' not in line:
            continue
        frame, rest = line.split(':', 1)
        button = rest.split('/')[0]
        if int(frame) <= 13100 and button in NAMES:
            steps.append((int(frame), NAMES[button]))
    steps.sort()
    t0 = time.time()
    p = pine.Pine(dev.SLOT)
    last_report = 0
    for frame, name in steps:
        due = t0 + frame / 60.0
        while time.time() < due:
            time.sleep(0.02)
        dev.key(name, 0.08)
        if time.time() - last_report > 10:
            last_report = time.time()
            print('frame %d state %d' % (frame, p.read32(0x3a5294)), flush=True)
    time.sleep(3)
    print('done: state %d, hero actor %08x' % (p.read32(0x3a5294), p.read32(0x3a6e50 + 0xba4)), flush=True)
    p.save_state(slot)
    p.close()
    print('saved slot', slot)


main()

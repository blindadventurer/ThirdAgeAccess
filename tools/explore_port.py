"""explore_port.py: Claude's explorer bot for the map of walked places, on the TEST copy only (dev port 27151).

From the open ends of the known map (nodes with at most one neighbour), it teleports there and walks a short way in
eight directions, back to the node by teleport after each; the mod records every metre walked (access\\maps\\
<level>.walked.json of the test copy). Battles end at once with TTA_CHEATS=win; messages and battle results are
closed with Cross, films skipped with Start. Waits are counted in game frames, so a headless run goes as fast as the
PC allows.

  set THIRDAGE_ACCESS_DEVPORT=27151
  python -I tools\\explore_port.py MINUTES
Then copy the test copy's walked map into mod\\maps\\<level>.json (tools\\bake_map.py) and deploy.
"""
import math
import os
import sys
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

WALK_FRAMES = 110          # one direction: about 2 s of walking
HEADINGS = range(0, 360, 45)
TRIED_RADIUS = 4.0         # a frontier node this close to one already tried is skipped


def frame():
    return int(ask('ping').split()[2])


def wait_frames(n, limit=30.0):
    start, t0 = frame(), time.time()
    while frame() - start < n and time.time() - t0 < limit:
        time.sleep(0.05)


def state():
    s = ask('state').split()
    return (float(s[9]), float(s[10]), float(s[11]))


def settle_mode(log):
    """Back to free walking: close messages and result screens, skip films, wait out battles."""
    for _ in range(200):
        m = ask('mode').strip()
        if m == 'explore':
            return True
        if m == 'film':
            ask('pad START 4')
        elif m == 'menu':
            ask('pad TRIANGLE 4')
        else:  # message, battle (results), other
            ask('pad CROSS 4')
        wait_frames(20)
    log('could not get back to free walking')
    return False


def main():
    minutes = float(sys.argv[1]) if len(sys.argv) > 1 else 10
    end = time.time() + minutes * 60
    tried = []
    out = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'research', 'port', 'explore.log'), 'a',
               encoding='utf-8')

    def log(s):
        line = time.strftime('%H:%M:%S ') + s
        print(line, flush=True)
        out.write(line + '\n')
        out.flush()

    log('explore start, %.0f minutes' % minutes)
    while time.time() < end:
        if not settle_mode(log):
            break
        lines = ask('frontier 60').strip().split('\n')
        size = lines[-1]
        nodes = [tuple(map(float, l.split())) for l in lines[:-1] if l.strip()]
        todo = [p for p in nodes if all(math.hypot(p[0] - q[0], p[2] - q[2]) > TRIED_RADIUS for q in tried)]
        if not todo:
            log('no open end left (%s)' % size)
            break
        p = todo[0]
        tried.append(p)
        ask('tp %.2f %.2f %.2f' % (p[0], p[1] + 0.5, p[2]))
        wait_frames(70)
        if not settle_mode(log):
            break
        here = state()
        if math.hypot(here[0] - p[0], here[2] - p[2]) > 3:
            log('teleport to %.1f %.1f missed (at %.1f %.1f)' % (p[0], p[2], here[0], here[2]))
            continue
        walked = 0.0
        for h in HEADINGS:
            start = state()
            ask('head %d %d' % (h, WALK_FRAMES))
            wait_frames(WALK_FRAMES + 5)
            settle_mode(log)
            now = state()
            walked += math.hypot(now[0] - start[0], now[2] - start[2])
            ask('tp %.2f %.2f %.2f' % (p[0], p[1] + 0.5, p[2]))
            wait_frames(50)
        log('end %.1f %.1f %.1f: walked %.0f m in 8 directions, %s' % (p[0], p[1], p[2], walked, size))
    ask('navsave')
    log('explore stop: ' + ask('frontier 1').strip().split('\n')[-1])


if __name__ == '__main__':
    main()

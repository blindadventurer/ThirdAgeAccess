"""bakemaps.py: merges walked trails into the shipped trail maps mod\\maps\\<level>.json (what the installer ships).

  python -I tools\\bakemaps.py [WALKED_FOLDER ...]
Default sources: the player's emulator pcsx2\\access\\maps and the dev emulator tools\\pcsx2_dev\\access\\maps
(*.walked.json, the trails the mod learns while the hero walks). Merged the way navmap.cpp's load() merges them in
the game: a node closer than 0.3 m to one already there is that node; edges are joined. Edges longer than 4 m are
left out (a walked edge is about 1.1 m; none longer than 3.5 m was found on 2026-12-03).
"""
import glob
import json
import math
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'mod', 'maps')
SOURCES = sys.argv[1:] or [os.path.join(ROOT, 'pcsx2', 'access', 'maps'),
                           os.path.join(ROOT, 'tools', 'pcsx2_dev', 'access', 'maps')]


class Graph:
    def __init__(self):
        self.nodes, self.edges, self.grid = [], set(), {}

    def node(self, p):
        cx, cz = int(math.floor(p[0])), int(math.floor(p[2]))
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for i in self.grid.get((cx + dx, cz + dz), ()):
                    if math.dist(self.nodes[i], p) < 0.3:
                        return i
        self.nodes.append([round(v, 2) for v in p])
        self.grid.setdefault((cx, cz), []).append(len(self.nodes) - 1)
        return len(self.nodes) - 1

    def add(self, data):
        index = [self.node(p) for p in data['nodes']]
        for a, b in data['edges']:
            if a < len(index) and b < len(index) and math.dist(data['nodes'][a], data['nodes'][b]) <= 4.0:
                i, j = index[a], index[b]
                if i != j:
                    self.edges.add((min(i, j), max(i, j)))


def main():
    levels = {}
    for f in glob.glob(os.path.join(OUT, '*.json')):
        if not f.endswith('.walked.json'):
            levels.setdefault(os.path.basename(f)[:-5], []).append(f)
    for src in SOURCES:
        for f in glob.glob(os.path.join(src, '*.walked.json')):
            levels.setdefault(os.path.basename(f)[:-len('.walked.json')], []).append(f)
    for key, files in sorted(levels.items()):
        g = Graph()
        for f in files:
            with open(f, encoding='utf-8') as h:
                g.add(json.load(h))
        out = os.path.join(OUT, key + '.json')
        with open(out, 'w', encoding='utf-8') as h:
            h.write('{"nodes": [' + ', '.join('[%.2f, %.2f, %.2f]' % tuple(p) for p in g.nodes) + '], "edges": [' +
                    ', '.join('[%d, %d]' % e for e in sorted(g.edges)) + ']}')
        print('%-60s %5d nodes %5d edges from %d files' % (key[:60], len(g.nodes), len(g.edges), len(files)))


if __name__ == '__main__':
    main()

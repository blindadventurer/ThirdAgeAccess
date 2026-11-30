"""Map of walked places: every place the hero walked is walkable, so the mod remembers them as a
graph (nodes about a metre apart, edges between nodes walked one after the other) and plans
autowalk routes over it with A*. One file per level in companion\\maps\\, kept between sessions.

The game's own walkable-area data is not known (the radar draws it, HYPOTHESIS: from a texture),
so the graph only knows where the hero has been: walking around by hand, or autowalk itself,
extends it.
"""

import heapq
import json
import math
import os
import threading
import time

MAPS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "maps")
STEP = 1.0          # metres between recorded nodes
MERGE = 0.7         # a new point this close to a known node reuses it
LINK = 3.0          # longer jumps (loads, teleports, battles) are not edges
CELL = 4.0          # spatial hash cell
SAVE_EVERY = 30.0


class NavMap:
    def __init__(self, log):
        self.log = log
        self.lock = threading.Lock()
        self.level = None
        self.nodes = []             # [x, y, z]
        self.edges = []             # set of neighbour indices per node
        self.grid = {}
        self.last = None            # index of the node the hero was last at
        self.dirty = False
        self.saved_at = time.time()

    # --- storage -------------------------------------------------------------------------------
    def _path(self, level):
        safe = "".join(c if c.isalnum() or c in "-_" else "_" for c in level)
        return os.path.join(MAPS, safe + ".json")

    def use_level(self, level):
        with self.lock:
            if level == self.level:
                return
            self._save()
            self.level, self.nodes, self.edges, self.grid, self.last = level, [], [], {}, None
            try:
                with open(self._path(level), encoding="utf-8") as f:
                    d = json.load(f)
                for p in d["nodes"]:
                    self._add(p)
                for a, b in d["edges"]:
                    self.edges[a].add(b)
                    self.edges[b].add(a)
                self.log("NAV level %s: %d nodes loaded" % (level, len(self.nodes)))
            except FileNotFoundError:
                self.log("NAV level %s: new map" % level)
            except (OSError, ValueError, KeyError, IndexError) as e:
                self.log("NAV level %s: map unreadable (%r), starting empty" % (level, e))
                self.nodes, self.edges, self.grid = [], [], {}

    def _save(self):
        if not (self.level and self.dirty):
            return
        os.makedirs(MAPS, exist_ok=True)
        edges = sorted({(min(a, b), max(a, b)) for a, s in enumerate(self.edges) for b in s})
        tmp = self._path(self.level) + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump({"nodes": [[round(v, 2) for v in p] for p in self.nodes], "edges": edges}, f)
        os.replace(tmp, self._path(self.level))
        self.dirty = False
        self.saved_at = time.time()
        self.log("NAV saved %s: %d nodes, %d edges" % (self.level, len(self.nodes), len(edges)))

    def save(self):
        with self.lock:
            self._save()

    # --- graph ---------------------------------------------------------------------------------
    def _key(self, x, z):
        return int(math.floor(x / CELL)), int(math.floor(z / CELL))

    def _add(self, p):
        self.nodes.append(list(p))
        self.edges.append(set())
        self.grid.setdefault(self._key(p[0], p[2]), []).append(len(self.nodes) - 1)
        return len(self.nodes) - 1

    def _near(self, p, radius):
        kx, kz = self._key(p[0], p[2])
        r = int(math.ceil(radius / CELL))
        best = None
        for dx in range(-r, r + 1):
            for dz in range(-r, r + 1):
                for i in self.grid.get((kx + dx, kz + dz), ()):
                    q = self.nodes[i]
                    if abs(q[1] - p[1]) > 2.5:          # another floor
                        continue
                    d = math.hypot(q[0] - p[0], q[2] - p[2])
                    if d <= radius and (best is None or d < best[0]):
                        best = (d, i)
        return best

    def record(self, p):
        """Called with the hero's position while walking freely."""
        with self.lock:
            if self.level is None:
                return
            if self.last is not None:
                q = self.nodes[self.last]
                d = math.dist(p, q)
                if d < STEP:
                    return
                if d > LINK:
                    self.last = None             # a jump: start a new trail
            near = self._near(p, MERGE)
            i = near[1] if near else self._add(p)
            if self.last is not None and self.last != i:
                self.edges[i].add(self.last)
                self.edges[self.last].add(i)
            self.last = i
            self.dirty = True
            if time.time() - self.saved_at > SAVE_EVERY:
                self._save()

    def forget_position(self):
        """After a battle or a load the hero reappears elsewhere: no edge across the jump."""
        with self.lock:
            self.last = None

    def route(self, start, goal, start_radius=4.0, goal_radius=6.0):
        """Waypoints over walked places from near start toward goal, or None. When no known place
        is near the goal, the route ends at the known place closest to it (the walker goes
        straight from there)."""
        with self.lock:
            a = self._near(start, start_radius)
            if not a:
                return None
            a = a[1]
            # Dijkstra over the walked graph from the start node
            dist, came, open_ = {a: 0.0}, {}, [(0.0, a)]
            while open_:
                c, i = heapq.heappop(open_)
                if c > dist.get(i, 1e18):
                    continue
                for j in self.edges[i]:
                    cj = c + math.dist(self.nodes[i], self.nodes[j])
                    if cj < dist.get(j, 1e18):
                        dist[j], came[j] = cj, i
                        heapq.heappush(open_, (cj, j))

            def flat(i):
                q = self.nodes[i]
                return math.hypot(q[0] - goal[0], q[2] - goal[2])
            here = math.hypot(start[0] - goal[0], start[2] - goal[2])
            b = min(dist, key=lambda i: (flat(i) > goal_radius, flat(i) if flat(i) > goal_radius else dist[i]))
            if b == a or flat(b) > here - 3:          # the known roads do not bring us closer
                return None
            path = [b]
            while path[-1] in came:
                path.append(came[path[-1]])
            return [tuple(self.nodes[k]) for k in reversed(path)]

    def size(self):
        return len(self.nodes)

r"""floorsat.py: the floor heights (triangles with |ny| >= 0.3) under points of a RAM dump, all mesh subparts.

  python -I tools\floorsat.py RAM.bin X Z [X Z ...]
"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
_argv, sys.argv = sys.argv, sys.argv[:2]  # subparts.py lists the dumps in its argv when imported
import contextlib, io  # noqa: E401,E402
with contextlib.redirect_stdout(io.StringIO()):
    from subparts import subparts  # noqa: E402
sys.argv = _argv

ram = open(sys.argv[1], 'rb').read()
pts = [(float(sys.argv[i]), float(sys.argv[i + 1])) for i in range(2, len(sys.argv) - 1, 2)]
meshes = []
for at, vb, nv, ib, nt, lo, hi in subparts(ram):
    v = np.frombuffer(ram, dtype='<f4', count=nv * 3, offset=vb).reshape(-1, 3).astype(float)
    idx = np.frombuffer(ram, dtype='<u2', count=nt * 3, offset=ib).reshape(-1, 3)
    meshes.append((at, v, idx, lo, hi))
for px, pz in pts:
    out = []
    for at, v, idx, lo, hi in meshes:
        if not (lo[0] - 1 <= px <= hi[0] + 1 and lo[2] - 1 <= pz <= hi[2] + 1):
            continue
        a, b, c = v[idx[:, 0]], v[idx[:, 1]], v[idx[:, 2]]
        den = (b[:, 2] - c[:, 2]) * (a[:, 0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (a[:, 2] - c[:, 2])
        ok = np.abs(den) > 1e-9
        l1 = np.where(ok, ((b[:, 2] - c[:, 2]) * (px - c[:, 0]) + (c[:, 0] - b[:, 0]) * (pz - c[:, 2])) / np.where(ok, den, 1), -1)
        l2 = np.where(ok, ((c[:, 2] - a[:, 2]) * (px - c[:, 0]) + (a[:, 0] - c[:, 0]) * (pz - c[:, 2])) / np.where(ok, den, 1), -1)
        l3 = 1 - l1 - l2
        inside = ok & (l1 >= -1e-4) & (l2 >= -1e-4) & (l3 >= -1e-4)
        n = np.cross(b - a, c - a)
        ny = np.abs(n[:, 1]) / np.maximum(np.linalg.norm(n, axis=1), 1e-12)
        for k in np.nonzero(inside)[0]:
            y = l1[k] * a[k, 1] + l2[k] * b[k, 1] + l3[k] * c[k, 1]
            out.append('%.2f%s(%x)' % (y, '' if ny[k] >= 0.3 else ' steep', at))
    print('%.1f %.1f: %s' % (px, pz, ', '.join(sorted(out)) or 'none'))

"""Candidate K19: DemGenerate.height_all splits the work over a pool by
`lstart > sstart` (dem_generate.py:330), the two start positions. Does the
split change the result, or only the speed?

Run: py.sh python candidates/k19_dem_generate_split.py

The stereo test data of dem_generate_test.py (unit_test_data/Stereo, the
first 100 x 100 of aoi.img). height_all is run with pool=None (one
DemMatch.surface_point call over the whole range) and with a pool that runs
the chunks in this process (the real chunking code, cpu_count fixed at 12).
Then, by arithmetic, the image points DemMatch.surface_point visits
(`for i = Lstart; i < Lend; i += Lstride`, the same for samples) for the
serial run and for both branches of the split over the same range.
"""

import multiprocessing
import os
import time

import geocal
import numpy as np

NCPU = 12
multiprocessing.cpu_count = lambda: NCPU

d = os.environ["BH_REPO"] + "/unit_test_data/Stereo/"
demin = geocal.VicarLiteDem(d + "nevada_elv_aoi.img", True)
igc1 = geocal.VicarImageGroundConnection(d + "10MAY21-1.img", demin)
igc2 = geocal.VicarImageGroundConnection(d + "10MAY21-2.img", demin)
igc2.rpc.line_offset -= -0.949821385786
igc2.rpc.sample_offset -= -0.97417620076
gaoi = geocal.SubRasterImage(geocal.VicarLiteRasterImage(d + "aoi.img"), 0, 0, 100, 100)
dgen = geocal.DemGenerate(igc1, igc2, gaoi.map_info)


class InProcessPool:
    def __init__(self):
        self.args = []

    def map(self, f, args):
        self.args = list(args)
        return [f(a) for a in self.args]


lstart, sstart, lend, send = dgen.range_image1()
b = 5 * dgen.stride
lstart, sstart, lend, send = lstart - b, sstart - b, lend + b, send + b
print(f"stride {dgen.stride}; range lines {lstart}:{lend} samples {sstart}:{send}")
print(f"branch taken: {'split lines' if lstart > sstart else 'split samples'}")

t0 = time.time()
rs = dgen.height_all(None, include_image=True)
t1 = time.time()
pool = InProcessPool()
rp = dgen.height_all(pool, include_image=True)
t2 = time.time()
print(f"serial: {rs.shape[0]} points, {t1 - t0:.1f} s")
print(f"pool:   {rp.shape[0]} points, {t2 - t1:.1f} s, {len(pool.args)} chunks")
print("  chunks (lstart, sstart, lend, send):", [a[:4] for a in pool.args[:4]], "...")


def key(r):
    return {(round(x[3], 3), round(x[4], 3)): x[2] for x in r}


ks, kp = key(rs), key(rp)
common = set(ks) & set(kp)
dh = [abs(ks[k] - kp[k]) for k in common]
print(
    f"matched points: serial only {len(set(ks) - set(kp))}, pool only "
    f"{len(set(kp) - set(ks))}, both {len(common)}, max height difference "
    f"there {max(dh) if dh else 0:.3g} m"
)


def visited(ls0, ss0, le, se, stride):
    return {(i, j) for i in range(ls0, le, stride) for j in range(ss0, se, stride)}


def split(split_lines, stride):
    if split_lines:
        lstep, sstep = max((lend - lstart) // NCPU, 1), send - sstart
    else:
        lstep, sstep = lend - lstart, max((send - sstart) // NCPU, 1)
    pts = set()
    for ls in range(lstart, lend, lstep):
        for ss in range(sstart, send, sstep):
            pts |= visited(ls, ss, min(ls + lstep, lend), min(ss + sstep, send), stride)
    return pts, lstep, sstep


for stride in sorted({dgen.stride, 3, 7}):
    ser = visited(lstart, sstart, lend, send, stride)
    print(f"grid points visited, stride {stride}: serial {len(ser)}")
    for sl in (True, False):
        pts, lstep, sstep = split(sl, stride)
        lines = sorted({p[0] for p in pts})
        samps = sorted({p[1] for p in pts})
        gaps_l = sorted(set(np.diff(lines)))
        gaps_s = sorted(set(np.diff(samps)))
        print(
            f"  split {'lines  ' if sl else 'samples'} (lstep {lstep}, sstep "
            f"{sstep}): {len(pts)} points, {len(pts - ser)} not in the serial "
            f"grid, {len(ser - pts)} serial points missing; line spacings "
            f"{gaps_l}, sample spacings {gaps_s}"
        )

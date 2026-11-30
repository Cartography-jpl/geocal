"""Findings 71 and 157 on real ISIS cubes: isis_to_igc with a subset [line0, sample0, nline, nsamp] against the
full image. The subset's pixel (i, j) must be the full image's pixel (line0 + i, sample0 + j): same time, same
ground point. Usage: py.sh python 0214_071_subset.py CUBE [line0 sample0]"""
import sys, time
from geocal import ImageCoordinate, distance, isis_to_igc
cube = sys.argv[1]
l0, s0 = (int(sys.argv[2]), int(sys.argv[3])) if len(sys.argv) > 3 else (3000, 200)
t = time.time()
full = isis_to_igc(cube)
print(cube.split("/")[-1], "full", full.number_line, "x", full.number_sample, f"({time.time() - t:.0f} s)")
nl, ns = 200, 400
for name, sub in (("line subset", [l0, 0, nl, full.number_sample]),
                  ("line+sample subset", [l0, s0, nl, ns])):
    try:
        igc = isis_to_igc(cube, subset=sub)
    except Exception as e:  # noqa: BLE001
        print(name, "raised", type(e).__name__, str(e)[:100]); continue
    dt = dg = 0.0
    for i, j in ((0, 0), (nl // 2, 10), (nl - 1, 100)):
        ics = ImageCoordinate(i, j); icf = ImageCoordinate(l0 + i, (s0 if "sample" in name else 0) + j)
        dt = max(dt, abs(igc.pixel_time(ics) - full.pixel_time(icf)))
        dg = max(dg, distance(igc.ground_coordinate_approx_height(ics, -3000),
                              full.ground_coordinate_approx_height(icf, -3000)))
    print(f"{name} {sub}: max time diff {dt:.4g} s, max ground diff {dg:.4g} m")

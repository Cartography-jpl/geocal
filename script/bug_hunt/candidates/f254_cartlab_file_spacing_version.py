"""Candidate F254: the tile spacing of GdalCartLabMultifile and
VicarCartLabMultifile is never written to an archive, so a pickled or
shelved SrtmDem, CopernicusDem, TrexDem (and their LWMs, UsgsDem,
Srtm90mDem) with No_coverage_is_error=False loses it.

Run: py.sh python candidates/f254_cartlab_file_spacing_version.py
(also py128.sh FILE)

Both classes are GEOCAL_CLASS_VERSION 1 (cart_lab_multifile.h:331, :333),
but serialize writes file_spacing_number_line and _sample only
`if(version > 1)` (cart_lab_multifile.cc:129, :161), never true; and load's
fallback for old archives is `if(version < 1)` (:150, :182), not true for 1
either. So a load doesn't set the spacing; if it were -1,
get_file (:497, :555) makes the fill tile for a place with no data as a
ConstantRasterImage(-1, -1, fill). The subclasses set the spacing only in
their constructors (srtm_dem.cc:72, copernicus_dem.cc:72, ...).

The program uses the synthetic SRTM tiles in unit_test_data (as
srtm_dem_test.py does). Each read runs in a subprocess.

Result: NOT A BUG in effect. The pickled DEM gives the same heights: a load
first makes the object with its default constructor, which for every
subclass is the full constructor (it reads ELEV_ROOT and sets the spacing),
and the archive doesn't overwrite it. The version test is still dead code.
"""

import os
import subprocess
import sys

DIR = os.path.join(os.environ["BH_REPO"], "unit_test_data", "srtm_synthetic")
CHILD = r"""
import pickle, sys
import geocal
d = geocal.SrtmDem(sys.argv[1], False, geocal.SimpleDatum(10.0))
if sys.argv[2] == "pickled":
    d = pickle.loads(pickle.dumps(d))
for lat, lon in ((34.5, -118.99985), (50.0, 10.0), (34.5, -118.5)):
    try:
        h = d.height_reference_surface(geocal.Geodetic(lat, lon))
        print(f"  ({lat}, {lon}): {h}", flush=True)
    except Exception as e:
        print(f"  ({lat}, {lon}): {type(e).__name__}: {str(e).splitlines()[0][:90]}",
              flush=True)
"""
env = dict(os.environ, ELEV_ROOT=DIR)
for which in ("original", "pickled"):
    try:
        r = subprocess.run(
            [sys.executable, "-c", CHILD, DIR, which],
            check=False,
            capture_output=True,
            text=True,
            env=env,
            timeout=60,
        )
        out = "\n".join(
            x for x in (r.stdout + r.stderr).splitlines() if "RDRND" not in x
        )
        print(f"{which}: exit {r.returncode}\n{out}")
    except subprocess.TimeoutExpired as e:
        print(f"{which}: did not return in 60 s; output so far:\n{e.stdout}")
print("expected: the pickled DEM gives the original's heights (fill 0 + datum 10)")

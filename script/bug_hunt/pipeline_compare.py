"""F12 item 5, the real pipelines under one version: shelve_dem, shelve_igccol, tp_collect, sba,
igc_project and dem_generate on the Stereo test data, with the numbers of each result
written to a json file. Run under each version, then compare:
  py.sh python pipeline_compare.py OUT20.json
  BH_BIN=<1.28 python/bin> py128.sh $PWD/pipeline_compare.py OUT128.json
  python pipeline_compare.py --compare OUT128.json OUT20.json
Only calls that exist in both the SWIG (1.28) and the nanobind (2.0) python are used."""

import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

import numpy as np

R = os.path.dirname(os.path.abspath(__file__))
U = os.path.dirname(os.path.dirname(R)) + "/unit_test_data/"
S = U + "Stereo/"


def compare(a, b):
    ra, rb = json.load(open(a)), json.load(open(b))
    for k in ra:
        va, vb = ra[k], rb.get(k)
        if isinstance(va, list) and isinstance(vb, list) and len(va) == len(vb):
            try:
                d = max(abs(x - y) for x, y in zip(va, vb))
                sc = max(1e-30, max(abs(x) for x in va))
                print(f"{k}: max abs diff {d:.3g} (relative to max {d / sc:.3g})")
                continue
            except TypeError:
                pass
        print(f"{k}: {'same' if va == vb else 'DIFFERENT'}: {str(va)[:150]} | {str(vb)[:150]}")


if sys.argv[1] == "--compare":
    compare(sys.argv[2], sys.argv[3])
    sys.exit(0)

import geocal  # noqa: E402

bindir = os.environ.get("BH_BIN", os.path.join(R, "../../python/bin"))
res = {}
w = tempfile.mkdtemp()
os.chdir(w)


def run(prog, *args):
    r = subprocess.run([sys.executable, os.path.join(bindir, prog), *args], capture_output=True, text=True,
                       env={**os.environ, "PATH": os.path.abspath(bindir) + ":" + os.environ["PATH"]})
    res[f"{prog}_exit_{len(res)}"] = r.returncode
    if r.returncode or os.environ.get("PC_VERBOSE"):
        print(prog, "exit", r.returncode, r.stdout[-300:], r.stderr[-600:])
    return r.stdout


def stats(img, nl=None, ns=None):
    d = np.array(img.read_double(0, 0, nl or img.number_line, ns or img.number_sample))
    return [float(d.sum()), float(d.min()), float(d.max()), float(d.std())]


run("shelve_dem", S + "nevada_elv_aoi.img", "dem_initial.xml")
run("shelve_igccol", "--rpc-line-fit=0", "--rpc-sample-fit=0", "igc.xml", "dem_initial.xml",
    S + "10MAY21-1.img", "Image 1", S + "10MAY21-2.img", "Image 2", S + "10MAY21-3.img", "Image 3")
run("tp_collect", "--number-x", "10", "--number-y", "10", "igc.xml", "tpcol.xml")
tp = geocal.read_shelve("tpcol.xml")
res["tp_number"] = len(tp)
res["tp_image0_sum"] = [float(sum(t.image_coordinate(0).line for t in tp)),
                       float(sum(t.image_coordinate(0).sample for t in tp))]
run("sba", "igc.xml", "tpcol.xml", "igc_sba.xml", "tpcol_sba.xml")
igc = geocal.read_shelve("igc_sba.xml")
tp2 = geocal.read_shelve("tpcol_sba.xml")
sba = geocal.SimultaneousBundleAdjustment(igc, tp2, igc.dem(0))
v = np.array(sba.sba_eq(sba.parameter))
res["sba_parameter"] = [float(x) for x in np.array(sba.parameter)]
res["sba_chisq"] = [float(np.inner(v, v) / (len(v) - len(sba.parameter)))]
res["sba_number_tp"] = len(tp2)

ref = geocal.VicarLiteRasterImage(S + "nevada_doq_aoi.img")
geocal.write_shelve("ref.bin", ref)
geocal.write_shelve("mi.xml", ref.map_info.subset(500, 500, 40, 30))
run("igc_project", "--map-info=mi.xml", "--avg-factor=1", "--grid-spacing=1", "--write-image", "igc.xml", "1", "proj.img")
res["igc_project"] = stats(geocal.GdalRasterImage("proj.img"), 30, 40)

demin = geocal.VicarLiteDem(S + "nevada_elv_aoi.img", True)
i1 = geocal.VicarImageGroundConnection(S + "10MAY21-1.img", demin)
i2 = geocal.VicarImageGroundConnection(S + "10MAY21-2.img", demin)
i2.rpc.line_offset -= -0.949821385786
i2.rpc.sample_offset -= -0.97417620076
geocal.write_shelve("igc2.xml", geocal.IgcArray([i1, i2]))
run("shelve_image", "--subset", "20", "20", "60", "60", S + "aoi.img", "aoi.xml")
run("dem_generate", "--map-info=aoi.xml", "igc2.xml", "0", "1", "dem_out.bin")
dg = geocal.read_shelve("dem_out.bin")
d = np.array(dg.read_double(0, 0, 60, 60))
res["dem_generate_band0"] = [float(x) for x in (d[0][d[0] > -9000].sum(), (d[0] > -9000).sum(), d[0][d[0] > -9000].min(), d[0][d[0] > -9000].max())]
res["dem_generate_band1_good"] = int((d[1] > -9000).sum())

json.dump(res, open(sys.argv[1], "w"), indent=1)
shutil.rmtree(w, ignore_errors=True)
print("done", len(res), "values")

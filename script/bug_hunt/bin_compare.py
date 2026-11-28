"""Step F8: the same small runs of the programs of python/bin under the
version the wrapper gives; run under 2.0 and 1.28 and compare the two files.

Usage: py.sh python bin_compare.py OUT.json        (BH_BIN: directory of the programs)
       py128.sh bin_compare.py OUT128.json
       python bin_compare.py --compare OUT.json OUT128.json

Each command runs in a scratch directory of its own. Recorded per command:
the exit status, the output text (paths taken out), and for every file it
made a summary read with this version's geocal: for an image its size, sum,
minimum, maximum and map corner; for a shelve what kind of object it holds
and, for an image or a DEM, the same numbers. --compare prints what differs.
"""

import json
import os
import shutil
import subprocess
import sys

R = os.path.dirname(os.path.abspath(__file__))
U = os.path.dirname(os.path.dirname(R)) + "/unit_test_data/"
# name, program, arguments ({U} is unit_test_data; a name from an earlier
# command's directory is written {name/file})
CMDS = [
    ("img", "shelve_image", "{U}cib_sample.img img.xml"),
    ("img_avg", "shelve_image", "--average=2 {U}cib_sample.img avg.xml"),
    ("img_sub", "shelve_image", "--subset 10 20 50 40 {U}cib_sample.img sub.xml"),
    ("img_scale", "shelve_image", "--scale=2.5 {U}cib_sample.img scale.xml"),
    ("img_band", "shelve_image", "--band=2 {U}mul.tif band.xml"),
    ("img_mb", "shelve_image", "--multi-band {U}mul.tif mb.xml"),
    ("dem_const", "shelve_dem", "--constant-dem=10 dem.xml"),
    ("dem_file", "shelve_dem", "{U}dem_foot.tif dem.xml"),
    ("dem_file_outside", "shelve_dem", "--outside-dem-not-error {U}dem_foot.tif dem.xml"),
    ("show", "shelve_show", "{img/img.xml}"),
    ("show_dem", "shelve_show", "{dem_file/dem.xml}"),
    ("write", "write_image", "{img/img.xml} out.tif"),
    ("write_avg", "write_image", "{img_avg/avg.xml} out.img"),
    ("write_sub", "write_image", "--subset 5 6 20 30 {img/img.xml} out.tif"),
    ("write_vicar", "write_image", "--vicar-type=REAL {img/img.xml} out.img"),
    ("write_scale", "write_image", "--scale=0.5 {img/img.xml} out.tif"),
    ("write_nodata", "write_image", "--no-data-value=7 {img_sub/sub.xml} out.tif"),
    ("erdas", "gdal_to_erdas", "{U}cib_sample.img out.img"),
    ("nitfinfo", "nitfinfo", "{U}rpc.ntf"),
    ("nitfinfo2", "nitfinfo", "{U}nitf_rsm_and_gfm_sample.ntf"),
    ("gdal_to_nitf", "gdal_to_nitf", "{U}rpc.tif out.ntf"),
    ("igccol", "shelve_igccol", "igccol.xml {dem_const/dem.xml} {U}rpc.ntf first {U}rpc.ntf second"),
    ("igccol_fit", "shelve_igccol", "--rpc-line-fit=[0,1] --fit-height-offset igccol.xml {dem_const/dem.xml} {U}rpc.ntf first"),
    ("igc_to_rpc", "igc_to_rpc", "{U}igc_refraction_gfm.xml rpc.xml"),
]


def image_summary(im):
    import numpy as np

    d = np.array(im.read_double(0, 0, im.number_line, im.number_sample), dtype=float)
    r = {"shape": list(d.shape), "sum": float(d.sum()), "min": float(d.min()), "max": float(d.max())}
    try:
        if im.has_map_info:
            mi = im.map_info
            r["map"] = [mi.ulc_x, mi.ulc_y, mi.lrc_x, mi.lrc_y, mi.number_x_pixel, mi.number_y_pixel]
    except Exception as e:
        r["map"] = type(e).__name__
    return r


def summary(f):
    import geocal as g

    try:
        if f.endswith((".xml", ".bin", ".json")):
            o = g.read_shelve(f)
            r = {"class": type(o).__name__}
            if hasattr(o, "read_double") and hasattr(o, "number_sample"):
                r.update(image_summary(o))
            elif hasattr(o, "raster_image"):
                r["bands"] = [image_summary(o.raster_image(b)) for b in range(o.number_band)]
            elif hasattr(o, "height_reference_surface"):
                r["heights"] = [o.height_reference_surface(g.Geodetic(34.0 + k * 1e-4, -117.9 + k * 1e-4)) for k in range(5)]
            elif hasattr(o, "line_numerator"):
                r["rpc"] = [float(x) for x in list(o.line_numerator)[:5]] + [o.line_offset, o.height_scale]
            elif hasattr(o, "number_image"):
                r["images"] = o.number_image
                ig = o.image_ground_connection(0)
                gc = ig.ground_coordinate(g.ImageCoordinate(10, 10))
                r["ground"] = [gc.latitude, gc.longitude, gc.height_reference_surface]
            else:
                r["text"] = str(o)[:300]
            return r
        if f.endswith((".tif", ".img", ".ntf", ".vic", ".hfa")):
            im = g.GdalRasterImage(f)
            r = image_summary(im)
            r["type"] = int(im.raster_data_type)
            return r
        return {"size": os.path.getsize(f)}
    except Exception as e:
        return {"error": f"{type(e).__name__}: {str(e).splitlines()[0][:150] if str(e) else ''}"}


def clean(text, dirs):
    for d in dirs:
        text = text.replace(d, "")
    keep = [ln for ln in text.splitlines() if "RDRND" not in ln and "CPU random" not in ln and ln.strip()]
    return "\n".join(keep)[-3000:]


def run(out):
    bindir = os.environ.get("BH_BIN", os.path.join(R, "../../python/bin"))
    top = os.path.join(os.getcwd(), "bin_compare_" + os.path.basename(out).replace(".json", ""))
    shutil.rmtree(top, ignore_errors=True)
    res = {}
    for name, prog, args in CMDS:
        d = os.path.join(top, name)
        os.makedirs(d)
        a = args.replace("{U}", U)
        while "{" in a:
            i, j = a.index("{"), a.index("}")
            a = a[:i] + os.path.join(top, a[i + 1 : j]) + a[j + 1 :]
        try:
            p = subprocess.run([sys.executable, os.path.join(bindir, prog), *a.split()], cwd=d, capture_output=True, text=True, timeout=600, check=False, stdin=subprocess.DEVNULL)
            rc, text = p.returncode, clean(p.stdout + "\n" + p.stderr, [top + "/", U, bindir + "/"])
        except subprocess.TimeoutExpired:
            rc, text = "TIMEOUT", ""
        files = {}
        for f in sorted(os.listdir(d)):
            if not f.endswith(".aux.xml"):
                cwd = os.getcwd()
                os.chdir(d)
                files[f] = summary(f)
                os.chdir(cwd)
        res[name] = {"cmd": f"{prog} {args}", "rc": rc, "text": text, "files": files}
        print(name, rc, sorted(files), flush=True)
    with open(out, "w") as fh:
        json.dump(res, fh, indent=1)


def close(a, b):
    if isinstance(a, float) and isinstance(b, float):
        return abs(a - b) <= 1e-9 * max(1.0, abs(a), abs(b))
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        return all(close(x, y) for x, y in zip(a, b, strict=True))
    if isinstance(a, dict) and isinstance(b, dict) and set(a) == set(b):
        return all(close(a[k], b[k]) for k in a)
    return a == b


def compare(fa, fb):
    with open(fa) as fh:
        a = json.load(fh)
    with open(fb) as fh:
        b = json.load(fh)
    n = 0
    for name in a:
        x, y = a[name], b.get(name)
        diffs = []
        if y is None:
            diffs.append("not run in the second")
        else:
            if x["rc"] != y["rc"]:
                diffs.append(f"exit {x['rc']} against {y['rc']}: {x['text'][-200:]!r} | {y['text'][-200:]!r}")
            for f in sorted(set(x["files"]) | set(y["files"])):
                if not close(x["files"].get(f), y["files"].get(f)):
                    diffs.append(f"{f}: {json.dumps(x['files'].get(f))[:300]} | {json.dumps(y['files'].get(f))[:300]}")
            if x["rc"] == y["rc"] == 0 and x["text"] != y["text"] and name.startswith(("show", "nitfinfo")):
                xl, yl = x["text"].splitlines(), y["text"].splitlines()
                d = [(p, q) for p, q in zip(xl, yl, strict=False) if p != q]
                diffs.append(f"output text: {len(xl)} and {len(yl)} lines, {len(d)} differ, first: {d[:2]}")
        n += bool(diffs)
        print(f"{name} ({x['cmd']}): {'same' if not diffs else ''}")
        for dd in diffs:
            print("     ", dd[:700])
    print(f"{len(a)} commands, {n} differ")


if sys.argv[1] == "--compare":
    compare(sys.argv[2], sys.argv[3])
else:
    run(sys.argv[1])

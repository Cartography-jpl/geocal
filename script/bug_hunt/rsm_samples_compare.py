#!/usr/bin/env python
"""Phase 10 F12 item 1 (rifle): the NGA RSM sample files against geocal and MSP.

/bigdata/smyth/SampleRsm has NGA's RSM test set (i_6130a..g.ntf) and, per case,
a spreadsheet of expected values (converted to CSV in $BH_WORK/rifle/samplersm,
caseN_Sheet1.csv). The spreadsheets have known errors (maintainer, 2026-11-29),
so they are a third vote, not the truth: for each point we compare geocal, MSP
and the spreadsheet pairwise. A geocal/MSP disagreement is a finding to judge;
both agreeing against the spreadsheet is a spreadsheet error.

Without MSP (frenchpeas) the MSP columns are NaN. The sample directory is
$BH_SAMPLERSM, else /bigdata/smyth/SampleRsm (rifle) or
/data2/smythdata/SampleRsm (frenchpeas), whichever exists. On frenchpeas the
CSV files were made with xlrd 2.0 (a throwaway venv) by
$BH_WORK/rifle/samplersm/xls_to_csv.py.

Usage: py.sh python rsm_samples_compare.py [CASE ...]   (cases 1..7, default all)
"""
import csv, os, sys, math
import numpy as np
import pynitf
import geocal
from geocal import ImageCoordinate, Geodetic, distance

try:
    from geocal import IgcMsp
except ImportError:  # no MSP (frenchpeas)
    IgcMsp = None

SRC = os.environ.get("BH_SAMPLERSM") or next(
    (d for d in ("/bigdata/smyth/SampleRsm", "/data2/smythdata/SampleRsm")
     if os.path.isdir(d)), "/bigdata/smyth/SampleRsm")
CSV = os.path.join(os.environ.get("BH_WORK", "/ldata/smyth/geocal-build/bug_hunt"),
                   "rifle", "samplersm")
FILES = dict(zip(range(1, 8), "abcdefg"))


def num(s):
    s = s.strip().rstrip("*")
    try:
        return float(s)
    except ValueError:
        return None


def expected(case):
    """Return (forward, inverse): lists of (r, c, h, lat, lon, starred)."""
    fwd, inv, section = [], [], None
    with open(os.path.join(CSV, f"case{case}_Sheet1.csv")) as fh:
        for row in csv.reader(fh):
            if len(row) < 5:
                continue
            if row[0] == "r" and row[1] == "c":
                # Only the first two r,c tables. The third is the partial
                # derivative table, whose rows the first version took for
                # inverse rows (skipped as "lat/lon out of range"; the
                # covariance rows after it gave the 3830 pixel "errors").
                section = {None: "fwd", "fwd": "inv"}.get(section, "done")
                continue
            if section == "done":
                continue
            v = [num(x) for x in row[:5]]
            if None in v:
                continue
            if not (-90 <= v[3] <= 90 and -180 <= v[4] <= 180):
                print(f"skipped spreadsheet row (lat/lon out of range): {row[:5]}")
                continue
            rec = (*v, "*" in row[0] or "*" in row[1])
            (fwd if section == "fwd" else inv).append(rec)
    return fwd, inv


def gdist(a, b):
    return distance(a, b) if a is not None and b is not None else float("nan")


def try_(f, *a):
    try:
        return f(*a)
    except Exception as e:  # noqa: BLE001
        return e


def run(case):
    fn = os.path.join(SRC, f"i_6130{FILES[case]}.ntf")
    print(f"=== case {case}: {os.path.basename(fn)}")
    f = pynitf.NitfFile(fn)
    rsm = f.image_segment[0].rsm
    print("geocal rsm:", type(rsm.rsm_base).__name__ if hasattr(rsm, "rsm_base") else type(rsm).__name__)
    msp = try_(IgcMsp, fn) if IgcMsp is not None else Exception("no MSP in this build")
    if isinstance(msp, Exception):
        print("MSP can't open it:", msp)
        msp = None
    fwd, inv = expected(case)
    rows = []
    for r, c, h, lat, lon, star in fwd:
        ic = ImageCoordinate(r, c)
        ex = Geodetic(lat, lon, h)
        g = try_(rsm.ground_coordinate_approx_height, ic, h)
        m = try_(msp.ground_coordinate_approx_height, ic, h) if msp else None
        g = None if isinstance(g, Exception) else g
        m = None if isinstance(m, Exception) else m
        rows.append(("fwd", r, c, h, star, gdist(g, ex), gdist(m, ex), gdist(g, m)))
    for r, c, h, lat, lon, star in inv:
        gp = Geodetic(lat, lon, h)
        g = try_(rsm.image_coordinate, gp)
        m = try_(msp.image_coordinate, gp) if msp else None
        g = g[0] if isinstance(g, tuple) else g
        m = m[0] if isinstance(m, tuple) else m
        def pd(a, b):
            if a is None or b is None or isinstance(a, Exception) or isinstance(b, Exception):
                return float("nan")
            return math.hypot(a.line - b.line, a.sample - b.sample)
        ex = ImageCoordinate(r, c)
        rows.append(("inv", r, c, h, star, pd(g, ex), pd(m, ex), pd(g, m)))
    print(f"{'kind':4} {'r':>9} {'c':>9} {'h':>6}  {'geocal-xls':>11} {'msp-xls':>11} {'geocal-msp':>11}  (m fwd, pixel inv)")
    for k, r, c, h, star, a, b, d in rows:
        flag = ""
        if not math.isnan(d) and d > (0.01 if k == "fwd" else 0.01):
            flag = "  <-- geocal/MSP differ"
        elif not math.isnan(a) and not math.isnan(b) and a > 0.1 and b > 0.1 and d < 0.01:
            flag = "  (both differ from xls)"
        elif math.isnan(a) and not math.isnan(b):
            flag = "  <-- geocal failed"
        elif math.isnan(b) and not math.isnan(a) and msp:
            flag = "  <-- MSP failed"
        print(f"{k:4} {r:9.2f} {c:9.2f} {h:6.0f}{'*' if star else ' '} {a:11.4g} {b:11.4g} {d:11.4g}{flag}")
    def mx(kind, i):
        v = [x[i] for x in rows if x[0] == kind and not math.isnan(x[i])]
        return (max(v) if v else float("nan")), len(v)
    for kind, unit in (("fwd", "m"), ("inv", "pixel")):
        n = sum(1 for x in rows if x[0] == kind)
        gx, ng = mx(kind, 5); mxl, nm = mx(kind, 6); gm, nb = mx(kind, 7)
        print(f"SUMMARY case {case} {kind}: {n} points, geocal ok {ng}, MSP ok {nm}; "
              f"max geocal-xls {gx:.3g}, max MSP-xls {mxl:.3g}, max geocal-MSP {gm:.3g} {unit}")
    return rows


if __name__ == "__main__":
    cases = [int(x) for x in sys.argv[1:]] or list(range(1, 8))
    for c in cases:
        try:
            run(c)
        except Exception as e:  # noqa: BLE001
            print(f"case {c}: {type(e).__name__}: {e}")

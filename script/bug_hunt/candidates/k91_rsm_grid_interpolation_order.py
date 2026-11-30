"""Candidate K91: RsmGrid's "Lagrange cubic" interpolation is a 3 point
(quadratic) one, and NGA's grid samples need the 4 point cubic their
INTORD = 3 asks for; and RsmRpPlusGrid can't hold a multi-section grid.

Run: py.sh python candidates/k91_rsm_grid_interpolation_order.py

RsmGrid::image_coordinate (rsm_grid.cc:213 to :238, "Lagrange cubit
interpolation") interpolates each axis with lagrange_cubic_interp_nan
(rsm_grid.cc:154), x1 (-d/2 + d^2/2) + x2 (1 - d^2) + x3 (d/2 + d^2/2): the
parabola through nodes i-1, i, i+1, evaluated at i + d, 0 <= d < 1. That is
order 2, not 3, and lopsided (no node i+2). The RSMGGA interpolation order
field is ignored on reading (:808) and written as 1 (finding 206, which
calls geocal's interpolation cubic). NGA's samples say INTORD 3.

NGA's grids (case 4: 3 sections, rectangular ground; case 5: polynomial plus
a 3 section correction grid) can't be read by geocal (k90), so they are made
readable here the same way as k90 step 4 (pad_grid_tre). Case 4 comes from
NGA's Case4_parsed.txt, because i_6130d.ntf is damaged (k92).

Printed, for the spreadsheet's forward table (its ground point from the
radian columns, which the polynomial cases reproduce to 1e-7 m, see
rsm_samples_independent.py), the largest and median distance in pixels from
the spreadsheet's (r, c) to:
* geocal (padded grids; for case 5 the polynomial and the grid sections
  added in python, see below);
* an independent numpy evaluation of the TREs as written with Lagrange
  order 1, 2 (centred 3 points), 3 (4 points) and 4;
* the independent evaluation with geocal's 3 point window (i-1, i, i+1).
If geocal follows "geocal 3 point" and the spreadsheet follows order 3, the
interpolation is the difference (CONFIRMED by computation; MSP should agree
with the spreadsheet). Then the points where geocal is more than 0.1 pixel
off, and the same for the inverse table, against the integer pixels its
ground points belong to (k93).

Also printed: geocal.RsmRpPlusGrid(polynomial, multi-section grid) for case
5, which is what geocal_nitf_rsm.py:289 would build for i_6130e once the
grid sections read: the constructor takes only an RsmGrid
(rsm_rp_plus_grid.h:15), so it fails, a third obstacle to reading i_6130e.
"""

import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))

import geocal
import numpy as np
import rsm_samples_independent as ind

orig_window = ind.window


def geocal_window(t: float, order: int, n: int) -> list[int]:
    i = math.floor(t)
    i = min(max(i, 1), n - 2)
    return [i - 1, i, i + 1]


def geocal_rsm(tres: list) -> tuple:
    d: dict[str, list[str]] = {}
    for t, s in tres:
        d.setdefault(t, []).append(s)
    grid = geocal.RsmMultiSection.read_tre_string(d["RSMGIA"][0])
    for s in d["RSMGGA"]:
        g = ind.Grid(s)
        grid.section(
            g.rsn - 1, g.csn - 1, geocal.RsmGrid.read_tre_string(ind.pad_grid_tre(s))
        )
    rp = None
    if "RSMPCA" in d:
        rp = geocal.RsmMultiSection.read_tre_string(d["RSMPIA"][0])
        rp.section(0, 0, geocal.RsmRationalPolynomial.read_tre_string(d["RSMPCA"][0]))
    return rp, grid


for case in (4, 5):
    fn = os.path.join(ind.SRC, f"i_6130{ind.FILES[case]}.ntf")
    tres = (
        ind.read_tres_parsed(os.path.join(ind.SRC, "Case4_parsed.txt"))
        if case == 4
        else ind.read_tres(fn)
    )
    rp, grid = geocal_rsm(tres)
    if rp is not None:
        try:
            geocal.RsmRpPlusGrid(rp, grid)
            print(
                f"case {case}: RsmRpPlusGrid(polynomial, multi-section grid) accepted"
            )
        except TypeError as e:
            print(
                f"case {case}: RsmRpPlusGrid(polynomial, multi-section grid): TypeError: {str(e).splitlines()[0]}"
            )
    fwd, inv = ind.expected(case)
    evals = {}

    def g_ic(x: float, y: float, z: float, rp=rp, grid=grid) -> np.ndarray:
        r = np.zeros(2)
        for m in (rp, grid):
            if m is not None:
                ic = m.image_coordinate(x, y, z)
                r += (ic.line, ic.sample)
        return r

    for order in (1, 2, 3, 4, "geocal 3 point"):
        ind.window = geocal_window if order == "geocal 3 point" else orig_window
        m = ind.IndependentRsm(
            fn, grid_order=2 if order == "geocal 3 point" else order, tres=tres
        )
        evals[f"independent, order {order}"] = m.ic_xyz
    ind.window = orig_window
    m = ind.IndependentRsm(fn, tres=tres)
    evals = {"geocal (padded)": g_ic, **evals}
    print(
        f"\ncase {case} ({m.kind()}), {len(fwd)} forward table points, distance to the spreadsheet (r, c) in pixels:"
    )
    res = {}
    for name, f in evals.items():
        if name == "independent, order geocal 3 point":
            ind.window = geocal_window
        d = []
        for rec in fwd:
            lat, lon = (math.degrees(v) for v in rec["rad"])
            xyz = m.id.to_rsm(lat, lon, rec["h"], m.xref)
            ic = f(*xyz)
            d.append(math.hypot(ic[0] - rec["r"], ic[1] - rec["c"]))
        ind.window = orig_window
        res[name] = d
        print(f"  {name:34s} max {max(d):9.3g}  median {np.median(d):9.3g}")
    a = np.array(res["geocal (padded)"])
    b = np.array(res["independent, order geocal 3 point"])
    print(
        f"  geocal against the 3 point evaluation, largest |difference of the distances|: {np.abs(a - b).max():.3g}"
    )
    worst = [(d, rec) for d, rec in zip(a, fwd) if d > 0.1]
    for d, rec in worst:
        print(
            f"  geocal {d:.3g} px off at r {rec['r']:.0f} c {rec['c']:.0f} h {rec['h']:.0f}{' (outside the RSM domain)' if rec['star'] else ''}"
        )
    # The inverse table's ground points belong to the integer pixel nearest
    # its (r, c) (k93), so that is the truth there.
    d3, dg = [], []
    for rec in inv:
        lat, lon = (math.degrees(v) for v in rec["rad"])
        xyz = m.id.to_rsm(lat, lon, rec["h"], m.xref)
        truth = np.round([rec["r"], rec["c"]])
        d3.append(np.hypot(*(m.ic_xyz(*xyz) - truth)))
        dg.append(np.hypot(*(g_ic(*xyz) - truth)))
    print(
        f"  inverse table ({len(inv)} points), distance to the nearest integer pixel: independent order 3"
        f" max {max(d3):.3g} median {np.median(d3):.3g}; geocal max {max(dg):.3g} median {np.median(dg):.3g}"
    )

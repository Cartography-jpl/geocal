"""Candidate K93: the errors in NGA's expected value spreadsheets
(CaseN_Expected_Values.xls), each with the computation that shows it.

Run: py.sh python candidates/k93_nga_xls_errors.py
(The CSV files from the .xls: see rsm_samples_compare.py.)

The maintainer says the spreadsheets have errors. Each spreadsheet row gives
one ground point five ways: decimal degrees, D M S, radians, "USR" (ECEF)
and "RSM" (the RSM ground system). For every row this prints what
disagrees, and where the image coordinate is concerned, both an independent
numpy evaluation of the TREs (rsm_samples_independent.py) and geocal's
Rsm.image_coordinate (identical to 1e-6 pixel wherever geocal reads the
file; rifle: MSP agrees with geocal to 1e-9 pixel on the inverse tables).

Printed:
1. Inverse tables (all cases): the image coordinate of each ground point
   (from its radian columns) is an integer pixel to 2e-7 pixel (1e-3 for
   the grid cases, the interpolation), and the spreadsheet (r, c) is that
   integer plus up to 0.5 in each axis. So the ground points were computed
   from rounded (r, c) and the unrounded values were printed: the expected
   (r, c) are round(r), round(c). This is the 0.1 to 0.73 pixel of rifle's
   F12.1 notes.
2. Rows whose representations disagree by more than 0.5 m, with the
   culprit (meters, lat/lon separately), and for the inverse rows the
   height the USR columns really have and the image coordinate there.
3. Case 4: the forward table's RSM columns are geodetic radians, though its
   RSMIDA says rectangular (the inverse table's are rectangular).
Decimal degrees are rounded to 6 to 8 places in cases 5 to 7 and in every
inverse table (up to 5 cm): use the radian columns.
"""

import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))

import numpy as np
import rsm_samples_independent as ind

try:
    import geocal
    import pynitf
except ImportError:
    geocal = None

M_DEG = 111_000.0  # m per degree latitude, near enough for naming culprits


def geocal_ic(case: int):
    if geocal is None or case in (4, 5):
        return None
    rsm = (
        pynitf.NitfFile(os.path.join(ind.SRC, f"i_6130{ind.FILES[case]}.ntf"))
        .image_segment[0]
        .rsm
    )

    def f(lat: float, lon: float, h: float) -> np.ndarray:
        r = rsm.image_coordinate(geocal.Geodetic(lat, lon, h))
        r = r[0] if isinstance(r, tuple) else r
        return np.array([r.line, r.sample])

    return f


print(
    "1. inverse tables: image coordinate of the spreadsheet ground point (radian columns)"
)
others = []
for case in range(1, 8):
    fn = os.path.join(ind.SRC, f"i_6130{ind.FILES[case]}.ntf")
    tres = (
        ind.read_tres_parsed(os.path.join(ind.SRC, "Case4_parsed.txt"))
        if case == 4
        else None
    )
    m = ind.IndependentRsm(fn, tres=tres)
    gic = geocal_ic(case)
    fwd, inv = ind.expected(case)
    frac, frac_g, off = [], [], []
    for rec in inv:
        lat, lon = (math.degrees(v) for v in rec["rad"])
        ic = m.image_coordinate(lat, lon, rec["h"])
        if np.abs(ic - np.round(ic)).max() > 0.01:
            continue  # a gross row, part 2
        frac.append(np.abs(ic - np.round(ic)).max())
        off.append(np.abs(np.array([rec["r"], rec["c"]]) - np.round(ic)).max())
        if gic:
            g = gic(lat, lon, rec["h"])
            frac_g.append(np.abs(g - np.round(ic)).max())
    gtxt = f", geocal {max(frac_g):.2g}" if frac_g else ", geocal can't read the file"
    print(
        f"  case {case}: {len(frac)} of {len(inv)} rows map to an integer pixel within"
        f" {max(frac):.2g} px (independent){gtxt}; spreadsheet (r, c) - that integer:"
        f" max {max(off):.3f} per axis, median {np.median(off):.3f}"
    )

    for kind, rows in (("fwd", fwd), ("inv", inv)):
        for rec in rows:
            lat_r, lon_r = (math.degrees(v) for v in rec["rad"])
            h = rec["h"]
            msgs = []
            dlat, dlon = (
                (rec["lat"] - lat_r) * M_DEG,
                (rec["lon"] - lon_r) * M_DEG * math.cos(math.radians(lat_r)),
            )
            if math.hypot(dlat, dlon) > 0.5:
                msgs.append(
                    f"decimal degrees vs radians: lat {dlat:+.1f} m, lon {dlon:+.1f} m"
                )
            if not math.isnan(rec["dms"][1]):
                ddl = (rec["dms"][0] - rec["lat"]) * M_DEG
                ddn = (
                    (rec["dms"][1] - rec["lon"]) * M_DEG * math.cos(math.radians(lat_r))
                )
                if math.hypot(ddl, ddn) > 0.5:
                    msgs.append(
                        f"D M S vs decimal degrees: lat {ddl:+.1f} m, lon {ddn:+.1f} m"
                    )
            usr = ind.ecef_to_geodetic(rec["usr"])
            e = np.linalg.norm(ind.geodetic_to_ecef(lat_r, lon_r, h) - rec["usr"])
            if e > 0.5:
                msgs.append(
                    f"USR vs radians at h {h:.0f}: {e:.1f} m; the USR point is lat {usr[0]:.8f} lon {usr[1]:.8f}"
                    f" h {usr[2]:.2f}, its image coordinate {np.round(m.image_coordinate(*usr), 4)}"
                )
            if case != 4 or kind == "inv":
                rsm_mine = m.id.to_rsm(lat_r, lon_r, h, m.xref)
                d = rsm_mine - rec["rsm"]
                if m.id.grndd != "R":
                    d = d * np.array(
                        [6.37e6 * math.cos(math.radians(lat_r)), 6.37e6, 1]
                    )
                if np.linalg.norm(d) > 0.5 and e <= 0.5:
                    msgs.append(f"RSM columns vs radians: {np.linalg.norm(d):.1f} m")
            if msgs:
                others.append(
                    f"  case {case} {kind} r {rec['r']:.2f} c {rec['c']:.2f} h {h:.0f}: "
                    + "; ".join(msgs)
                )
    if case == 4:
        rec = fwd[0]
        lat_r, lon_r = (math.degrees(v) for v in rec["rad"])
        others.append(
            f"  case 4 fwd: ground system {m.id.grndd}, but RSM columns of row 1 are {rec['rsm']}"
            f" (radians), not the rectangular {np.round(m.id.to_rsm(lat_r, lon_r, rec['h'], m.xref), 3)}"
        )
print("\n2./3. rows whose representations disagree (> 0.5 m):")
print("\n".join(others))

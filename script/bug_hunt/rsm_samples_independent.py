"""Phase 10 F12 item 1 (frenchpeas): NGA's RSM samples, checked without MSP.

MSP isn't on frenchpeas, so the third vote here is an independent evaluation
of the RSM TREs in numpy. This module reads the RSM TREs straight from the
NITF bytes (no geocal, no pynitf; field layouts of STDI-0002 App. U, checked
against NGA's CaseN_parsed.txt) and evaluates:

* RSMPCA rational polynomials (one section, or several with RSMPIA),
* RSMGGA grids with RSMGIA sections, per plane x offsets and per plane
  sizes (what geocal can't read, finding 202), Lagrange interpolation of a
  given order,
* the polynomial plus grid sum (case 5),
* the image to ground solve at a geodetic height (Newton, to 1e-9 pixel).

Run as a program it compares, for each case, geocal, this evaluation and the
spreadsheet (CSV files from $BH_WORK/rifle/samplersm, see
rsm_samples_compare.py), and checks the spreadsheet against itself: its
latitude/longitude/height, its "USR" (ECEF) columns and its "RSM" columns
must be the same point.

Usage: py.sh python rsm_samples_independent.py [CASE ...]   (default 1..7)
The candidates k91 onward import this module.
"""

from __future__ import annotations

import csv
import math
import os
import re
import sys

import numpy as np

SRC = os.environ.get("BH_SAMPLERSM") or next(
    (
        d
        for d in ("/bigdata/smyth/SampleRsm", "/data2/smythdata/SampleRsm")
        if os.path.isdir(d)
    ),
    "/bigdata/smyth/SampleRsm",
)
CSV = os.path.join(
    os.environ.get("BH_WORK", "/data2/smythdata/geocal-build/bug_hunt"),
    "rifle",
    "samplersm",
)
FILES = dict(zip(range(1, 8), "abcdefg"))

# ---------------------------------------------------------------- WGS-84
A_WGS = 6378137.0
F_WGS = 1 / 298.257223563
E2 = F_WGS * (2 - F_WGS)


def geodetic_to_ecef(lat_deg: float, lon_deg: float, h: float) -> np.ndarray:
    lat, lon = math.radians(lat_deg), math.radians(lon_deg)
    n = A_WGS / math.sqrt(1 - E2 * math.sin(lat) ** 2)
    return np.array(
        [
            (n + h) * math.cos(lat) * math.cos(lon),
            (n + h) * math.cos(lat) * math.sin(lon),
            (n * (1 - E2) + h) * math.sin(lat),
        ]
    )


def ecef_to_geodetic(p: np.ndarray) -> tuple[float, float, float]:
    x, y, z = p
    lon = math.atan2(y, x)
    r = math.hypot(x, y)
    lat = math.atan2(z, r * (1 - E2))
    for _ in range(10):
        n = A_WGS / math.sqrt(1 - E2 * math.sin(lat) ** 2)
        h = r / math.cos(lat) - n
        lat = math.atan2(z, r * (1 - E2 * n / (n + h)))
    n = A_WGS / math.sqrt(1 - E2 * math.sin(lat) ** 2)
    h = r / math.cos(lat) - n
    return math.degrees(lat), math.degrees(lon), h


# ---------------------------------------------------------------- TREs
def read_tres(fname: str) -> list[tuple[str, str]]:
    """All RSM TREs of the file as (tag, data), in file order. The TREs are
    in the image subheader or (NGA's samples) a TRE_OVERFLOW DES at the end
    of the file, so search the first and the last 4 MB."""
    with open(fname, "rb") as fh:
        head = fh.read(4_000_000)
        fh.seek(max(os.path.getsize(fname) - 4_000_000, 4_000_000))
        head = (head + b"#" + fh.read()).decode("latin-1")
    res = []
    pos = 0
    pat = re.compile(r"RSM[A-Z]{3}(\d{5})")
    while True:
        m = pat.search(head, pos)
        if not m:
            break
        n = int(m.group(1))
        res.append((m.group(0)[:6], head[m.end() : m.end() + n]))
        pos = m.end() + n
    return res


def read_tres_parsed(fname: str) -> list[tuple[str, str]]:
    """The same from NGA's CaseN_parsed.txt: its quoted field values, in TRE
    order and at full width, joined back into the TRE data. Used for case 4,
    whose NITF is damaged (see k92)."""
    res: list[tuple[str, str]] = []
    tag, n, parts = None, 0, []
    with open(fname, encoding="latin-1") as fh:
        lines = fh.readlines()
    for line in lines:
        m = re.match(r"^(\w+)_tag_name\t'(\w+)'", line)
        if m:
            if tag:
                res.append((tag, "".join(parts)))
            tag, parts = m.group(2), []
            continue
        m = re.match(r"^\w+_tag_length\t'(\d+)'", line)
        if m:
            n = int(m.group(1))
            continue
        m = re.match(r"^[^\t]+\t'(.*)'\s*$", line)
        if m and tag:
            parts.append(m.group(1))
    if tag:
        res.append((tag, "".join(parts)))
    del n
    return res


class Fields:
    def __init__(self, s: str) -> None:
        self.s, self.p = s, 0

    def str(self, n: int) -> str:
        v = self.s[self.p : self.p + n]
        self.p += n
        return v

    def f(self, n: int = 21) -> float:
        v = self.str(n)
        return float("nan") if not v.strip() else float(v)

    def i(self, n: int) -> int:
        return int(self.str(n))


class RsmId:
    def __init__(self, s: str) -> None:
        f = Fields(s)
        f.str(80 + 40 + 40 + 40 + 40)
        f.str(4 + 2 + 2 + 2 + 2 + 9 + 8 + 8 + 21 + 21)
        self.grndd = f.str(1)
        self.origin = np.array([f.f() for _ in range(3)])
        self.rot = np.array([f.f() for _ in range(9)]).reshape(3, 3)

    def to_rsm(self, lat: float, lon: float, h: float, xref: float) -> np.ndarray:
        """Ground point to the RSM ground coordinates. xref picks the
        longitude branch for geodetic systems (lon near xref)."""
        if self.grndd == "R":
            # The nine fields fill the matrix by columns: the RSM x axis is
            # (XUXR, YUXR, ZUXR) in this reading. Checked: the spreadsheet's
            # RSM columns agree with this to 5e-5 m, the other way round is
            # off by hundreds of meters.
            return self.rot.T @ (geodetic_to_ecef(lat, lon, h) - self.origin)
        x = math.radians(lon)
        x += 2 * math.pi * round((xref - x) / (2 * math.pi))
        return np.array([x, math.radians(lat), h])


def poly_eval(
    mx: tuple[int, int, int], c: np.ndarray, x: float, y: float, z: float
) -> float:
    """STDI-0002 order: x varies fastest, then y, then z."""
    res, k = 0.0, 0
    for iz in range(mx[2] + 1):
        for iy in range(mx[1] + 1):
            for ix in range(mx[0] + 1):
                res += c[k] * x**ix * y**iy * z**iz
                k += 1
    return res


class RationalPolynomial:
    def __init__(self, s: str) -> None:
        f = Fields(s)
        f.str(120)
        self.rsn, self.csn = f.i(3), f.i(3)
        f.f(), f.f()
        self.off = np.array([f.f() for _ in range(5)])  # r c x y z
        self.scale = np.array([f.f() for _ in range(5)])
        self.polys = []
        for _ in range(4):
            mx = (f.i(1), f.i(1), f.i(1))
            n = f.i(3)
            self.polys.append((mx, np.array([f.f() for _ in range(n)])))

    def __call__(self, x: float, y: float, z: float) -> np.ndarray:
        xn = (x - self.off[2]) / self.scale[2]
        yn = (y - self.off[3]) / self.scale[3]
        zn = (z - self.off[4]) / self.scale[4]
        v = [poly_eval(mx, c, xn, yn, zn) for mx, c in self.polys]
        return np.array(
            [
                v[0] / v[1] * self.scale[0] + self.off[0],
                v[2] / v[3] * self.scale[1] + self.off[1],
            ]
        )


class SectionIndex:
    """RSMPIA or RSMGIA."""

    def __init__(self, s: str) -> None:
        f = Fields(s)
        f.str(120)
        self.rlow = np.array([f.f() for _ in range(10)])
        self.clow = np.array([f.f() for _ in range(10)])
        self.rnis, self.cnis, self.tnis = f.i(3), f.i(3), f.i(3)
        self.rssiz, self.cssiz = f.f(), f.f()

    def low(self, x: float, y: float, z: float) -> tuple[float, float]:
        t = np.array([1, x, y, z, x * x, x * y, x * z, y * y, y * z, z * z])
        return float(self.rlow @ t), float(self.clow @ t)

    def section(self, x: float, y: float, z: float) -> tuple[int, int]:
        r, c = self.low(x, y, z)
        i = min(max(math.floor(r / self.rssiz), 0), self.rnis - 1)
        j = min(max(math.floor(c / self.cssiz), 0), self.cnis - 1)
        return i + 1, j + 1


def lagrange(vals: list[float], pos: list[float], t: float) -> float:
    res = 0.0
    for a, (va, pa) in enumerate(zip(vals, pos)):
        w = 1.0
        for b, pb in enumerate(pos):
            if b != a:
                w *= (t - pb) / (pa - pb)
        res += va * w
    return res


def window(t: float, order: int, n: int) -> list[int]:
    """order + 1 consecutive indexes around t (0 <= index < n)."""
    if order % 2:
        s = math.floor(t) - (order - 1) // 2
    else:
        s = math.floor(t + 0.5) - order // 2
    s = min(max(s, 0), n - order - 1)
    return list(range(s, s + order + 1))


class Grid:
    def __init__(self, s: str) -> None:
        f = Fields(s)
        f.str(120)
        self.rsn, self.csn = f.i(3), f.i(3)
        f.f(), f.f()
        self.intord = f.i(1)
        npln = f.i(3)
        self.dz, self.dx, self.dy = f.f(), f.f(), f.f()
        self.z0, self.x0, self.y0 = f.f(), f.f(), f.f()
        refrow, refcol = f.i(9), f.i(9)
        tr, tc, fr, fc = f.i(2), f.i(2), f.i(1), f.i(1)
        self.xoff = [0] + [0] * (npln - 1)
        self.yoff = [0] + [0] * (npln - 1)
        for k in range(1, npln):
            self.xoff[k], self.yoff[k] = f.i(4), f.i(4)
        self.planes = []
        for k in range(npln):
            nx, ny = f.i(3), f.i(3)
            r = np.empty((nx, ny))
            c = np.empty((nx, ny))
            for i in range(nx):
                for j in range(ny):
                    r[i, j] = f.f(tr) / 10**fr + refrow
                    c[i, j] = f.f(tc) / 10**fc + refcol
            self.planes.append((r, c))
        self.npln = npln

    def plane_value(self, k: int, x: float, y: float, order: int) -> np.ndarray:
        r, c = self.planes[k]
        tx = (x - self.x0) / self.dx - self.xoff[k]
        ty = (y - self.y0) / self.dy - self.yoff[k]
        wi = window(tx, order, r.shape[0])
        wj = window(ty, order, r.shape[1])
        out = []
        for g in (r, c):
            col = [lagrange([g[i, j] for i in wi], wi, tx) for j in wj]
            out.append(lagrange(col, wj, ty))
        return np.array(out)

    def __call__(
        self, x: float, y: float, z: float, order: int | None = None
    ) -> np.ndarray:
        order = self.intord if order is None else order
        tz = (z - self.z0) / self.dz
        wk = window(tz, order, self.npln)
        v = [self.plane_value(k, x, y, order) for k in wk]
        return np.array([lagrange([a[i] for a in v], wk, tz) for i in (0, 1)])


class GroundAdjustment:
    """RSMAPA with only the six ground space parameters (case 6): a local
    translation (dx, dy, dz) and small rotations (omega, phi, kappa). The
    adjusted point is L + d + W L in the local system, W = [[0, k, -p],
    [-k, 0, o], [p, -o, 0]]. Of the four sign conventions this is the one
    that reproduces the spreadsheet's forward table to 2e-7 pixel (the
    others 0.016 to 0.025 pixel; no adjustment 0.0125)."""

    def __init__(self, s: str) -> None:
        f = Fields(s)
        f.str(80 + 40 + 40)
        n = f.i(2)
        self.origin = np.array([f.f() for _ in range(3)])
        self.axes = np.array([f.f() for _ in range(9)]).reshape(3, 3).T
        idx = [f.str(2) for _ in range(36)]
        if [x.strip() for x in idx] != [""] * 20 + [
            "01",
            "02",
            "03",
            "04",
            "05",
            "06",
        ] + [""] * 10:
            raise NotImplementedError(f"RSMAPA parameters {idx}")
        v = [float(s[len(s) - 21 * (n - k) :][:21]) for k in range(n)]
        self.d = np.array(v[:3])
        o, p, k = v[3:6]
        self.w = np.array([[0, k, -p], [-k, 0, o], [p, -o, 0]])

    def __call__(self, lat: float, lon: float, h: float) -> tuple[float, float, float]:
        loc = self.axes @ (geodetic_to_ecef(lat, lon, h) - self.origin)
        loc = loc + self.d + self.w @ loc
        return ecef_to_geodetic(self.origin + self.axes.T @ loc)


def pad_grid_tre(s: str, zero_offsets_only: bool = False) -> str:
    """An RSMGGA TRE that means the same as s but has every per plane x/y
    offset 0 and the same number of points in every plane: the initial x/y
    move to the smallest offset, and each plane is padded with blank
    (missing) values. That is the only form geocal reads (finding 202, k90).
    With zero_offsets_only the offsets are set to +000 and nothing else
    changes (a different grid: only to show the next refusal)."""
    f = Fields(s)
    head = f.str(120 + 3 + 3 + 21 + 21 + 1)
    npln = f.i(3)
    deltas = f.str(63)
    zfirst_etc = f.str(21)  # ZPLN1, kept as written
    x0, y0 = f.f(), f.f()
    ref = f.str(9 + 9)
    tr, tc = f.i(2), f.i(2)
    fr_fc = f.str(2)
    xoff, yoff = [0], [0]
    for _ in range(1, npln):
        xoff.append(f.i(4))
        yoff.append(f.i(4))
    planes = []
    for _ in range(npln):
        nx, ny = f.i(3), f.i(3)
        vals = [[f.str(tr + tc) for _ in range(ny)] for _ in range(nx)]
        planes.append(vals)
    dx = float(deltas[21:42])
    dy = float(deltas[42:63])
    out = [head, f"{npln:03d}", deltas]
    if zero_offsets_only:
        out += [
            zfirst_etc,
            f"{x0:+21.14E}",
            f"{y0:+21.14E}",
            ref,
            f"{tr:02d}{tc:02d}",
            fr_fc,
        ]
        out += ["+000+000"] * (npln - 1)
        for p in planes:
            out.append(f"{len(p):03d}{len(p[0]):03d}")
            out += [v for row in p for v in row]
        return "".join(out)
    mx, my = min(xoff), min(yoff)
    nx = max(o - mx + len(p) for o, p in zip(xoff, planes))
    ny = max(o - my + len(p[0]) for o, p in zip(yoff, planes))
    out += [zfirst_etc, f"{x0 + mx * dx:+21.14E}", f"{y0 + my * dy:+21.14E}", ref]
    out += [f"{tr:02d}{tc:02d}", fr_fc]
    out += ["+000+000"] * (npln - 1)
    blank = " " * (tr + tc)
    for o, q, p in zip(xoff, yoff, planes):
        out.append(f"{nx:03d}{ny:03d}")
        for i in range(nx):
            for j in range(ny):
                ii, jj = i - (o - mx), j - (q - my)
                ok = 0 <= ii < len(p) and 0 <= jj < len(p[0])
                out.append(p[ii][jj] if ok else blank)
    return "".join(out)


class IndependentRsm:
    """Ground to image and image to ground from the raw TREs of one file."""

    def __init__(
        self, fname: str, grid_order: int | None = None, tres: list | None = None
    ) -> None:
        self.tres = read_tres(fname) if tres is None else tres
        self.grid_order = grid_order
        d: dict[str, list[str]] = {}
        for t, s in self.tres:
            d.setdefault(t, []).append(s)
        self.id = RsmId(d["RSMIDA"][0])
        self.rp = {
            (p.rsn, p.csn): p for p in map(RationalPolynomial, d.get("RSMPCA", []))
        }
        self.grid = {(g.rsn, g.csn): g for g in map(Grid, d.get("RSMGGA", []))}
        self.pia = SectionIndex(d["RSMPIA"][0]) if "RSMPIA" in d else None
        self.gia = SectionIndex(d["RSMGIA"][0]) if "RSMGIA" in d else None
        self.apa = GroundAdjustment(d["RSMAPA"][0]) if "RSMAPA" in d else None
        some = next(iter(self.rp.values())) if self.rp else None
        self.xref = some.off[2] if some else next(iter(self.grid.values())).x0

    def kind(self) -> str:
        k = []
        if self.rp:
            k.append(f"RP x{len(self.rp)}")
        if self.grid:
            k.append(
                f"grid x{len(self.grid)} INTORD {next(iter(self.grid.values())).intord}"
            )
        return " + ".join(k) + f", ground {self.id.grndd}"

    def ic_xyz(self, x: float, y: float, z: float) -> np.ndarray:
        res = np.zeros(2)
        if self.rp:
            sec = self.pia.section(x, y, z) if self.pia else (1, 1)
            res += self.rp[sec](x, y, z)
        if self.grid:
            sec = self.gia.section(x, y, z) if self.gia else (1, 1)
            res += self.grid[sec](x, y, z, self.grid_order)
        return res

    def image_coordinate(self, lat: float, lon: float, h: float) -> np.ndarray:
        if self.apa is not None:
            lat, lon, h = self.apa(lat, lon, h)
        return self.ic_xyz(*self.id.to_rsm(lat, lon, h, self.xref))

    def ground_coordinate(
        self, r: float, c: float, h: float, guess: tuple[float, float]
    ) -> tuple[float, float]:
        lat, lon = guess
        for _ in range(50):
            f0 = self.image_coordinate(lat, lon, h) - (r, c)
            if np.abs(f0).sum() < 1e-9:
                break
            e = 1e-7
            j = np.column_stack(
                [
                    (self.image_coordinate(lat + e, lon, h) - (r, c) - f0) / e,
                    (self.image_coordinate(lat, lon + e, h) - (r, c) - f0) / e,
                ]
            )
            dlat, dlon = np.linalg.solve(j, -f0)
            lat, lon = lat + dlat, lon + dlon
        return lat, lon


# ---------------------------------------------------------------- spreadsheet
def num(s: str) -> float | None:
    s = s.strip().rstrip("*")
    try:
        return float(s)
    except ValueError:
        return None


def expected(case: int) -> tuple[list, list]:
    """(forward, inverse) rows of the spreadsheet: dicts with r c h lat lon
    (degrees) dms (lat, lon from the D M S columns) rad (lat, lon) usr (3)
    rsm (3) star. Only the first two r,c tables (the later ones are
    partial derivatives and covariances)."""
    fwd, inv, section = [], [], 0
    with open(os.path.join(CSV, f"case{case}_Sheet1.csv")) as fh:
        for row in csv.reader(fh):
            if len(row) >= 2 and row[0] == "r" and row[1] == "c":
                section += 1
                continue
            if section not in (1, 2) or len(row) < 19:
                continue
            v = [num(x) for x in row[:19]]
            if None in v[:5] or None in v[11:19]:
                continue
            dms = [math.nan if x is None else x for x in v[5:11]]
            rec = {
                "r": v[0],
                "c": v[1],
                "h": v[2],
                "lat": v[3],
                "lon": v[4],
                "dms": (
                    dms[0] + dms[1] / 60 + dms[2] / 3600,
                    -(dms[3] + dms[4] / 60 + dms[5] / 3600),
                ),
                "rad": (v[11], v[12]),
                "usr": np.array(v[13:16]),
                "rsm": np.array(v[16:19]),
                "star": "*" in row[0] or "*" in row[1],
            }
            (fwd if section == 1 else inv).append(rec)
    return fwd, inv


def ground_m(lat1: float, lon1: float, lat2: float, lon2: float, h: float = 0) -> float:
    return float(
        np.linalg.norm(
            geodetic_to_ecef(lat1, lon1, h) - geodetic_to_ecef(lat2, lon2, h)
        )
    )


def xls_self_check(ind: IndependentRsm, rec: dict) -> dict:
    """Disagreements, in meters, between the representations of one
    spreadsheet ground point: decimal degrees (rounded in the spreadsheet)
    against D M S, radians, USR; the RSM columns against the radians."""
    lat, lon, h = rec["lat"], rec["lon"], rec["h"]
    dlon = rec["dms"][1]
    # the D M S longitude columns say W; east of Greenwich would be odd here
    out = {
        "dms": ground_m(lat, lon, rec["dms"][0], dlon),
        "rad": ground_m(
            lat, lon, math.degrees(rec["rad"][0]), math.degrees(rec["rad"][1])
        ),
        "usr": float(
            np.linalg.norm(
                geodetic_to_ecef(
                    math.degrees(rec["rad"][0]), math.degrees(rec["rad"][1]), h
                )
                - rec["usr"]
            )
        ),
    }
    rsm_mine = ind.id.to_rsm(
        math.degrees(rec["rad"][0]), math.degrees(rec["rad"][1]), h, ind.xref
    )
    if ind.id.grndd == "R":
        out["rsm"] = float(np.linalg.norm(rsm_mine - rec["rsm"]))
    else:
        d = rsm_mine - rec["rsm"]
        out["rsm"] = math.hypot(
            d[0] * 6.37e6 * math.cos(rsm_mine[1]), d[1] * 6.37e6
        ) + abs(d[2])
    return out


# ---------------------------------------------------------------- compare
def geocal_rsm(fn: str):
    import geocal  # noqa: F401
    import pynitf

    f = pynitf.NitfFile(fn)
    return f.image_segment[0].rsm


def run(case: int) -> None:
    fn = os.path.join(SRC, f"i_6130{FILES[case]}.ntf")
    # i_6130d.ntf is damaged in its RSMGGA TREs (k92): use NGA's parse
    tres = (
        read_tres_parsed(os.path.join(SRC, "Case4_parsed.txt")) if case == 4 else None
    )
    ind = IndependentRsm(fn, tres=tres)
    print(f"=== case {case}: {os.path.basename(fn)} ({ind.kind()})")
    try:
        g = geocal_rsm(fn)
    except Exception as e:  # noqa: BLE001
        print(f"geocal can't read it: {type(e).__name__}: {e}")
        g = None
    if g is not None:
        from geocal import Geodetic, ImageCoordinate
    fwd, inv = expected(case)
    print("xls ground point = its radian columns; fwd in m, inv in pixels")
    print(
        "kind      r        c      h   ind-xls  geocal-ind  geocal-xls  | xls self: dms   rad    usr(rad) rsm(rad) (m)"
    )
    worst: dict[str, float] = {}

    def note(k: str, v: float) -> None:
        if not math.isnan(v):
            worst[k] = max(worst.get(k, 0), v)

    for rec in fwd:
        xlat, xlon = (math.degrees(x) for x in rec["rad"])
        lat, lon = ind.ground_coordinate(rec["r"], rec["c"], rec["h"], (xlat, xlon))
        a = ground_m(lat, lon, xlat, xlon, rec["h"])
        b = c = float("nan")
        if g is not None:
            gp = g.ground_coordinate_approx_height(
                ImageCoordinate(rec["r"], rec["c"]), rec["h"]
            )
            b = ground_m(gp.latitude, gp.longitude, lat, lon, rec["h"])
            c = ground_m(gp.latitude, gp.longitude, xlat, xlon, rec["h"])
        s = xls_self_check(ind, rec)
        for k, v in (("fwd ind-xls", a), ("fwd geocal-ind", b), ("fwd geocal-xls", c)):
            note(k, v)
        note("fwd xls self", max(s.values()))
        flag = "  <--" if a > 0.01 or max(s.values()) > 0.1 else ""
        print(
            f"fwd {rec['r']:8.1f} {rec['c']:8.1f} {rec['h']:6.0f}{'*' if rec['star'] else ' '}"
            f" {a:9.2g} {b:10.2g} {c:10.2g}  | {s['dms']:7.2g} {s['rad']:6.2g} {s['usr']:6.2g} {s['rsm']:6.2g}{flag}"
        )
    for rec in inv:
        xlat, xlon = (math.degrees(x) for x in rec["rad"])
        ic = ind.image_coordinate(xlat, xlon, rec["h"])
        a = math.hypot(*(ic - (rec["r"], rec["c"])))
        # the same from the spreadsheet's own RSM columns and USR columns
        icr = ind.ic_xyz(*rec["rsm"])
        lat2, lon2, h2 = ecef_to_geodetic(rec["usr"])
        icu = ind.image_coordinate(lat2, lon2, h2)
        ar = math.hypot(*(icr - (rec["r"], rec["c"])))
        au = math.hypot(*(icu - (rec["r"], rec["c"])))
        b = c = float("nan")
        if g is not None:
            gi = g.image_coordinate(Geodetic(xlat, xlon, rec["h"]))
            gi = gi[0] if isinstance(gi, tuple) else gi
            b = math.hypot(gi.line - ic[0], gi.sample - ic[1])
            c = math.hypot(gi.line - rec["r"], gi.sample - rec["c"])
        s = xls_self_check(ind, rec)
        for k, v in (("inv ind-xls", a), ("inv geocal-ind", b), ("inv geocal-xls", c)):
            note(k, v)
        note("inv xls self", max(s.values()))
        flag = "  <--" if a > 0.01 or max(s.values()) > 0.1 else ""
        print(
            f"inv {rec['r']:8.1f} {rec['c']:8.1f} {rec['h']:6.0f} "
            f" {a:9.2g} {b:10.2g} {c:10.2g}  | {s['dms']:7.2g} {s['rad']:6.2g} {s['usr']:6.2g} {s['rsm']:6.2g}"
            f"  (from xls RSM cols {ar:.2g}, USR cols {au:.2g} px){flag}"
        )
    print(
        f"SUMMARY case {case}: " + ", ".join(f"{k} {v:.3g}" for k, v in worst.items())
    )


if __name__ == "__main__":
    for c in [int(x) for x in sys.argv[1:]] or list(range(1, 8)):
        run(c)

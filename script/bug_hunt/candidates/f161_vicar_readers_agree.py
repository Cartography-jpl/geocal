"""Candidate F161: do VicarLiteRasterImage, VicarRasterImage (the VICAR
library) and GDAL (the VICAR plugin) agree on a VICAR file, and with the file?

Run: py.sh python candidates/f161_vicar_readers_agree.py

The files are written here byte by byte (label and data), so the right
answer doesn't come from any of the three readers. Pixel (band b, line l,
sample s) holds 1000 b + 10 l + s (+ 0.25 for REAL and DOUB).

Part 1, the data: band organisation (BSQ, BIL, BIP), the byte order (INTFMT
and REALFMT), the type, a binary prefix (NBB) and binary header (NLB).

Part 2, the map: GeoTIFF tags as text in the GEOTIFF property. The right
longitude and latitude of the centre of pixel (0, 0) is worked out here from
the GeoTIFF rules (pixel is area: the tie point is the corner of the pixel;
pixel is point: its centre).

Part 3, the RPC: VicarLiteFile::rpc sets error_bias and error_random to 0
(vicar_lite_file.cc:640) where VicarFile::rpc reads RPC_FIELD2 and 3.
"""

import os
import struct
import subprocess
import sys
import tempfile

import geocal
import numpy as np

NB, NL, NS = 3, 4, 5
FMT = {
    "BYTE": ("B", 1),
    "HALF": ("h", 2),
    "FULL": ("i", 4),
    "REAL": ("f", 4),
    "DOUB": ("d", 8),
}


def value(typ, b, line, s):
    v = 1000 * b + 10 * line + s
    if typ == "BYTE":
        return (50 * b + 10 * line + s) % 256
    if typ in ("REAL", "DOUB"):
        return v + 0.25
    return v


def write_vicar(fname, typ, org="BSQ", high=False, nbb=0, nlb=0, prop="", nb=NB):
    code, size = FMT[typ]
    n1, n2, n3 = {"BSQ": (NS, NL, nb), "BIL": (NS, nb, NL), "BIP": (nb, NS, NL)}[org]
    recsize = nbb + n1 * size
    end = ">" if high else "<"
    lbl = (
        f"FORMAT='{typ}'  TYPE='IMAGE'  BUFSIZ=20480  DIM=3  EOL=0  "
        f"RECSIZE={recsize}  ORG='{org}'  NL={NL}  NS={NS}  NB={nb}  N1={n1}  "
        f"N2={n2}  N3={n3}  N4=0  NBB={nbb}  NLB={nlb}  "
        f"HOST='{'SUN-SOLR' if high else 'X86-LINUX'}'  "
        f"INTFMT='{'HIGH' if high else 'LOW'}'  "
        f"REALFMT='{'IEEE' if high else 'RIEEE'}'  BHOST='VAX-VMS'  "
        f"BINTFMT='LOW'  BREALFMT='VAX'  BLTYPE=''  {prop}"
        f"TASK='F161'  USER='x'  DAT_TIM='Sun Nov 29 10:00:00 2026'  "
    )
    lblsize = ((len(lbl) + 24) // recsize + 1) * recsize
    lbl = f"LBLSIZE={lblsize}".ljust(24) + lbl
    out = lbl.encode().ljust(lblsize, b"\0")
    out += b"\x77" * (nlb * recsize)
    order = {
        "BSQ": [(b, ln, None) for b in range(nb) for ln in range(NL)],
        "BIL": [(b, ln, None) for ln in range(NL) for b in range(nb)],
        "BIP": [(None, ln, s) for ln in range(NL) for s in range(NS)],
    }[org]
    for b, ln, s in order:
        out += b"\x77" * nbb
        if org == "BIP":
            vals = [value(typ, bb, ln, s) for bb in range(nb)]
        else:
            vals = [value(typ, b, ln, ss) for ss in range(NS)]
        out += struct.pack(end + code * len(vals), *vals)
    with open(fname, "wb") as f:
        f.write(out)


def truth(typ, nb=NB):
    return np.array(
        [
            [[value(typ, b, ln, s) for s in range(NS)] for ln in range(NL)]
            for b in range(nb)
        ]
    )


READER = {
    "lite": "geocal.VicarLiteRasterImage(f, b + 1)",
    "rtl": "geocal.VicarRasterImage(f, b + 1)",
    "gdal": "geocal.GdalRasterImage(f, b + 1)",
}


def read_one(reader, fname, nb):
    """Read every band in a subprocess (a reader may crash)."""
    code = (
        "import geocal, numpy as np, sys\n"
        f"f = {fname!r}\n"
        "res = []\n"
        f"for b in range({nb}):\n"
        f"    img = {READER[reader]}\n"
        f"    res.append(np.array(img.read_double(0, 0, {NL}, {NS})))\n"
        "np.save(sys.argv[1], np.array(res))\n"
    )
    out = fname + "." + reader + ".npy"
    r = subprocess.run(
        [sys.executable, "-c", code, out], capture_output=True, text=True, check=False
    )
    if r.returncode != 0:
        msg = [x for x in r.stderr.strip().split("\n") if "RDRND" not in x]
        return "fails: " + (msg[-1][:90] if msg else f"exit {r.returncode}")
    return np.load(out)


def part1(d):
    print("Part 1: the data. 'right' = every pixel as written")
    cases = [
        ("BSQ HALF low", {"typ": "HALF"}),
        ("BIL HALF low", {"typ": "HALF", "org": "BIL"}),
        ("BIP HALF low", {"typ": "HALF", "org": "BIP"}),
        ("BSQ BYTE low", {"typ": "BYTE"}),
        ("BSQ HALF high", {"typ": "HALF", "high": True}),
        ("BIL FULL high", {"typ": "FULL", "org": "BIL", "high": True}),
        ("BSQ REAL low", {"typ": "REAL"}),
        ("BSQ DOUB low", {"typ": "DOUB"}),
        ("BSQ REAL high", {"typ": "REAL", "high": True}),
        ("BSQ DOUB high", {"typ": "DOUB", "high": True}),
        ("BSQ HALF low NBB=4 NLB=2", {"typ": "HALF", "nbb": 4, "nlb": 2}),
        (
            "BIL HALF high NBB=2 NLB=1",
            {"typ": "HALF", "org": "BIL", "high": True, "nbb": 2, "nlb": 1},
        ),
    ]
    for i, (name, kw) in enumerate(cases):
        fname = os.path.join(d, f"d{i}.img")
        write_vicar(fname, **kw)
        t = truth(kw["typ"])
        res = []
        for reader in READER:
            r = read_one(reader, fname, NB)
            if isinstance(r, str):
                res.append(f"{reader}: {r}")
            elif np.array_equal(r, t):
                res.append(f"{reader}: right")
            else:
                bad = np.argwhere(r != t)[0]
                res.append(
                    f"{reader}: WRONG, {int((r != t).sum())} of {t.size} pixels, "
                    f"first (b, l, s)={tuple(int(x) for x in bad)} is "
                    f"{r[tuple(bad)]} not {t[tuple(bad)]}"
                )
        print(f"  {name}:\n    " + "\n    ".join(res))


GEO = (
    "PROPERTY='GEOTIFF'  GTMODELTYPEGEOKEY='2(ModelTypeGeographic)'  "
    "GTRASTERTYPEGEOKEY='{rt}'  GEOGANGULARUNITSGEOKEY='9102(Angular_Degree)'  "
    "GEOGRAPHICTYPEGEOKEY='4326(GCS_WGS_84)'  {tags}  "
)
AREA, POINT = "1(RasterPixelIsArea)", "2(RasterPixelIsPoint)"
TIE = "MODELTIEPOINTTAG='({i},{j},0,{x},{y},0)'  MODELPIXELSCALETAG='({sx},{sy},0)'"
MAT = "MODELTRANSFORMATIONTAG='({a},{b},0,{x},{c},{d},0,{y},0,0,0,0,0,0,0,1)'"


def centre(a, b, c, dd, x, y, point, col, row):
    """Longitude and latitude of the centre of pixel (row, col): raster
    coordinate (col + 0.5, row + 0.5) for area, (col, row) for point."""
    off = 0.0 if point else 0.5
    i, j = col + off, row + off
    return x + a * i + b * j, y + c * i + dd * j


def map_of(reader, fname):
    code = (
        "import geocal, sys\n"
        f"f = {fname!r}\n"
        "b = 0\n"
        f"img = {READER[reader]}\n"
        "if not img.has_map_info:\n"
        "    print('no map'); sys.exit(0)\n"
        "r = []\n"
        f"for l, s in ((0, 0), ({NL - 1}, {NS - 1})):\n"
        "    g = img.ground_coordinate(geocal.ImageCoordinate(l, s))\n"
        "    r.append(f'{g.longitude:.6f} {g.latitude:.6f}')\n"
        "print('; '.join(r))\n"
    )
    r = subprocess.run(
        [sys.executable, "-c", code], capture_output=True, text=True, check=False
    )
    if r.returncode != 0:
        msg = [x for x in r.stderr.strip().split("\n") if "RDRND" not in x]
        return "fails: " + (msg[-1][:90] if msg else f"exit {r.returncode}")
    return r.stdout.strip().split("\n")[-1]


def part2(d):
    print(
        "Part 2: the map. Longitude and latitude of the centres of pixel (0, 0)"
        f" and ({NL - 1}, {NS - 1})"
    )
    cases = []
    for point in (False, True):
        rt = POINT if point else AREA
        pn = "point" if point else "area"
        cases.append(
            (
                f"tie point at (0, 0), scale 0.5 x 0.25, {pn}",
                GEO.format(
                    rt=rt, tags=TIE.format(i=0, j=0, x=10, y=20, sx=0.5, sy=0.25)
                ),
                (0.5, 0, 0, -0.25, 10, 20, point),
            )
        )
        cases.append(
            (
                f"tie point at raster (2, 1), {pn}",
                GEO.format(
                    rt=rt, tags=TIE.format(i=2, j=1, x=10, y=20, sx=0.5, sy=0.25)
                ),
                (0.5, 0, 0, -0.25, 10 - 2 * 0.5, 20 + 1 * 0.25, point),
            )
        )
        cases.append(
            (
                f"transformation matrix, north up, {pn}",
                GEO.format(
                    rt=rt, tags=MAT.format(a=0.5, b=0, c=0, d=-0.25, x=10, y=20)
                ),
                (0.5, 0, 0, -0.25, 10, 20, point),
            )
        )
        cases.append(
            (
                f"transformation matrix, rotated, {pn}",
                GEO.format(
                    rt=rt, tags=MAT.format(a=0.5, b=0.1, c=0.2, d=-0.25, x=10, y=20)
                ),
                (0.5, 0.1, 0.2, -0.25, 10, 20, point),
            )
        )
    for i, (name, prop, par) in enumerate(cases):
        fname = os.path.join(d, f"m{i}.img")
        write_vicar(fname, "BYTE", prop=prop, nb=1)
        x0, y0 = centre(*par, 0, 0)
        x1, y1 = centre(*par, NS - 1, NL - 1)
        right = f"{x0:.6f} {y0:.6f}; {x1:.6f} {y1:.6f}"
        print(f"  {name}:\n    right: {right}")
        for reader in READER:
            m = map_of(reader, fname)
            print(f"    {reader:5s}: {m}{'' if m == right else '   <-- differs'}")


def part3(d):
    print("Part 3: the RPC's error_bias and error_random through the two readers")
    fname = os.path.join(d, "rpc.img")
    rpc = geocal.Rpc()
    rpc.rpc_type = geocal.Rpc.RPC_B
    rpc.error_bias = 3.5
    rpc.error_random = 1.25
    rpc.line_offset, rpc.line_scale = 50, 50
    rpc.sample_offset, rpc.sample_scale = 50, 50
    rpc.latitude_offset, rpc.latitude_scale = 35, 0.1
    rpc.longitude_offset, rpc.longitude_scale = -118, 0.1
    rpc.height_offset, rpc.height_scale = 100, 500
    ln = [0.0] * 20
    ld = [0.0] * 20
    sn = [0.0] * 20
    sd = [0.0] * 20
    ln[2], sn[1], ld[0], sd[0] = 1.0, 1.0, 1.0, 1.0
    rpc.line_numerator, rpc.line_denominator = ln, ld
    rpc.sample_numerator, rpc.sample_denominator = sn, sd
    f = geocal.VicarRasterImage(fname, "BYTE", 100, 100)
    f.set_rpc(rpc)
    f.write(0, 0, np.zeros((100, 100), dtype=np.int32))
    f.close()
    print(f"  written: error_bias {rpc.error_bias} error_random {rpc.error_random}")
    for name, img in (
        ("rtl", geocal.VicarRasterImage(fname)),
        ("lite", geocal.VicarLiteRasterImage(fname)),
        ("vicar_open", geocal.vicar_open(fname)),
    ):
        r = img.rpc
        print(
            f"  {name:10s}: error_bias {r.error_bias} error_random {r.error_random}"
            f" line_offset {r.line_offset}"
        )


with tempfile.TemporaryDirectory() as d:
    part1(d)
    part2(d)
    part3(d)

"""Candidate F162: a MapInfo written to a VICAR file and read back.

Run: py.sh python candidates/f162_vicar_map_round_trip.py

(a) VicarRasterImage(fname, map_info, ...) for several kinds of map, read
back by the VICAR library (VicarRasterImage), VicarLiteRasterImage and GDAL.
The right answer is the MapInfo given: the ground coordinate of the centres
of the first and the last pixel.

(b) A map set on a file that has one already (opened for UPDATE).
VicarOgr::to_vicar (vicar_ogr.cc:234) writes the tags of the new map and
deletes none of the old one, so a file that goes from a north up map (tie
point and pixel scale) to a rotated one (transformation matrix) holds both.

(c) A double label: label_set(name, value) and the value read back.
"""

import os
import subprocess
import sys
import tempfile

import geocal
import numpy as np

NL, NS = 6, 8


def corners(m):
    r = []
    for x, y in ((0, 0), (NS - 1, NL - 1)):
        g = m.ground_coordinate(x, y)
        r.append(f"{g.longitude:.6f} {g.latitude:.6f}")
    return "; ".join(r)


READER = {
    "rtl": "geocal.VicarRasterImage(f)",
    "lite": "geocal.VicarLiteRasterImage(f)",
    "gdal": "geocal.GdalRasterImage(f)",
}


def map_of(reader, fname):
    code = (
        "import geocal, sys\n"
        f"f = {fname!r}\n"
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


def show(fname, right):
    print(f"    right: {right}")
    for reader in READER:
        m = map_of(reader, fname)
        print(f"    {reader:5s}: {m}{'' if m == right else '   <-- differs'}")


def write(fname, m):
    f = geocal.VicarRasterImage(fname, m, "BYTE")
    f.write(0, 0, np.zeros((NL, NS), dtype=np.int32))
    f.close()


gc = geocal.GeodeticConverter()
rot = np.array([10.0, 0.5, 0.1, 20.0, 0.2, -0.25])
utm = geocal.OgrCoordinateConverter.utm_converter(11)
maps = {
    "north up": geocal.MapInfo(gc, 10, 20, 14, 18.5, NS, NL),
    "north up, point": geocal.MapInfo(gc, 10, 20, 14, 18.5, NS, NL, True),
    "rotated": geocal.MapInfo(gc, rot, NS, NL),
    "rotated, point": geocal.MapInfo(gc, rot, NS, NL, True),
    "across the date line (179 to 181)": geocal.MapInfo(gc, 179, 20, 181, 18.5, NS, NL),
    "Geodetic360 (179 to 181)": geocal.MapInfo(
        geocal.Geodetic360Converter(), 179, 20, 181, 18.5, NS, NL
    ),
    "UTM zone 11": geocal.MapInfo(
        utm, 400000.123456, 3800000.654321, 400240.123456, 3799820.654321, NS, NL
    ),
}

with tempfile.TemporaryDirectory() as d:
    print("(a) a new file with a map")
    for i, (name, m) in enumerate(maps.items()):
        fname = os.path.join(d, f"a{i}.img")
        write(fname, m)
        print(f"  {name}:")
        show(fname, corners(m))

    print("(b) a map set on a file that has one (UPDATE)")
    for i, (first, second) in enumerate(
        (("north up", "rotated"), ("rotated", "north up"), ("UTM zone 11", "north up"))
    ):
        fname = os.path.join(d, f"b{i}.img")
        write(fname, maps[first])
        f = geocal.VicarRasterImage(fname, 1, geocal.VicarFile.UPDATE)
        f.set_map_info(maps[second])
        same = corners(f.map_info) == corners(maps[second])
        f.close()
        print(f"  {first} -> {second} (the object that set it agrees: {same}):")
        show(fname, corners(maps[second]))

    print("(c) a double label")
    fname = os.path.join(d, "c.img")
    f = geocal.VicarRasterImage(fname, "BYTE", NL, NS)
    for v in (0.1234567890123456, 1.0 / 3600, 4123456.789012345, 1e-300, 1.5e300):
        f["VAL"] = v
        f["MYPROP", "VAL"] = v
        print(
            f"  set {v!r}: read {f['VAL'][0]!r} (the same: {f['VAL'][0] == v}),"
            f" in a property {f['MYPROP', 'VAL'][0]!r}"
        )
    f.write(0, 0, np.zeros((NL, NS), dtype=np.int32))
    f.close()
    f = geocal.VicarRasterImage(fname)
    print(f"  after reopening: {f['VAL'][0]!r} (last value set {1.5e300!r})")

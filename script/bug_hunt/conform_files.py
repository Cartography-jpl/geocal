"""Conformance checks of step F4 that write files: every element type and
driver written and read back, and the same data read with other tile sizes.

Usage: py.sh python conform_files.py [OUT.json]

Run in a scratch directory (py.sh does); it writes its files there and
never into unit_test_data. Prints the failed checks; the whole result goes
to OUT.json ($BH_WORK/conform_files.json by default), in the form
conform_report.py reads when it is put in a directory of its own.

1. For each GDAL driver and element type, and for VICAR's types: an image
   made with small tiles, written in blocks that don't line up with the
   tiles and pixel by pixel, closed, opened again and read: the values are
   what was written, at the type's smallest and largest values too.
2. A multiband file the same way.
3. One file opened with different numbers and sizes of tiles: every read,
   interpolation and DEM height is the same.
"""

import json
import os
import sys

import numpy as np

R = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, R)
import factory
import geocal as g
from conform_one import Result

BaseExc = Exception
NL, NS = 37, 53
G = g.GdalRasterImage
# name, numpy type, GDAL code, VICAR type
TYPES = [
    ("Byte", np.uint8, G.Byte, "BYTE"),
    ("UInt16", np.uint16, G.UInt16, None),
    ("Int16", np.int16, G.Int16, "HALF"),
    ("UInt32", np.uint32, G.UInt32, None),
    ("Int32", np.int32, G.Int32, "FULL"),
    ("Float32", np.float32, G.Float32, "REAL"),
    ("Float64", np.float64, G.Float64, "DOUB"),
]
DRIVERS = [
    ("GTiff", "tif", ""),
    ("GTiff", "tiled.tif", "TILED=YES BLOCKXSIZE=16 BLOCKYSIZE=16"),
    ("ENVI", "img", ""),
    ("HFA", "hfa", ""),
    ("NITF", "ntf", ""),
    ("VICAR", "vic", ""),
]


def data_for(np_type, seed):
    """Values over the whole range of the type, the two ends included."""
    rng = np.random.default_rng(seed)
    if np.issubdtype(np_type, np.integer):
        info = np.iinfo(np_type)
        d = rng.integers(
            info.min, info.max, size=(NL, NS), endpoint=True, dtype=np.int64
        )
        d[0, 0], d[0, 1], d[NL - 1, NS - 1], d[5, 7] = (
            info.min,
            info.max,
            info.max,
            info.min,
        )
        return d.astype(np.float64)
    d = (rng.standard_normal((NL, NS)) * 1e3).astype(np_type)
    d[0, 0], d[0, 1], d[5, 7], d[NL - 1, NS - 1] = -1.5, 0.25, 1e30, -1e-30
    return d.astype(np.float64)


def write_blocks(im, d, width=17):
    """Write in 11 x 17 blocks (the tiles are 8 x 8). VicarRasterImage takes
    whole lines only (it says so), so it gets width=NS."""
    for l0 in range(0, NL, 11):
        for s0 in range(0, NS, width):
            im.write(l0, s0, d[l0 : l0 + 11, s0 : s0 + width])


def check_read(r, name, im, d, np_type, tag):
    got = np.array(im.read_double(0, 0, NL, NS), dtype=np.float64)
    r.ok(
        f"{name}: read_double is what was written",
        np.array_equal(got, d),
        f"{tag}: {int((got != d).sum())} of {d.size} differ, e.g. wrote {d[got != d][:3].tolist()} read {got[got != d][:3].tolist()}"
        if not np.array_equal(got, d)
        else "",
    )
    # Pieces that cross the tile edges.
    part = np.array(im.read_double(5, 6, 20, 30), dtype=np.float64)
    r.ok(
        f"{name}: a window across tiles is what was written",
        np.array_equal(part, d[5:25, 6:36]),
        tag,
    )
    # The integer read, where the value fits an int.
    fits = (d >= -(2**31)) & (d < 2**31) & (d == np.round(d))
    gi = np.array(im.read(0, 0, NL, NS))
    r.ok(
        f"{name}: read is the value where it fits an int",
        np.array_equal(gi[fits], d[fits].astype(gi.dtype)),
        tag,
    )
    if np.issubdtype(np_type, np.integer) and not fits.all():
        # Finding 51: read() is an int, so a UInt32 above 2^31 wraps.
        r.ok(
            f"{name}: read of a value that doesn't fit an int raises or is right",
            False,
            f"{tag}: wrote {d[~fits][:2].tolist()}, read() gives {gi[~fits][:2].tolist()}",
        )


def gdal_types(r):
    for drv, ext, opt in DRIVERS:
        for tname, np_type, code, _ in TYPES:
            name = f"{drv}{' tiled' if 'TILED' in opt else ''}"
            tag = f"{drv} {tname} {opt}".strip()
            f = f"wr_{tname}.{ext}"
            d = data_for(np_type, 1)
            try:
                im = G(f, drv, NL, NS, 1, code, opt, 2, 8, 8)
            except BaseExc as e:
                r.raised(f"{name}: create", e, tag)
                continue
            try:
                write_blocks(im, d)
                # One pixel at a time, as an int where it fits and as a float.
                for ln, smp in ((3, 4), (NL - 1, 0), (20, NS - 1)):
                    v = d[ln, smp]
                    im.write(
                        ln,
                        smp,
                        int(v) if v == round(v) and abs(v) < 2**31 else float(v),
                    )
                check_read(r, name + " before close", im, d, np_type, tag)
                im.close()
            except BaseExc as e:
                r.raised(f"{name}: write", e, tag)
                continue
            try:
                check_read(r, name, G(f), d, np_type, tag)
                check_read(
                    r, name + " one tile", G(f, 1, 1, False, NL, NS), d, np_type, tag
                )
                check_read(
                    r, name + " 3 x 5 tiles", G(f, 1, 2, False, 3, 5), d, np_type, tag
                )
            except BaseExc as e:
                r.raised(f"{name}: read back", e, tag)


def vicar_types(r):
    for tname, np_type, _, vtype in TYPES:
        if vtype is None:
            continue
        tag = f"VicarRasterImage {vtype}"
        f = f"wr_{vtype}.vicar"
        d = data_for(np_type, 2)
        try:
            im = g.VicarRasterImage(f, vtype, NL, NS, 1, "BSQ", 8)
            write_blocks(im, d, NS)
            im.close()
        except BaseExc as e:
            r.raised("VicarRasterImage: write", e, tag)
            continue
        try:
            check_read(r, "VicarRasterImage", g.VicarRasterImage(f), d, np_type, tag)
            check_read(r, "VicarRasterImage read by GDAL", G(f), d, np_type, tag)
            check_read(
                r, "VicarLiteRasterImage", g.VicarLiteRasterImage(f), d, np_type, tag
            )
        except BaseExc as e:
            r.raised("VicarRasterImage: read back", e, tag)


def multi_band(r):
    for drv, ext, opt in DRIVERS[:3]:
        for tname, np_type, code, _ in (TYPES[1], TYPES[4], TYPES[5]):
            tag = f"{drv} {tname} 3 bands {opt}".strip()
            f = f"mb_{tname}.{ext}"
            ds = [data_for(np_type, 10 + b) for b in range(3)]
            try:
                mb = g.GdalMultiBand(f, drv, NL, NS, 3, code, opt, 2, 8, 8)
                for b in range(3):
                    write_blocks(mb.raster_image(b), ds[b])
                for b in range(3):
                    mb.raster_image(b).close()
                del mb
            except BaseExc as e:
                r.raised("multiband: write", e, tag)
                continue
            try:
                got = np.array(
                    g.GdalMultiBand(f).read_double(0, 0, NL, NS), dtype=np.float64
                )
                r.ok(
                    "multiband: read_double is what was written",
                    np.array_equal(got, np.array(ds)),
                    tag,
                )
                for b in range(3):
                    r.ok(
                        "multiband: each band by itself",
                        np.array_equal(
                            np.array(
                                G(f, b + 1).read_double(0, 0, NL, NS), dtype=np.float64
                            ),
                            ds[b],
                        ),
                        f"{tag} band {b + 1}",
                    )
                allb = g.GdalRasterImage.read_all_bands(f)
                r.ok(
                    "multiband: read_all_bands",
                    len(allb) == 3
                    and all(
                        np.array_equal(
                            np.array(
                                allb[b].read_double(0, 0, NL, NS), dtype=np.float64
                            ),
                            ds[b],
                        )
                        for b in range(3)
                    ),
                    tag,
                )
            except BaseExc as e:
                r.raised("multiband: read back", e, tag)


def tiles(r):
    """One file read with different tiles: nothing may depend on them."""
    for fn in ("dem_foot.tif", "cib_sample.img"):
        f = factory.U + fn
        try:
            ref = G(f, 1, 1, False, 100000, 100000)
            nl, ns = ref.number_line, ref.number_sample
            whole = np.array(ref.read_double(0, 0, nl, ns), dtype=np.float64)
        except BaseExc as e:
            r.raised("tiles: reference read", e, fn)
            continue
        rng = np.random.default_rng(3)
        pts = np.column_stack(
            [rng.uniform(0, nl - 1.001, 400), rng.uniform(0, ns - 1.001, 400)]
        )
        # Points on and beside the edges of 7 x 13 tiles too.
        edge = [
            (ln + dl, smp + ds)
            for ln in range(7, nl - 1, 7)
            for smp in range(13, ns - 1, 26)
            for dl in (-0.5, 0.0, 0.25)
            for ds in (-0.25, 0.0)
        ][:400]
        pts = np.vstack([pts, np.array(edge)])
        want = np.array([ref.interpolate(float(a), float(b)) for a, b in pts])
        for ntile, tl, ts in (
            (1, 7, 13),
            (2, 7, 13),
            (4, 1, ns),
            (3, nl, 1),
            (4, 16, 16),
            (1, 1, 1),
        ):
            tag = f"{fn}: {ntile} tiles of {tl} x {ts}"
            try:
                im = G(f, 1, ntile, False, tl, ts)
                got = np.array(im.read_double(0, 0, nl, ns), dtype=np.float64)
                r.ok(
                    "tiles: the whole image is the same",
                    np.array_equal(got, whole),
                    tag,
                )
                # Reads in an order that makes the tiles swap.
                bad = 0
                for a, b in rng.integers(0, [nl - 9, ns - 11], size=(60, 2)):
                    bad += not np.array_equal(
                        np.array(
                            im.read_double(int(a), int(b), 9, 11), dtype=np.float64
                        ),
                        whole[a : a + 9, b : b + 11],
                    )
                r.ok(
                    "tiles: windows read in a random order are the same",
                    bad == 0,
                    f"{tag}: {bad} of 60 differ",
                )
                gi = np.array([im.interpolate(float(a), float(b)) for a, b in pts])
                r.num(
                    "tiles: interpolate is the same, relative",
                    float(np.abs(gi - want).max() / max(1.0, np.abs(want).max())),
                    1e-13,
                    tag,
                )
            except BaseExc as e:
                r.raised("tiles: read", e, tag)
    # A DEM: the height at the same points with different numbers of tiles.
    f = factory.U + "dem_foot.tif"
    try:
        ref = g.GdalDem(f, g.SimpleDatum(0.0), 1, False, 100)
        mi = ref.map_info
        rng = np.random.default_rng(4)
        gps = [
            mi.ground_coordinate(float(x), float(y))
            for x, y in zip(
                rng.uniform(0, mi.number_x_pixel - 1.001, 500),
                rng.uniform(0, mi.number_y_pixel - 1.001, 500),
                strict=True,
            )
        ]
        want = np.array([ref.height_reference_surface(p) for p in gps])
        for ntile in (1, 2, 4, 16):
            d = g.GdalDem(f, g.SimpleDatum(0.0), 1, False, ntile)
            got = np.array([d.height_reference_surface(p) for p in gps])
            # Not bit for bit: 9e-9 m between tile settings (the order of
            # the arithmetic differs at a tile edge; noted, not chased).
            r.num(
                "tiles: DEM height is the same whatever the number of tiles, m",
                float(np.abs(got - want).max()),
                1e-6,
                f"{ntile} tiles",
            )
    except BaseExc as e:
        r.raised("tiles: DEM", e)


def main():
    out = (
        sys.argv[1]
        if len(sys.argv) > 1
        else os.path.join(factory.WORK, "conform_files.json")
    )
    r = Result()
    for f in (gdal_types, vicar_types, multi_band, tiles):
        try:
            f(r)
        except BaseExc as e:
            r.raised(f"{f.__name__} stopped", e)
    with open(out, "w") as fh:
        json.dump(
            {
                "class": "files",
                "interfaces": ["files"],
                "objects": {"written files": r.c},
            },
            fh,
            indent=0,
        )
    n = fail = 0
    for name, c in sorted(r.c.items()):
        n += c["n"]
        fail += c["fail"]
        if c["fail"] or name.endswith("(raised)"):
            print(
                f"{name}: {c['n']} raised"
                if name.endswith("(raised)")
                else f"{name}: {c['fail']} of {c['n']} failed"
            )
            for e in c["ex"]:
                print("      ", e)
    print(f"{n} checks, {fail} failed")


if __name__ == "__main__":
    main()

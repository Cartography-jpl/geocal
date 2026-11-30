"""F137: tiles whose size doesn't divide the image, and tiles after a write.

Run: py.sh python candidates/f137_tiles_partial_edge.py

A 37 x 53 GeoTIFF read through a GdalRasterImage with 2 tiles of 8 x 10 (the
last tile in each direction is partial: 5 lines, 3 samples), read only (the
shared tiles of SharedTileCache) and for update (TiledFile's own tiles),
against the numpy array written: every pixel one at a time, in an order that
makes the tiles swap, block reads that cross tiles, bilinear interpolation
at the last pixel; then pixel writes, block writes and reads mixed. The same
for the classes that calculate by tile (CalcRaster) over it: RasterAveraged
3 x 4, MagnifyReplicate 3, SmoothImage 1, each against numpy. Last, a
RasterAveraged read, then a write to the image under it, then the same read
again: it holds calculated tiles and nothing tells it the image changed.
"""

import geocal
import numpy as np

NL, NS = 37, 53
r = np.random.default_rng(5)
a = r.integers(0, 30000, (NL, NS)).astype(np.int32)
f = geocal.GdalRasterImage("f137.tif", "GTiff", NL, NS, 1, geocal.GdalRasterImage.Int16)
f.write(0, 0, a)
f.close()
nbad = 0


def chk(label, ok):
    global nbad
    nbad += not ok
    print(f"{label:70s} {'ok' if ok else 'WRONG'}")


for update in (False, True):
    g = geocal.GdalRasterImage("f137.tif", 1, 2, update, 8, 10)
    tag = "update" if update else "read only"
    idx = [(i, j) for i in range(NL) for j in range(NS)]
    r.shuffle(idx)
    chk(
        f"{tag}: each pixel, random order", all(g.read(i, j) == a[i, j] for i, j in idx)
    )
    ok = True
    for _ in range(300):
        i, j = r.integers(0, NL), r.integers(0, NS)
        n, m = r.integers(1, NL - i + 1), r.integers(1, NS - j + 1)
        ok &= np.array_equal(
            g.read(int(i), int(j), int(n), int(m)), a[i : i + n, j : j + m]
        )
        ok &= np.array_equal(
            g.read_double(int(i), int(j), int(n), int(m)), a[i : i + n, j : j + m]
        )
    chk(f"{tag}: 300 block reads (read and read_double)", ok)
    v = g.interpolate(NL - 1.25, NS - 1.5)
    t = 0.25 * 0.5 * (a[NL - 2, NS - 2] + a[NL - 2, NS - 1]) + 0.75 * 0.5 * (
        a[NL - 1, NS - 2] + a[NL - 1, NS - 1]
    )
    chk(
        f"{tag}: interpolate in the last partial tile ({v:.2f}, numpy {t:.2f})",
        abs(v - t) < 1e-6,
    )
    for cls, mk, ref in (
        (
            "RasterAveraged 3 x 4",
            lambda g=g: geocal.RasterAveraged(g, 3, 4),
            a[:36, :52].reshape(12, 3, 13, 4).mean((1, 3)),
        ),
        (
            "MagnifyReplicate 3",
            lambda g=g: geocal.MagnifyReplicate(g, 3),
            np.kron(a, np.ones((3, 3))),
        ),
        (
            "SmoothImage 1",
            lambda g=g: geocal.SmoothImage(g, 1),
            sum(
                a[1 + di : NL - 1 + di, 1 + dj : NS - 1 + dj]
                for di in (-1, 0, 1)
                for dj in (-1, 0, 1)
            )
            / 9.0,
        ),
    ):
        c = mk()
        idx = [(i, j) for i in range(c.number_line) for j in range(c.number_sample)]
        r.shuffle(idx)
        ok = all(
            abs(c.read_double(i, j, 1, 1)[0, 0] - ref[i, j]) < 1e-6
            for i, j in idx[:600]
        )
        ok &= np.allclose(c.read_double(0, 0, c.number_line, c.number_sample), ref)
        chk(
            f"{tag}: {cls} ({c.number_line} x {c.number_sample}, tiles "
            f"{c.number_tile_line} x {c.number_tile_sample})",
            ok and ref.shape == (c.number_line, c.number_sample),
        )

g = geocal.GdalRasterImage("f137.tif", 1, 2, True, 8, 10)
b = a.copy()
ok = True
for k in range(400):
    i, j = int(r.integers(0, NL)), int(r.integers(0, NS))
    if k % 3 == 0:
        v = int(r.integers(0, 30000))
        g.write(i, j, v)
        b[i, j] = v
    elif k % 3 == 1:
        n, m = int(r.integers(1, NL - i + 1)), int(r.integers(1, NS - j + 1))
        blk = r.integers(0, 30000, (n, m)).astype(np.int32)
        g.write(i, j, blk)
        b[i : i + n, j : j + m] = blk
    else:
        n, m = int(r.integers(1, NL - i + 1)), int(r.integers(1, NS - j + 1))
        ok &= np.array_equal(g.read(i, j, n, m), b[i : i + n, j : j + m])
    ok &= g.read(i, j) == b[i, j]
chk("update: 400 pixel writes, block writes and reads mixed", ok)
g.close()
chk(
    "update: the file after close",
    np.array_equal(geocal.GdalRasterImage("f137.tif").read_all(), b),
)

m = geocal.MemoryRasterImage(8, 8)
m.write(0, 0, np.full((8, 8), 100, np.int32))
av = geocal.RasterAveraged(m, 2, 2)
before = av.read_double(0, 0, 1, 1)[0, 0], av.read(0, 0)
m.write(0, 0, np.full((8, 8), 500, np.int32))
after = av.read_double(0, 0, 1, 1)[0, 0], av.read(0, 0)
fresh = geocal.RasterAveraged(m, 2, 2).read(0, 0)
print(
    f"\nRasterAveraged over an image that is then written (100 -> 500): before {before},"
    f" after: read_double of the area {after[0]}, read of the pixel {after[1]},"
    f" a new RasterAveraged {fresh}"
)
print("  the pixel read is stale" if after[1] != fresh else "  not stale")
print(f"\n{nbad} WRONG")

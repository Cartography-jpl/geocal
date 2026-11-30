"""F131: is the MapInfo of the magnified, averaged and subsampled images where
the data is?

Run: py.sh python candidates/f131_magnify_average_map.py

Each class makes a new image from a raw one and gives it a MapInfo. Where a
pixel of the new image is in the raw image is fixed by the data (independent
of the map): MagnifyReplicate copies raw pixel k // m to pixel k, so pixel k
is at raw (k + 0.5) / m - 0.5 (MagnifyBilinear documents the same);
RasterAveraged averages raw pixels k n .. k n + n - 1, centre
(k + 0.5) n - 0.5; RasterSubSample takes raw pixel k n. The raw image here is
11 x 13. "map" is the raw position of the
new pixel's centre by the new MapInfo; it should equal "data". The raw
position is taken with a copy of the raw MapInfo made before the class is
built, and the raw image's own MapInfo is printed afterwards: it should not
have changed (magnify_bilinear.cc:23 and magnify_replicate.cc:33 take
map_info().transform(), a blitz array that shares the MapInfo's storage, and
divide it in place).
"""

import geocal
import numpy as np

NL, NS = 11, 13
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.013, 19.989, NS, NL)
ln, sm = np.meshgrid(np.arange(NL), np.arange(NS), indexing="ij")
T0 = mi.transform.copy()


def check(label, make, expect):
    raw = geocal.MemoryRasterImage(mi)
    raw.write(0, 0, (ln * 100 + sm).astype(np.int32))
    img = make(raw)
    worst = 0.0
    for k in range(img.number_line):
        for j in range(img.number_sample):
            x, y = mi.coordinate(img.map_info.ground_coordinate(j, k))
            ic = geocal.ImageCoordinate(y, x)
            el, es = expect(k, j)
            if "Replicate" in label:
                # el, es is the raw pixel copied; the centre is at
                m = img.number_line // NL
                cl, cs = (k + 0.5) / m - 0.5, (j + 0.5) / m - 0.5
            else:
                cl, cs = el, es
            worst = max(worst, abs(ic.line - cl), abs(ic.sample - cs))
    x, y = mi.coordinate(img.map_info.ground_coordinate(0, 0))
    ic = geocal.ImageCoordinate(y, x)
    el, es = expect(0, 0)
    if "Replicate" in label:
        el = es = 0.5 / (img.number_line // NL) - 0.5
    size = f"{img.number_line} x {img.number_sample}"
    msize = f"{img.map_info.number_y_pixel} x {img.map_info.number_x_pixel}"
    print(
        f"{label:28s} size {size:8s} map size {msize:8s} pixel (0, 0): map "
        f"({ic.line:6.3f}, {ic.sample:6.3f}) data ({el:6.3f}, {es:6.3f})   largest "
        f"|map - data| {worst:.3f} raw pixel"
        + ("   WRONG" if worst > 1e-6 or size != msize else "")
    )
    t1 = raw.map_info.transform
    if not np.array_equal(t1, T0):
        print(f"    WRONG: the raw image's MapInfo changed: {T0} -> {t1}")


for m in (2, 3, 4):
    check(
        f"MagnifyReplicate x{m}",
        lambda raw, m=m: geocal.MagnifyReplicate(raw, m),
        lambda k, j, m=m: ((k // m), (j // m)),
    )
for m in (2, 3):
    check(
        f"MagnifyBilinear x{m}",
        lambda raw, m=m: geocal.MagnifyBilinear(raw, m),
        lambda k, j, m=m: ((k + 0.5) / m - 0.5, (j + 0.5) / m - 0.5),
    )
check(
    "RasterAveraged 2 x 3",
    lambda raw: geocal.RasterAveraged(raw, 2, 3),
    lambda k, j: ((k + 0.5) * 2 - 0.5, (j + 0.5) * 3 - 0.5),
)
check(
    "RasterSubSample 2 x 3",
    lambda raw: geocal.RasterSubSample(raw, 2, 3),
    lambda k, j: (k * 2, j * 3),
)
check(
    "SmoothImage nhs 2",
    lambda raw: geocal.SmoothImage(raw, 2),
    lambda k, j: (k + 2, j + 2),
)
check(
    "SubRasterImage (3, 4)",
    lambda raw: geocal.SubRasterImage(raw, 3, 4, 5, 6),
    lambda k, j: (k + 3, j + 4),
)

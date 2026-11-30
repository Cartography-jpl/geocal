"""F143 (candidate K14): GdalRasterImage.read_all_bands sizes its buffer with
an int product.

Run: py.sh python candidates/f143_read_all_bands_int_product.py

do_read_all (gdal_raster_image.cc:668) allocates
`static_cast<std::size_t>(d.number_line() * d.number_sample() * n)` elements:
the product is int, so it overflows from 2^31 values. The files here are
sparse GeoTIFFs (SPARSE_OK, no block written: under 1 MB on disk,
every pixel 0):
- 46341 x 46341 x 1 Byte: the product is 2,147,488,281, negative as int, and
  becomes a huge size_t, so the vector constructor throws (a length_error,
  "cannot create std::vector larger than max_size()"), not a message about
  the size.
- 65537 x 65536 x 1 Byte: the product is 2^32 + 65536, 65536 as int, so the
  buffer is 64 kB and GDAL's RasterIO writes 4 GB into it.
Each read runs in a subprocess (a crash is expected). The right result is
either the images (4 GB of memory) or an error that says the file is too big;
not an overflow. A 2 x 2 file is read first, to show the call itself works.
"""

import subprocess
import sys

from osgeo import gdal

gdal.UseExceptions()
for name, nl, ns in (
    ("f143_small.tif", 2, 2),
    ("f143_neg.tif", 46341, 46341),
    ("f143_wrap.tif", 65537, 65536),
):
    ds = gdal.GetDriverByName("GTiff").Create(
        name, ns, nl, 1, gdal.GDT_Byte, ["SPARSE_OK=TRUE", "TILED=YES"]
    )
    ds = None
    code = (
        "import geocal\n"
        f"r = geocal.GdalRasterImage.read_all_bands({name!r})\n"
        "print('  returned', len(r), 'band(s) of', r[0].number_line, 'x',"
        " r[0].number_sample, '; pixel (1, 1) =', r[0].read(1, 1))\n"
    )
    p = subprocess.run(
        [sys.executable, "-c", code],
        check=False,
        capture_output=True,
        text=True,
        timeout=250,
    )
    err = [x for x in p.stderr.splitlines() if "RDRND" not in x]
    print(
        f"{nl} x {ns} x 1 = {nl * ns} values (int: {(nl * ns + 2**31) % 2**32 - 2**31}):"
        f" exit status {p.returncode}"
    )
    if p.stdout.strip():
        print(p.stdout.rstrip())
    if err:
        print("  stderr:", err[-1][:150])

"""Candidate F168: VicarLiteFile opens files whose data it can't read, so
the fallbacks to the VICAR library that vicar_open and DatumGeoid96 have
are never taken.

Run: py.sh python candidates/f168_vicar_lite_no_fallback.py

vicar_open (vicar_raster_image.cc:96) tries VicarLiteRasterImage and falls
back to VicarRasterImage only if the constructor throws (or the file is
compressed). DatumGeoid96::open (datum_geoid96.cc:66) falls back only if
the constructor throws; its comment (and the header's, "lite_ unless the
file is compressed") says a compressed file goes to the VICAR library.

(a) A big endian REAL or DOUB file (INTFMT='HIGH', REALFMT='IEEE', what a
SUN or any big endian host writes). VicarLiteFile::initialize accepts it,
and every read of a REAL or DOUB pixel with swap_needed_ throws
"Unrecognized type" (vicar_lite_file.h:583, :627, :684, :761). The VICAR
library reads it. vicar_open gives the lite image, so the file can't be read
through vicar_open (nor VicarCartLabMultifile, which opens its tiles with
it). Right answer: the pixel values.

(b) A compressed geoid file (BASIC compression, written by geocal).
VicarLiteFile's constructor doesn't throw for a compressed file (it sets
is_compressed_), so DatumGeoid96 keeps the lite image and every
undulation throws "Can't use VicarLiteFile to read a compressed file".
Right answer: the undulation, as from the same grid uncompressed.
"""

import os
import re
import tempfile

import geocal
import numpy as np


def call(f, *a):
    try:
        return f(*a)
    except Exception as e:  # noqa: BLE001 (any error is printed)
        return "raises: " + str(e).split("\n")[0][:80]


def big_endian_copy(src, dst):
    """Copy a little endian REAL or DOUB VICAR file to a big endian one."""
    with open(src, "rb") as fh:
        raw = fh.read()
    lblsize = int(re.match(rb"LBLSIZE=(\d+)", raw).group(1))
    lbl = raw[:lblsize].decode("latin-1")
    fmt = re.search(r"FORMAT='(\w+)'", lbl).group(1)
    nlb = int(re.search(r" NLB=(\d+)", lbl).group(1))
    recsize = int(re.search(r"RECSIZE=(\d+)", lbl).group(1))
    off = lblsize + nlb * recsize
    lbl = lbl.replace("INTFMT='LOW' ", "INTFMT='HIGH'")
    lbl = lbl.replace("REALFMT='RIEEE'", "REALFMT='IEEE' ")
    lbl = lbl.replace("HOST='X86-LINUX'", "HOST='SUN-SOLR' ")
    assert len(lbl) == lblsize and "INTFMT='HIGH'" in lbl
    dt = {"REAL": "<f4", "DOUB": "<f8"}[fmt]
    data = np.frombuffer(raw[off:], dtype=dt)
    with open(dst, "wb") as f:
        f.write(lbl.encode("latin-1"))
        f.write(raw[lblsize:off])
        f.write(data.astype(dt.replace("<", ">")).tobytes())


with tempfile.TemporaryDirectory() as d:
    print("(a) a big endian file; pixel (1, 2) holds 12.25")
    for typ in ("REAL", "DOUB"):
        little = os.path.join(d, f"little_{typ}.img")
        big = os.path.join(d, f"big_{typ}.img")
        f = geocal.VicarRasterImage(little, typ, 3, 4)
        a = np.array([[10 * i + j + 0.25 for j in range(4)] for i in range(3)])
        f.write(0, 0, a)
        f.close()
        big_endian_copy(little, big)
        for name, mk in (
            ("VicarRasterImage", lambda big=big: geocal.VicarRasterImage(big)),
            ("vicar_open", lambda big=big: geocal.vicar_open(big)),
        ):
            img = mk()
            print(
                f"  {typ} {name:16s} ({type(img).__name__}): "
                f"read_double(1, 2, 1, 1) = {call(img.read_double, 1, 2, 1, 1)}"
            )

    print("(b) the geoid grid, compressed")
    ref = geocal.DatumGeoid96()
    src = geocal.VicarLiteRasterImage(ref.file_name)
    comp = os.path.join(d, "geoid_basic.hlf")
    f = geocal.VicarRasterImage(
        comp, src.map_info, "HALF", 1, "BSQ", 100, geocal.VicarFile.BASIC
    )
    for ln in range(0, src.number_line, 100):
        n = min(100, src.number_line - ln)
        f.write(ln, 0, src.read(ln, 0, n, src.number_sample))
    f.close()
    print(f"  compressed file: {geocal.VicarFile(comp)['COMPRESS']}")
    dc = call(geocal.DatumGeoid96, comp)
    g = geocal.Geodetic(34.2, -118.0)
    print(f"  DatumGeoid96(uncompressed).undulation: {ref.undulation(g):.4f} m")
    if isinstance(dc, str):
        print(f"  DatumGeoid96(compressed): {dc}")
    else:
        print(
            f"  DatumGeoid96(compressed).undulation: {call(dc.undulation, g)}"
            " (right: the same)"
        )

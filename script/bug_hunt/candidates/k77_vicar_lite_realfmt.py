"""Candidate K77: VicarLiteFile takes the byte order of real data from
INTFMT, not REALFMT.

Run: py.sh python candidates/k77_vicar_lite_realfmt.py

VicarLiteFile::initialize (vicar_lite_file.cc:244) sets swap_needed_ from
INTFMT alone ("LOW" or "HIGH") and uses it for every type, REAL and DOUB
too. VICAR records the real format separately: REALFMT is RIEEE (little
endian), IEEE (big endian) or VAX. A file whose INTFMT and REALFMT differ
(INTFMT='LOW' REALFMT='IEEE') is read without the swap its real data
needs; the full VicarFile (VICAR RTL) converts by REALFMT.

Shown: a REAL file written with VicarFile (RIEEE, LOW on this machine);
then a copy with REALFMT changed to IEEE and the data bytes swapped to
big endian, so that it holds the same values in the format its label
says. Read through VicarRasterImage (RTL) and VicarLiteRasterImage.
Right answer: 1.5, -2.25, 3.0 from both readers.
"""

import os
import tempfile

import geocal
import numpy as np

vals = np.array([[1.5, -2.25, 3.0]])


def lbl_replace(raw: bytes, old: bytes, new: bytes) -> bytes:
    assert len(old) == len(new) and old in raw, old
    return raw.replace(old, new, 1)


with tempfile.TemporaryDirectory() as d:
    fn = os.path.join(d, "le.img")
    vf = geocal.VicarRasterImage(fn, "REAL", 1, 3)
    vf.write(0, 0, vals)
    vf.close()
    with open(fn, "rb") as fh:
        raw = fh.read()
    lblsize = int(raw[8 : raw.index(b" ", 8)])
    lbl = raw[:lblsize]
    print(
        "label of the written file:",
        [t for t in lbl.decode().split() if t.startswith(("INTFMT", "REALFMT"))],
    )
    data = raw[lblsize:]
    nb = 4 * 3
    swapped = np.frombuffer(data[:nb], dtype="<f4").astype(">f4").tobytes() + data[nb:]
    name = "INTFMT=LOW REALFMT=IEEE"
    l2 = lbl_replace(lbl, b"REALFMT='RIEEE'", b"REALFMT='IEEE' ")
    fn2 = os.path.join(d, "be.img")
    with open(fn2, "wb") as fh:
        fh.write(l2 + swapped)
    rtl = geocal.VicarRasterImage(fn2)
    lite = geocal.VicarLiteRasterImage(fn2)
    print(
        f"{name}: VicarRasterImage {rtl.read_double(0, 0, 1, 3)[0].tolist()}, "
        f"VicarLiteRasterImage {lite.read_double(0, 0, 1, 3)[0].tolist()}"
    )
print("Right answer: [1.5, -2.25, 3.0] from both")

"""Candidate F227: VicarImageGroundConnection reads the wrong files for a
band range whose first number has more than one digit ("img10:12.vic").

Run: py.sh python candidates/f227_vicar_igc_band_range_regex.py

image_ground_connection.py:112 (and is_vicar_file, :139) match
r"(.*)(\\d+):(\\d+)(.*)". The first group is greedy, so it takes all the
digits of the first number but the last: "img10:12.vic" gives base "img1",
range 0 to 12, and the files img10.vic, img11.vic, ..., img19.vic,
img110.vic, img111.vic, img112.vic. The comment at :108 says "base1:3.img"
names base1.img to base3.img. With only img10 to img12 there the
constructor fails on img13.vic; if the other files exist it silently makes
a 13 band image from the wrong files.

Right answer: 3 bands, img10.vic, img11.vic, img12.vic.
"""

import os
import re
import tempfile

import geocal
import numpy as np

name = "img10:12.vic"
m = re.match(r"(.*)(\d+):(\d+)(.*)", name)
assert m is not None
files = [
    f"{m.group(1)}{i:d}{m.group(4)}"
    for i in range(int(m.group(2)), int(m.group(3)) + 1)
]
print("files the code builds for", name, ":", files)

d = tempfile.mkdtemp()
for b in (10, 11, 12):
    f = geocal.VicarRasterImage(os.path.join(d, f"img{b}.vic"), "BYTE", 5, 6)
    f.write(0, 0, np.full((5, 6), b, dtype=np.int32))
    f.close()
for spec in ("img10:12.vic",):
    try:
        igc = geocal.VicarImageGroundConnection(
            os.path.join(d, spec), geocal.SimpleDem(), geocal.Rpc()
        )
        print(spec, "bands", igc.number_band)
    except RuntimeError as e:
        print(spec, "raises:", type(e).__name__, str(e).splitlines()[0][:150])

"""F101: an RsmGrid read from its TRE has a line and sample range of 0 to 0.

Run: py.sh python candidates/f101_rsm_grid_tre_line_range.py

RsmGrid::read_tre_string sets min_line, max_line, min_sample and max_sample
to 0 ("Values are set by tre, so just put in dummy values here",
rsm_grid.cc:825 to :829) and nothing sets them afterwards: the class has no
setter, and geocal_nitf_rsm.py (after_read_hook) only does
r.rsm_base = rsm_g. Rsm::image_coordinate (rsm.cc:462) calls a point outside
the range min_line - 0.2 to max_line + 0.2 of rsm_base "not in valid range",
and RsmImageGroundConnection.image_coordinate turns that into
ImageGroundConnectionFailed.

Here: a grid RSM fitted to an image ground connection, then the same RSM
put together from the TRE strings the way after_read_hook does (the RSMIDA
string for RsmId, the RSMGGA string for RsmGrid). Printed for points inside
the image: the image coordinate and the valid flag of both, and what an
RsmImageGroundConnection of each does. Expected: the same in both.
The RsmRationalPolynomial version is printed too (its range comes from the
line offset and scale in the TRE, so it survives).
"""

import geocal
import numpy as np
import pynitf

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    256,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, 128),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
img = geocal.MemoryRasterImage(257, 256)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), img)
H0, H1 = 0.0, 1000.0


def from_tre(rsm, cls):
    """As geocal_nitf_rsm.py after_read_hook does it."""
    r = geocal.Rsm(geocal.RsmId.read_tre_string(rsm.rsm_id.tre_string()))
    r.rsm_base = cls.read_tre_string(rsm.rsm_base.tre_string())
    return r


for name, base in (
    ("RsmGrid", geocal.RsmGrid(20, 20, 5)),
    ("RsmRationalPolynomial", geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3)),
):
    rsm = geocal.Rsm(base, geocal.GeodeticRadianConverter())
    rsm.fit(igc, H0, H1)
    rsm2 = from_tre(rsm, type(base))
    print(f"--- {name}")
    for nm, r in (("fitted", rsm), ("from TRE", rsm2)):
        b = r.rsm_base
        print(
            f"  {nm:9s} rsm_base line {b.min_line} to {b.max_line},"
            f" sample {b.min_sample} to {b.max_sample};"
            f" rsm_id line {r.rsm_id.min_line} to {r.rsm_id.max_line}"
        )
    for ln, smp in ((10.0, 20.0), (128.0, 128.0), (250.0, 250.0)):
        gp = igc.ground_coordinate_approx_height(geocal.ImageCoordinate(ln, smp), 500)
        for nm, r in (("fitted", rsm), ("from TRE", rsm2)):
            ic, valid = r.image_coordinate(gp)
            rigc = geocal.RsmImageGroundConnection(r, geocal.SimpleDem(500), img)
            try:
                ic2 = rigc.image_coordinate(gp)
                res = f"({ic2.line:.3f}, {ic2.sample:.3f})"
            except RuntimeError as e:
                res = "raises " + str(e).split("\n")[0][:60]
            print(
                f"  true ({ln}, {smp})  {nm:9s} Rsm.image_coordinate"
                f" ({ic.line:.3f}, {ic.sample:.3f}) in_valid_range {valid};"
                f" RsmImageGroundConnection.image_coordinate {res}"
            )

# The same through a real NITF file (pynitf and geocal_nitf_rsm.py), written
# and read back in the scratch directory.
rsm = geocal.Rsm(geocal.RsmGrid(20, 20, 5), geocal.GeodeticRadianConverter())
rsm.fit(igc, H0, H1)
f = pynitf.NitfFile()
im = pynitf.NitfImageWriteNumpy(257, 256, np.uint8)
im.subheader.idlvl = 1
im.subheader.iid1 = "Test data"
f.image_segment.append(pynitf.NitfImageSegment(im))
f.image_segment[0].rsm = rsm
f.write("f101.ntf")
rsm3 = pynitf.NitfFile("f101.ntf").image_segment[0].rsm
b = rsm3.rsm_base
print(
    f"--- RsmGrid through a NITF file: {type(b).__name__} line {b.min_line} to"
    f" {b.max_line}, sample {b.min_sample} to {b.max_sample}"
)
gp = igc.ground_coordinate_approx_height(geocal.ImageCoordinate(128.0, 128.0), 500)
ic, valid = rsm3.image_coordinate(gp)
print(f"  true (128, 128): ({ic.line:.3f}, {ic.sample:.3f}) in_valid_range {valid}")

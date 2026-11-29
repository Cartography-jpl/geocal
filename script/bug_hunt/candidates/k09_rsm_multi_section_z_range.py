"""Candidate K9: a z range set on an RsmGrid prototype and RsmMultiSection.

Run: py.sh python candidates/k09_rsm_multi_section_z_range.py

RsmMultiSection's constructor (and its clone) makes each section with
Rsm_prototype.clone() (rsm_multi_section.cc:90); RsmGrid::clone copies the
grid sizes and digit counts, not the z range of set_z_range
(rsm_grid.h:55). Printed: the z range (min_z, max_z) after a fit of a single
RsmGrid given set_z_range(-500, 500), and of the sections of an
RsmMultiSection made from that grid as its prototype, with the same fit.
(A grid with a z range can only be fitted with a LocalRcConverter, and with
that converter RsmMultiSection::fit_start gives every section one z range
of its own making, rsm_multi_section.cc:262.)
"""

import geocal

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
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(257, 256)
)
conv = geocal.LocalRcConverter(geocal.LocalRcParameter(igc))
H0, H1 = 0.0, 100.0


def fit(r):
    r.fit(igc, conv, H0, H1, 0, igc.number_line - 1, 0, igc.number_sample - 1)


g_plain = geocal.RsmGrid(5, 5, 3)
fit(g_plain)
print(
    f"single grid, no set_z_range, fitted for heights {H0}..{H1}: z {g_plain.min_z} to {g_plain.max_z}"
)
g = geocal.RsmGrid(5, 5, 3)
g.set_z_range(-500, 500)
fit(g)
print(
    f"single grid, set_z_range(-500, 500), same fit:          z {g.min_z} to {g.max_z}"
)

proto = geocal.RsmGrid(5, 5, 3)
proto.set_z_range(-500, 500)
ms = geocal.RsmMultiSection(igc.number_line, igc.number_sample, 2, 1, proto)
fit(ms)
for i in range(2):
    s = ms.section(i, 0)
    print(
        f"multi section from the prototype with set_z_range(-500, 500): section ({i}, 0)"
        f" z {s.min_z} to {s.max_z}"
    )
gc = igc.ground_coordinate(geocal.ImageCoordinate(100, 100))
x, y, z = conv.convert_to_coordinate(gc)
print(
    "image coordinate of the ground point of (100, 100): multi section",
    ms.image_coordinate(x, y, z),
    " single grid",
    g.image_coordinate(x, y, z),
)
print(
    "clone() of the fitted multi section, same point:",
    ms.clone().image_coordinate(x, y, z),
)

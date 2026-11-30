"""F111: RsmRationalPolynomial.fit over a section fits points outside it.

Run: py.sh python candidates/f111_rsm_rp_section_second_pass.py

RsmRationalPolynomial::fit (rsm_rational_polynomial.cc:333 to :408) takes
a line and sample range (RsmMultiSection passes each section's, plus a
border). The first pass samples that range; the second pass samples the
x, y, z box of those points and keeps every point the connection gives an
image coordinate for (:384 to :389), with no test that the point is in the
line and sample range. Rsm::generate_data, which says it uses "the same
algorithm used in RsmRationalPolynomial::fit", keeps a second pass point
only if it is in the range (rsm.cc:140). So the polynomial of a section is
fitted to points of the neighbouring sections and outside the image too.

Printed, for sections of a 300 x 256 pushbroom connection, heights 0 to
1000 m: the largest line and sample error (against the connection) at
points inside the section that are not the fit grid, for
(a) RsmRationalPolynomial.fit over the section's range (what
    RsmMultiSection.fit does), and
(b) the same polynomial fitted with fit_data to Rsm.generate_data over the
    same range (the same first and second pass, with the range test).
Expected: the two about the same.
"""

import geocal
import numpy as np

NL, NS = 300, 256
H0, H1 = 0.0, 1000.0
t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    NS,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, NS / 2),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * (NL - 1), 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(NL, NS)
)
conv = geocal.GeodeticRadianConverter()


def rp():
    return geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3)


def err(p, l0, l1, s0, s1):
    worst = 0.0
    for ln in np.linspace(l0 + 0.37, l1 - 0.41, 9):
        for smp in np.linspace(s0 + 0.29, s1 - 0.33, 9):
            for h in (H0 + 1, 503.3, H1 - 1):
                gp = igc.ground_coordinate_approx_height(
                    geocal.ImageCoordinate(ln, smp), h
                )
                x, y, z = conv.convert_to_coordinate(gp)
                ic = p.image_coordinate(x, y, z)
                worst = max(worst, abs(ic.line - ln), abs(ic.sample - smp))
    return worst


rsm = geocal.Rsm(rp(), conv)
for l0, l1, s0, s1 in ((0, 104, 0, 133), (95, 204, 123, 255), (195, 299, 0, 133)):
    a = rp()
    a.fit(igc, conv, H0, H1, l0, l1, s0, s1)
    data = rsm.generate_data(igc, H0, H1, 20, 20, 20, 20, l0, l1, s0, s1)
    b = rp()
    b.fit_data(data, l0, l1, s0, s1)
    print(
        f"section lines {l0} to {l1}, samples {s0} to {s1}: largest error"
        f" (a) fit {err(a, l0, l1, s0, s1):.4f} pixel,"
        f" (b) fit_data(generate_data) {err(b, l0, l1, s0, s1):.4f} pixel"
    )
a = rp()
a.fit(igc, conv, H0, H1, 0, NL - 1, 0, NS - 1)
print(
    f"whole image with one polynomial (fit): {err(a, 0, NL - 1, 0, NS - 1):.4f} pixel"
)

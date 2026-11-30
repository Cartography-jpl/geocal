"""F109: each kind of RSM against the image ground connection it was fitted to.

Run: py.sh python candidates/f109_rsm_fit_off_grid_check.py

An independent check of the fits (the kind of findings 68 and 72 in the
RPC): fit an RSM of each kind to a pushbroom image ground connection
(300 lines, 256 samples, heights 0 to 1000 m), then compare
Rsm.image_coordinate with the connection at points that are not the fit
grid: the four corners, the first and last line and sample, half a pixel
in from them, odd points inside, each at the bottom and top of the height
range, 1 m inside them and in the middle. Then the same for the RSM put
together again from its TRE strings.

Printed per RSM: the largest line and sample difference in pixels, where
it is (over all points, and over the points the Rsm calls valid), and how many of the points the Rsm calls not in its valid range
or returns NaN for (expected: none, every point is in the image and the
height range that was fitted).

For the grids the check is made twice: as Rsm.fit leaves the grid, and
after the grid's extrapolate_y/x/z_direction, which nothing in Rsm.fit,
RsmGrid.fit or their comments calls or asks for (the tests' parallel fit
helper calls them, geocal_nitf_rsm_test.py:1465). This connection has no
image coordinate for a ground point outside the image, so the grid nodes
outside it (fit pads the grid by two steps, rsm_grid.cc:387) have no
value, and a point in a grid cell at the image's edge gets the value of
the one node it has (rsm_grid.cc:95 to :165), up to a grid step off.

Last line: an RsmMultiSection can't be made of RsmRpPlusGrid sections
(RsmBase::row_section_number, rsm_base.h:80, isn't overridden there).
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

lines = [0, 0.5, 17.3, NL / 2 + 0.37, NL - 1.5, NL - 1]
samples = [0, 0.5, 23.7, NS / 2 + 0.41, NS - 1.5, NS - 1]
heights = [H0, H0 + 1, (H0 + H1) / 2 + 3.3, H1 - 1, H1]
points = [
    (
        ln,
        smp,
        h,
        igc.ground_coordinate_approx_height(geocal.ImageCoordinate(ln, smp), h),
    )
    for ln in lines
    for smp in samples
    for h in heights
]


def check(name, rsm):
    worst = (0.0, None)
    worst_valid = (0.0, None)
    n_invalid = n_nan = 0
    first_invalid = None
    for ln, smp, h, gp in points:
        ic, valid = rsm.image_coordinate(gp)
        if np.isnan(ic.line) or np.isnan(ic.sample):
            n_nan += 1
            first_invalid = first_invalid or (ln, smp, h)
            continue
        if not valid:
            n_invalid += 1
            first_invalid = first_invalid or (ln, smp, h)
        d = max(abs(ic.line - ln), abs(ic.sample - smp))
        if d > worst[0]:
            worst = (d, (ln, smp, h))
        if valid and d > worst_valid[0]:
            worst_valid = (d, (ln, smp, h))
    print(
        f"{name:44s} largest difference {worst[0]:.4f} pixel at {worst[1]}"
        f" (of the points called valid: {worst_valid[0]:.4f} at {worst_valid[1]});"
        f" not valid {n_invalid}, NaN {n_nan} of {len(points)}"
        + (f" (first at {first_invalid})" if first_invalid else "")
    )


def base_from_tre(b):
    if isinstance(b, geocal.RsmRpPlusGrid):
        return geocal.RsmRpPlusGrid(
            base_from_tre(b.rational_polynomial), base_from_tre(b.correction_grid)
        )
    if isinstance(b, geocal.RsmMultiSection):
        r = geocal.RsmMultiSection.read_tre_string(b.tre_string())
        for i in range(b.number_row_section):
            for j in range(b.number_col_section):
                r.section(i, j, base_from_tre(b.section(i, j)))
        return r
    return type(b).read_tre_string(b.tre_string())


def from_tre(rsm):
    r = geocal.Rsm(geocal.RsmId.read_tre_string(rsm.rsm_id.tre_string()))
    r.rsm_base = base_from_tre(rsm.rsm_base)
    return r


def rp():
    return geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3)


geod = geocal.GeodeticRadianConverter()
local = geocal.LocalRcConverter(geocal.LocalRcParameter(igc))
cases = [
    ("RsmRationalPolynomial, geodetic", rp(), geod),
    ("RsmRationalPolynomial, local", rp(), local),
    ("RsmGrid(30, 30, 5), geodetic", geocal.RsmGrid(30, 30, 5), geod),
    ("RsmGrid(30, 30, 5), local", geocal.RsmGrid(30, 30, 5), local),
    (
        "RsmRpPlusGrid, geodetic",
        geocal.RsmRpPlusGrid(rp(), geocal.RsmGrid(10, 10, 4)),
        geod,
    ),
    (
        "RsmMultiSection 3 x 2 of polynomial, geodetic",
        geocal.RsmMultiSection(NL, NS, 3, 2, rp()),
        geod,
    ),
    (
        "RsmMultiSection 3 x 2 of grid, geodetic",
        geocal.RsmMultiSection(NL, NS, 3, 2, geocal.RsmGrid(15, 15, 5)),
        geod,
    ),
    (
        "RsmMultiSection 3 x 2 of grid, local",
        geocal.RsmMultiSection(NL, NS, 3, 2, geocal.RsmGrid(15, 15, 5)),
        local,
    ),
]


def extrapolate(b):
    """The grid's own fill of the nodes it has no value for."""
    if isinstance(b, geocal.RsmGrid):
        b.extrapolate_y_direction()
        b.extrapolate_x_direction()
        b.extrapolate_z_direction()
    elif isinstance(b, geocal.RsmMultiSection):
        for i in range(b.number_row_section):
            for j in range(b.number_col_section):
                extrapolate(b.section(i, j))


for name, base, conv in cases:
    rsm = geocal.Rsm(base, conv)
    try:
        rsm.fit(igc, H0, H1)
    except RuntimeError as e:
        print(f"{name:44s} fit raises: {str(e).splitlines()[0][:80]}")
        continue
    check(name, rsm)
    if "of grid" in name or name.startswith("RsmGrid"):
        g = base if isinstance(base, geocal.RsmGrid) else base.section(0, 0)
        nnan = int(np.isnan(g.line_grid).sum())
        print(
            f"   ({nnan} of {g.line_grid.size} nodes of the (first) grid have no value)"
        )
        extrapolate(base)
        check("   after extrapolate_y/x/z_direction", rsm)
    try:
        check("   from its TRE strings", from_tre(rsm))
    except RuntimeError as e:
        print(f"   from its TRE strings: raises {str(e).splitlines()[0][:90]}")

try:
    geocal.RsmMultiSection(
        NL, NS, 2, 2, geocal.RsmRpPlusGrid(rp(), geocal.RsmGrid(10, 10, 4))
    )
    print("RsmMultiSection of RsmRpPlusGrid: made")
except RuntimeError as e:
    print(
        "RsmMultiSection of RsmRpPlusGrid: constructor raises",
        str(e).splitlines()[0][:80],
    )

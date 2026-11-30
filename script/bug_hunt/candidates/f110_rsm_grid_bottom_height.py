"""F110: ground points at the bottom of the height range an RsmGrid was fitted for.

Run: py.sh python candidates/f110_rsm_grid_bottom_height.py

RsmGrid::image_coordinate (rsm_grid.cc:176 to :212) takes
k = floor((Z - z_start) / z_delta) and returns NaN for k < 0, so a point
any amount below z_start has no image coordinate, while a point above the
top plane is extrapolated for a whole z step (k up to number_z - 1 is
accepted). x and y are padded by two grid steps in fit (:387), z is not:
z_start is the smallest z of the image corners at Min_height (:402), a
number that carries the round off of an intersection with the surface.
So whether a point at exactly Min_height (the usual case: a DEM that is 0
over water, an RSM fitted from 0) gets an image coordinate is decided by
the last bits.

Printed: z_start minus Min_height; then for 400 points inside the image at
exactly Min_height, at Min_height + 1 mm and at exactly Max_height, given
as Geodetic and as the same point in Ecr (what a DEM intersection
returns): how many get NaN from the grid, how many the Rsm calls not in
its valid range, and how many RsmImageGroundConnection.image_coordinate
fails for. The same for an RsmRationalPolynomial. Expected: none (the
ranges are documented as inclusive on both ends, rsm_base.h:164).
The grids are extrapolated (extrapolate_y/x/z_direction) after the fit.
"""

import geocal
import numpy as np

NL, NS = 300, 256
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
img = geocal.MemoryRasterImage(NL, NS)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), img)
conv = geocal.GeodeticRadianConverter()

for H0, H1 in ((0.0, 1000.0), (100.0, 900.0)):
    for name, base in (
        ("RsmGrid(30, 30, 5)", geocal.RsmGrid(30, 30, 5)),
        ("RsmRationalPolynomial", geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3)),
    ):
        rsm = geocal.Rsm(base, conv)
        rsm.fit(igc, H0, H1)
        if isinstance(base, geocal.RsmGrid):
            base.extrapolate_y_direction()
            base.extrapolate_x_direction()
            base.extrapolate_z_direction()
        print(
            f"--- {name}, fitted for heights {H0} to {H1}: min_z - Min_height ="
            f" {base.min_z - H0:.3g}, max_z - Max_height = {base.max_z - H1:.3g}"
        )
        for hname, h in (
            ("exactly Min_height", H0),
            ("Min_height + 1 mm", H0 + 1e-3),
            ("exactly Max_height", H1),
        ):
            rigc = geocal.RsmImageGroundConnection(rsm, geocal.SimpleDem(h), img)
            for kind in ("Geodetic", "Ecr"):
                n = n_nan = n_invalid = n_fail = 0
                for ln in np.linspace(10.3, NL - 11.3, 20):
                    for smp in np.linspace(10.3, NS - 11.3, 20):
                        g = igc.ground_coordinate_approx_height(
                            geocal.ImageCoordinate(ln, smp), h
                        )
                        gp = geocal.Geodetic(g.latitude, g.longitude, h)
                        if kind == "Ecr":
                            gp = geocal.Ecr(gp)
                        n += 1
                        ic, valid = rsm.image_coordinate(gp)
                        if np.isnan(ic.line):
                            n_nan += 1
                        elif not valid:
                            n_invalid += 1
                        try:
                            rigc.image_coordinate(gp)
                        except RuntimeError:
                            n_fail += 1
                print(
                    f"  {hname:19s} as {kind:8s}: NaN {n_nan}, not valid"
                    f" {n_invalid}, RsmImageGroundConnection fails {n_fail}"
                    f" of {n}"
                )

"""Candidate K21: the Rpc fit grid of Rpc::generate_rpc and Rpc::fit_all
(lib/GeoCalCore/Interface/geocal_rpc.cc): the rounding of line_offset and
sample_offset (:78, :80, floor(n / 2 + 0.5)), the extra grid row and column
(:90, `i < Nln + 1`, clamped to n - 1) and the columns of fit_all's
jacobian (:409 on: 20 numerator columns, then 19 for denominator terms 1..19).

Run: py.sh python candidates/k21_rpc_fit_grid.py

(a) fit_all on exact points of a known RPC (the RPC of the python test
fixture `rpc`, misc_fixture.py), with the same offsets and scales: the fit
must give back the 78 coefficients. A wrong column would show here.
(b) generate_rpc of an RpcImageGroundConnection with that RPC: a true RPC
is a rational cubic under any affine renormalization, so the generated RPC
must reproduce it everywhere, whatever offsets are chosen. Image sizes odd
and even, the default grid (20, 20, 20); the error is measured on a dense
grid over the whole image at the bottom, middle and top of the height range.
(d) The check of (b) for a frame camera (exactly a rational function of
degree 1) and a push broom Ipi, both 1000 x 1000, as controls.
(c) The grid lines generate_rpc visits for a few sizes (finding 68 is the
integer division; here only whether the extra row reaches the last line).
"""

import ast
import os

import geocal
import numpy as np

# The RPC of the fixture, built from its source.
with open(os.environ["BH_REPO"] + "/python/tests/fixtures/misc_fixture.py") as fh:
    src = fh.read()
fn = next(
    n
    for n in ast.walk(ast.parse(src))
    if isinstance(n, ast.FunctionDef) and n.name == "rpc"
)
fn.decorator_list = []
ns = {"Rpc": geocal.Rpc}
exec(compile(ast.Module([fn], []), "misc_fixture", "exec"), ns)  # noqa: S102
R = ns["rpc"]()


def coeffs(r):
    return np.concatenate(
        [
            r.line_numerator,
            r.line_denominator,
            r.sample_numerator,
            r.sample_denominator,
        ]
    )


print("(a) fit_all on exact points of a known RPC")
g = np.linspace(-1, 1, 7)
ln, smp, lat, lon, h = [], [], [], [], []
for x in g:
    for y in g:
        for z in g:
            gc = geocal.Geodetic(
                R.latitude_offset + R.latitude_scale * x,
                R.longitude_offset + R.longitude_scale * y,
                R.height_offset + R.height_scale * z,
            )
            ic = R.image_coordinate(gc)
            ln.append(ic.line)
            smp.append(ic.sample)
            lat.append(gc.latitude)
            lon.append(gc.longitude)
            h.append(gc.height_reference_surface)
r2 = geocal.Rpc(R)
r2.line_numerator = [0.0] * 20
r2.sample_numerator = [0.0] * 20
r2.line_denominator = [1.0] + [0.0] * 19
r2.sample_denominator = [1.0] + [0.0] * 19
r2.fit_all(ln, smp, lat, lon, h)
d = np.abs(coeffs(r2) - coeffs(R))
print(f"  max coefficient difference {d.max():.3g} (largest coefficient 1.13)")


def check(nl, ns_, hmin, hmax, igc=None):
    if igc is None:
        img = geocal.ConstantRasterImage(nl, ns_, 0)
        igc = geocal.RpcImageGroundConnection(R, geocal.SimpleDem(), img)
    rg = geocal.Rpc.generate_rpc(igc, hmin, hmax)
    worst = 0.0
    where = None
    for hh in (hmin, (hmin + hmax) / 2, hmax):
        for ll in np.linspace(0, nl - 1, 41):
            for ss in np.linspace(0, ns_ - 1, 41):
                gp = igc.ground_coordinate_approx_height(
                    geocal.ImageCoordinate(ll, ss), hh
                )
                ic = rg.image_coordinate(gp)
                e = max(abs(ic.line - ll), abs(ic.sample - ss))
                if e > worst:
                    worst, where = e, (ll, ss, hh)
    print(
        f"  image {nl} x {ns_}: line_offset {rg.line_offset} scale "
        f"{rg.line_scale}, sample_offset {rg.sample_offset} scale "
        f"{rg.sample_scale}; worst error {worst:.3g} pixel at {where}; "
        f"z term of the line and sample denominators {rg.line_denominator[3]:.3g}"
        f", {rg.sample_denominator[3]:.3g}"
    )


print("(b) generate_rpc reproduces a true RPC (heights 500 to 1500 m)")
for nl, ns_ in ((5762, 28001), (1001, 1001), (1000, 1000), (999, 2000)):
    check(nl, ns_, 500.0, 1500.0)

print("(d) the same check for other connections (heights 0 to 1000 m)")
t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
orb = geocal.KeplerOrbit(t - 100, t + 100)
for n in (1000,):
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        n,
        n,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(n / 2, n / 2),
    )
    igc = geocal.OrbitDataImageGroundConnection(
        orb.orbit_data(t), cam, geocal.SimpleDem(), geocal.ConstantRasterImage(n, n, 0)
    )
    print("  frame camera:")
    check(n, n, 0.0, 1000.0, igc)
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        n,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, n / 2),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 1e-4 * (n - 1), 1e-4)
    ipi = geocal.Ipi(orb, cam, 0, tt.min_time, tt.max_time, tt)
    igc = geocal.IpiImageGroundConnection(
        ipi, geocal.SimpleDem(), geocal.ConstantRasterImage(n, n, 0)
    )
    print("  push broom (Ipi), 1e-4 s a line:")
    check(n, n, 0.0, 1000.0, igc)

print("(c) grid lines visited, Nln 20: min((n // 20) * i, n - 1), i = 0..20")
for n in (1000, 1001, 1019, 999, 40):
    rows = sorted({min((n // 20) * i, n - 1) for i in range(21)})
    print(f"  n {n}: {len(rows)} lines, last {rows[-1]} (last pixel {n - 1})")

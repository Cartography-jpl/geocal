"""Candidate K34: RsmGrid.tre_string always writes INTORD = 1.

Run: py.sh python candidates/k34_rsm_grid_interpolation_order.py

rsm_grid.cc:692 writes the interpolation order of the RSMGGA TRE as "1"
("needs to be set to one regardless", for MSP), while RsmGrid itself
evaluates the grid with 3 point Lagrange interpolation in x, y and z
(rsm_grid.cc:213, :242). A reader that follows the TRE interpolates
linearly between the nodes. This program measures how far apart the two
are, and how far each is from the image ground connection the grid was
fitted to, at cell centres (where the two differ most) inside the image,
for the cells whose whole 3 x 3 x 3 Lagrange stencil is a fitted node (the
cells next to a NaN node fall back to another rule, which is finding 108).
Two coordinate converters: geodetic (the grid is a diagonal swath, so few
cells qualify) and LocalRcConverter (the grid follows the image).

Printed, per grid size: the largest and the RMS of |geocal - trilinear|,
|geocal - truth| and |trilinear - truth|, in pixels (line and sample
together, as a distance). Then, for comparison, |geocal - truth| and
|trilinear - truth| at the cells left out, whose own 8 nodes are fitted but
whose stencil has a NaN node (finding 108's cells).
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
# A wide field camera, so the grid has some curvature to interpolate
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    2048,
    2e-2,
    2e-2,
    300.0,
    geocal.FrameCoordinate(0, 1024),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 1e-3 * 2048, 1e-3)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(2049, 2048)
)
cases = []
for cname, cconv in (
    ("geodetic", geocal.GeodeticRadianConverter()),
    ("local rc", geocal.LocalRcConverter(geocal.LocalRcParameter(igc))),
):
    for n in ((10, 10, 3), (35, 35, 4), (60, 60, 20)):
        cases.append((cname, cconv, n))

for cname, cconv, (nx, ny, nz) in cases:
    g = geocal.RsmGrid(nx, ny, nz)
    g.fit(igc, cconv, 0, 1000, 0, igc.number_line, 0, igc.number_sample)
    lg = np.array(g.line_grid)
    sg = np.array(g.sample_grid)
    # check the index order: the grid at a node is the node value
    i0, j0, k0 = nx // 2, ny // 2, 1
    xn = g.x_start + i0 * g.x_delta
    yn = g.y_start + j0 * g.y_delta
    zn = g.z_start + k0 * g.z_delta
    icn = g.image_coordinate(xn, yn, zn)
    assert abs(icn.line - lg[i0, j0, k0]) < 1e-6, (icn.line, lg[i0, j0, k0])
    d_gl, d_g, d_l = [], [], []
    e_g, e_l = [], []
    for i in range(1, lg.shape[0] - 2):
        for j in range(1, lg.shape[1] - 2):
            for k in range(lg.shape[2] - 1):
                cl = lg[i : i + 2, j : j + 2, k : k + 2]
                cs = sg[i : i + 2, j : j + 2, k : k + 2]
                if not np.all(np.isfinite(cl)):
                    continue
                st = lg[max(i - 1, 0) : i + 2, j - 1 : j + 2, max(k - 1, 0) : k + 2]
                full = k >= 1 and np.all(np.isfinite(st))
                x = g.x_start + (i + 0.5) * g.x_delta
                y = g.y_start + (j + 0.5) * g.y_delta
                z = g.z_start + (k + 0.5) * g.z_delta
                ln_lin, smp_lin = cl.mean(), cs.mean()  # trilinear at the centre
                ic = g.image_coordinate(x, y, z)
                if not (np.isfinite(ic.line) and np.isfinite(ic.sample)):
                    continue
                truth = igc.image_coordinate(cconv.convert_from_coordinate(x, y, z))
                if not (
                    0 <= truth.line < igc.number_line
                    and 0 <= truth.sample < igc.number_sample
                ):
                    continue
                dg = np.hypot(ic.line - truth.line, ic.sample - truth.sample)
                dl = np.hypot(ln_lin - truth.line, smp_lin - truth.sample)
                if not full:
                    e_g.append(dg)
                    e_l.append(dl)
                    continue
                d_gl.append(np.hypot(ic.line - ln_lin, ic.sample - smp_lin))
                d_g.append(dg)
                d_l.append(dl)
    d_gl, d_g, d_l = np.array(d_gl), np.array(d_g), np.array(d_l)
    print(f"{cname} RsmGrid({nx}, {ny}, {nz}): {len(d_g)} cell centres")
    for name, d in (
        ("geocal - trilinear", d_gl),
        ("geocal - truth    ", d_g),
        ("trilinear - truth ", d_l),
    ):
        if len(d):
            print(
                f"   {name}: max {d.max():.4f}  rms {np.sqrt(np.mean(d**2)):.4f} pixel"
            )
    if e_g:
        e_g, e_l = np.array(e_g), np.array(e_l)
        print(
            f"   [{len(e_g)} cells with a NaN in the stencil: geocal - truth max"
            f" {e_g.max():.3f}, trilinear - truth max {e_l.max():.3f} pixel]"
        )

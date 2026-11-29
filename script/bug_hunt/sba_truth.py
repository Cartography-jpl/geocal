"""Step F4b.4: tie points and the bundle adjustment against a world that is known.

Usage: py.sh python sba_truth.py [part ...]              (results on stdout)

The world: a Kepler orbit with an OrbitOffsetCorrection (position and
attitude corrections, all zero: the truth), a frame camera of 256 x 256
pixels of about 50 m, a DEM with hills, and four images 0.25 s apart (each
moved by about a seventh of the frame), their pixels the value of a smooth
function of latitude and longitude at each pixel's ground point.

  exact    tie points made from the truth (a grid of ground points, each
           seen in every image it falls in, 12 of them ground control
           points), their ground locations then moved by up to 30 m. The
           corrections are set to known wrong values (100 m, 60 arcsec)
           and the adjustment is run. After it the images should again see
           200 other ground points where the truth does, and the tie
           points should be back at their true places.
  noise    the same with 0.2 pixel of noise on every image coordinate and
           a sigma of 0.2: the reduced chi square should be near 1 and the
           check points within a small part of a pixel.
  jacobian sba_jacobian against central differences of sba_eq, every
           column, at the wrong values and at the truth.
  collect  TiePointCollect on the true geometry: for every tie point the
           ground point of its first image coordinate is projected into
           the other images with the truth and compared with what the
           matcher gave. Then the adjustment from the wrong values with
           these tie points. (The four images are 1.7 km apart seen from
           727 km, so a ray intersection is good to 100 m or so and
           TiePointCollect rightly keeps few points.)
  dem      DemMatch on each pair of the three stereo images: the heights of
           the points it returns against the DEM the images were made with.
  stereo   TiePointCollect on three images of the same ground looking 8
           degrees forward, down and 8 degrees back (an IgcArray; it has
           no parameters, so no adjustment): the matches and the ground
           locations against the truth.

WRONG marks a result outside what the truth allows.
"""

import logging
import sys

import geocal
import numpy as np

T0 = geocal.Time.parse_time("2015-02-03T10:00:00Z")
NIMG = 4
N = 256
LAT0, LON0 = -21.48, 149.02


class Scene:
    def __init__(self, seed=11):
        r = np.random.default_rng(seed)
        n = 60
        wl = r.uniform(300, 1500, n)
        ang = r.uniform(0, 2 * np.pi, n)
        self.kx = 2 * np.pi * np.cos(ang) / wl
        self.ky = 2 * np.pi * np.sin(ang) / wl
        self.ph = r.uniform(0, 2 * np.pi, n)
        self.norm = np.sqrt(n / 2)

    def value(self, lat, lon):
        x = (np.asarray(lon) - LON0) * 111319.5 * np.cos(np.radians(LAT0))
        y = (np.asarray(lat) - LAT0) * 110574.0
        t = x[..., None] * self.kx + y[..., None] * self.ky + self.ph
        return 2000 + 500 * np.cos(t).sum(-1) / self.norm


SC = Scene()


def camera():
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        N,
        N,
        2e-3,
        2e-3,
        2.85e1,
        geocal.FrameCoordinate(N / 2, N / 2),
    )
    # Only the orbit corrections are fitted.
    for nm in (
        "epsilon",
        "beta",
        "delta",
        "focal_length",
        "line_pitch",
        "sample_pitch",
    ):
        setattr(cam, "fit_" + nm, False)
    cam.fit_principal_point_line(False, 0)
    cam.fit_principal_point_sample(False, 0)
    return cam


def orbit():
    orb = geocal.OrbitOffsetCorrection(geocal.KeplerOrbit())
    for dt in (-2.0, 3.0):
        orb.insert_attitude_time_point(T0 + dt)
        orb.insert_position_time_point(T0 + dt)
    return orb


def collection(dem, with_images=True):
    col = geocal.IgcCollectionOrbitData(orbit(), camera(), dem)
    for k in range(NIMG):
        col.add_image(geocal.MemoryRasterImage(N, N), T0 + 0.25 * k, f"image {k}")
    if with_images:
        for k in range(NIMG):
            igc = col.image_ground_connection(k)
            v = np.empty((N, N))
            for i in range(N):
                for j in range(N):
                    g = igc.ground_coordinate(geocal.ImageCoordinate(i, j))
                    v[i, j] = SC.value(g.latitude, g.longitude)
            img = geocal.MemoryRasterImage(N, N)
            img.write(0, 0, np.rint(v).astype(np.int32))
            igc.image = img
    return col


def make_dem():
    flat = collection(geocal.SimpleDem(100), False)
    g = [
        flat.image_ground_connection(k).ground_coordinate(geocal.ImageCoordinate(i, j))
        for k in (0, NIMG - 1)
        for i in (0, N - 1)
        for j in (0, N - 1)
    ]
    lat = [x.latitude for x in g]
    lon = [x.longitude for x in g]
    mi = geocal.cib01_mapinfo(100.0)
    c = mi.coordinate(geocal.Geodetic(max(lat) + 0.05, min(lon) - 0.05))
    c2 = mi.coordinate(geocal.Geodetic(min(lat) - 0.05, max(lon) + 0.05))
    mi = mi.subset(int(c[0]), int(c[1]), int(c2[0] - c[0]) + 1, int(c2[1] - c[1]) + 1)
    ii, jj = np.meshgrid(
        np.arange(mi.number_y_pixel), np.arange(mi.number_x_pixel), indexing="ij"
    )
    h = (
        300
        + 100 * np.cos(2 * np.pi * jj / 61)
        + 80 * np.cos(2 * np.pi * (ii + jj) / 43 + 1)
    )
    dem = geocal.MemoryDem(geocal.SimpleDatum(0), mi)
    dem.set_elevation_data(h)
    return dem, (min(lat), max(lat), min(lon), max(lon))


def inside(ic, margin=0.0):
    return margin <= ic.line <= N - 1 - margin and margin <= ic.sample <= N - 1 - margin


def ground_grid(dem, box, n, seed):
    r = np.random.default_rng(seed)
    la = r.uniform(box[0], box[1], n)
    lo = r.uniform(box[2], box[3], n)
    return [
        dem.surface_point(geocal.Geodetic(a, b)) for a, b in zip(la, lo, strict=True)
    ]


def exact_tie_points(col, dem, box, noise, sigma, rng):
    tpcol = geocal.TiePointCollection()
    truth = []
    for g in ground_grid(dem, box, 900, 21):
        ics = []
        for k in range(NIMG):
            try:
                ic = col.image_coordinate(k, g)
            except RuntimeError:
                ic = None
            ics.append(ic if ic is not None and inside(ic, 2) else None)
        if sum(x is not None for x in ics) < 2:
            continue
        tp = geocal.TiePoint(NIMG)
        for k, ic in enumerate(ics):
            if ic is not None:
                ic2 = geocal.ImageCoordinate(
                    ic.line + rng.normal(0, noise), ic.sample + rng.normal(0, noise)
                )
                tp.image_coordinate(k, ic2, sigma, sigma)
        is_gcp = len(truth) % 25 == 0
        tp.is_gcp = is_gcp
        e = geocal.Ecr(g)
        if is_gcp:
            tp.ground_location = e
        else:
            p = np.array(e.position) + rng.uniform(-30, 30, 3)
            tp.ground_location = geocal.Ecr(*p)
        tpcol.append(tp)
        truth.append(g)
    return tpcol, truth


def check_error(col, pts, true_ic):
    e = []
    for k in range(NIMG):
        for g, t in zip(pts, true_ic[k], strict=True):
            if t is None:
                continue
            ic = col.image_coordinate(k, g)
            e.append(np.hypot(ic.line - t.line, ic.sample - t.sample))
    return np.array(e)


def true_coordinates(col, pts):
    r = []
    for k in range(NIMG):
        row = []
        for g in pts:
            try:
                ic = col.image_coordinate(k, g)
            except RuntimeError:
                ic = None
            row.append(ic if ic is not None and inside(ic) else None)
        r.append(row)
    return r


WRONG_PARM = np.array(
    [100.0, -80.0, 60.0, -90.0, 70.0, 100.0, 60.0, -40.0, 50.0, -60.0, 30.0, 45.0]
)


def adjust(
    col, tpcol, dem, truth, check, true_ic, label, sigma_expect=None, limit=0.05
):
    p_true = col.parameter_subset.copy()
    col.parameter_subset = p_true + WRONG_PARM[: len(p_true)]
    before = check_error(col, check, true_ic)
    sba = geocal.SimultaneousBundleAdjustment(
        col, tpcol, dem, dem_sigma=5, gcp_sigma=0.5, psigma=np.full(len(p_true), 1e4)
    )
    v = sba.sba_eq(sba.parameter)
    chi0 = np.inner(v, v) / (len(v) - len(sba.parameter))
    try:
        parm = geocal.lm_optimize(
            sba.sba_eq,
            sba.parameter,
            sba.sba_jacobian,
            min_chisqr=1e-8,
            stopping_criteria=1e-6,
            max_iteration=100,
        )
        sba.parameter = parm
        note = ""
    except Exception as e:  # noqa: BLE001  every exception is a result
        note = f" (lm_optimize: {type(e).__name__}: {str(e).splitlines()[-1][:80]})"
    v = sba.sba_eq(sba.parameter)
    chi1 = np.inner(v, v) / (len(v) - len(sba.parameter))
    after = check_error(col, check, true_ic)
    d = np.array(
        [geocal.distance(sba.ground_location(i), truth[i]) for i in range(len(truth))]
    )
    gcp = np.array([tp.is_gcp for tp in tpcol])
    bad = []
    if after.max() > limit:
        bad.append(f"check points over {limit} pixel")
    if sigma_expect is not None and not 0.6 < chi1 < 1.6:
        bad.append("chi square not near 1")
    print(
        f"{label}: {len(truth)} tie points ({int(gcp.sum())} control), {len(v)} equations,"
        f" {len(sba.parameter)} parameters{note}\n"
        f"   reduced chi square {chi0:.4g} -> {chi1:.4g}\n"
        f"   check points (pixels): before max {before.max():.2f} mean {before.mean():.2f};"
        f" after max {after.max():.4f} mean {after.mean():.4f}\n"
        f"   tie point locations from the truth (m): max {d[~gcp].max():.2f} median {np.median(d[~gcp]):.2f};"
        f" control max {d[gcp].max():.3f}\n"
        f"   corrections left (true 0): {np.array2string(col.parameter_subset - p_true, precision=2, suppress_small=True)}"
        + ("\n   WRONG: " + "; ".join(bad) if bad else ""),
        flush=True,
    )
    col.parameter_subset = p_true
    return sba


def part_exact(col, dem, box, check, true_ic):
    rng = np.random.default_rng(31)
    tpcol, truth = exact_tie_points(col, dem, box, 0.0, 0.1, rng)
    adjust(col, tpcol, dem, truth, check, true_ic, "exact tie points")


def part_noise(col, dem, box, check, true_ic):
    rng = np.random.default_rng(32)
    tpcol, truth = exact_tie_points(col, dem, box, 0.2, 0.2, rng)
    adjust(
        col,
        tpcol,
        dem,
        truth,
        check,
        true_ic,
        "tie points with 0.2 pixel noise",
        0.2,
        0.3,
    )


def part_jacobian(col, dem, box, check, true_ic):
    rng = np.random.default_rng(33)
    tpcol, _ = exact_tie_points(col, dem, box, 0.0, 0.1, rng)
    # A tenth of the tie points keeps the dense difference small.
    small = geocal.TiePointCollection()
    for i, tp in enumerate(tpcol):
        if i % 10 == 0:
            small.append(tp)
    p_true = col.parameter_subset.copy()
    for label, p in (
        ("at the truth", p_true),
        ("at the wrong values", p_true + WRONG_PARM[: len(p_true)]),
    ):
        col.parameter_subset = p
        sba = geocal.SimultaneousBundleAdjustment(
            col, small, dem, dem_sigma=5, gcp_sigma=0.5
        )
        x0 = sba.parameter.copy()
        jac = np.asarray(sba.sba_jacobian(x0).todense())
        fd = np.empty_like(jac)
        for c in range(len(x0)):
            h = 1e-3 if c < len(x0) - len(p_true) else 1e-2
            xp, xm = x0.copy(), x0.copy()
            xp[c] += h
            xm[c] -= h
            fd[:, c] = (sba.sba_eq(xp) - sba.sba_eq(xm)) / (2 * h)
        sba.parameter = x0
        scale = np.maximum(np.abs(fd).max(0), 1e-12)
        rel = np.abs(jac - fd).max(0) / scale
        worst = np.argsort(-rel)[:5]
        names = ["tie point location"] * (len(x0) - len(p_true)) + list(
            col.parameter_name_subset
        )
        nbad = int((rel > 0.01).sum())
        print(
            f"jacobian {label}: {jac.shape[0]} x {jac.shape[1]}; largest difference from"
            f" central differences, as a part of the column's largest element: {rel.max():.2e};"
            f" columns over 1 percent: {nbad}" + ("  WRONG" if nbad else "")
        )
        if nbad:
            for c in worst:
                print(f"      column {c} ({names[c][:50]}): {rel[c]:.3e}")
    col.parameter_subset = p_true


def part_collect(col, dem, box, check, true_ic):
    logging.getLogger("geocal-python").setLevel(logging.WARNING)
    tpc = geocal.TiePointCollect(col)
    tpcol, _ = tpc.tie_point_grid(12, 12, dem=dem, border=20)
    errs, nloc, truth = [], 0, []
    for tp in tpcol:
        ic0 = tp.image_coordinate(0)
        g = col.image_ground_connection(0).ground_coordinate_dem(ic0, dem)
        truth.append(g)
        for k in range(1, NIMG):
            ic = tp.image_coordinate(k)
            if ic is None:
                continue
            t = col.image_coordinate(k, g)
            errs.append(np.hypot(ic.line - t.line, ic.sample - t.sample))
            nloc += 1
    errs = np.array(errs)
    d = np.array(
        [
            geocal.distance(tp.ground_location, g)
            for tp, g in zip(tpcol, truth, strict=True)
        ]
    )
    print(
        f"collect: {len(tpcol)} tie points of 144 grid cells, {nloc} matches in other images;"
        f" distance of the match from the true place (pixels): max {errs.max():.3f}"
        f" median {np.median(errs):.3f}, over 0.5 pixel: {int((errs > 0.5).sum())};"
        f" tie point ground location from the truth (m): max {d.max():.1f} median {np.median(d):.1f}"
        + ("  WRONG" if (errs > 0.5).sum() > 0.02 * len(errs) else "")
    )
    k = 0
    for i, tp in enumerate(tpcol):
        if i % 12 == 0:
            tp.is_gcp = True
            tp.ground_location = geocal.Ecr(truth[i])
            k += 1
    adjust(col, tpcol, dem, truth, check, true_ic, "collected tie points", None, 0.3)


def stereo_igcs(col0, dem):
    igcs = []
    c = geocal.ImageCoordinate(N / 2, N / 2)
    g0 = col0.image_ground_connection(0).ground_coordinate(c)
    for tilt in (-8.0, 0.0, 8.0):
        cam = geocal.QuaternionCamera(
            geocal.quat_rot("y", np.radians(tilt)),
            N,
            N,
            2e-3,
            2e-3,
            2.85e1,
            geocal.FrameCoordinate(N / 2, N / 2),
        )

        def make(dt, cam=cam):
            return geocal.OrbitDataImageGroundConnection(
                geocal.KeplerOrbit(), T0 + dt, cam, dem, geocal.MemoryRasterImage(N, N)
            )

        # The time at which this camera looks at the same place.
        dt = min(
            np.arange(-40, 40, 0.05),
            key=lambda d: geocal.distance(make(d).ground_coordinate(c), g0),
        )
        igc = make(dt)
        v = np.empty((N, N))
        for i in range(N):
            for j in range(N):
                g = igc.ground_coordinate(geocal.ImageCoordinate(i, j))
                v[i, j] = SC.value(g.latitude, g.longitude)
        img = geocal.MemoryRasterImage(N, N)
        img.write(0, 0, np.rint(v).astype(np.int32))
        igc.image = img
        igcs.append(igc)
        print(f"   stereo image tilt {tilt:+.0f} degrees at {dt:+.2f} s")
    return igcs


def part_stereo(col0, dem, box, check, true_ic):
    igcs = stereo_igcs(col0, dem)
    col = geocal.IgcArray(igcs)
    tpcol, _ = geocal.TiePointCollect(col).tie_point_grid(12, 12, dem=dem, border=20)
    errs, d = [], []
    for tp in tpcol:
        ic0 = tp.image_coordinate(0)
        g = igcs[0].ground_coordinate_dem(ic0, dem)
        d.append(geocal.distance(tp.ground_location, g))
        for k in (1, 2):
            ic = tp.image_coordinate(k)
            if ic is None:
                continue
            t = igcs[k].image_coordinate(g)
            errs.append(np.hypot(ic.line - t.line, ic.sample - t.sample))
    errs, d = np.array(errs), np.array(d)
    bad = (errs > 0.5).sum() > 0.02 * len(errs) or np.median(d) > 25
    print(
        f"stereo: {len(tpcol)} tie points of 144 grid cells, {len(errs)} matches in other images;"
        f" distance of the match from the true place (pixels): max {errs.max():.3f}"
        f" median {np.median(errs):.3f}, over 0.5 pixel: {int((errs > 0.5).sum())};"
        f" tie point ground location from the truth (m): max {d.max():.1f} median {np.median(d):.1f}"
        + ("  WRONG" if bad else "")
    )


def part_dem(col0, dem, box, check, true_ic):
    igcs = stereo_igcs(col0, dem)
    for name, a, b in (
        ("forward and down", 0, 1),
        ("forward and back", 0, 2),
        ("down and back", 1, 2),
    ):
        m = geocal.IgcImageToImageMatch(igcs[a], igcs[b], geocal.CcorrLsmMatcher())
        dm = geocal.DemMatch(m, geocal.RayIntersect(igcs[a], igcs[b]), 30.0)
        pts = dm.surface_point(30, 30, N - 30, N - 30, 12, 12)
        if len(pts) == 0:
            print(
                f"DemMatch {name}: no points ({dm.number_point} tried, {dm.number_match} matched)"
            )
            continue
        err = np.array(
            [
                h - dem.height_reference_surface(geocal.Geodetic(la, lo))
                for la, lo, h in pts[:, :3]
            ]
        )
        bad = abs(np.median(err)) > 10 or np.percentile(np.abs(err), 90) > 60
        print(
            f"DemMatch {name}: {dm.number_point} points tried, {dm.number_match} matched,"
            f" {dm.number_success} kept; height minus the true height at the same place (m):"
            f" median {np.median(err):+.1f}, 90 percent within {np.percentile(np.abs(err), 90):.1f},"
            f" max {np.abs(err).max():.1f}; the DEM's hills are +-180 m"
            + ("  WRONG" if bad else "")
        )


PARTS = {
    "exact": part_exact,
    "noise": part_noise,
    "jacobian": part_jacobian,
    "collect": part_collect,
    "stereo": part_stereo,
    "dem": part_dem,
}

if __name__ == "__main__":
    logging.getLogger("geocal-python").setLevel(logging.WARNING)
    dem, box = make_dem()
    col = collection(dem)
    g = col.image_ground_connection(0)
    print(
        f"{NIMG} images {N} x {N}, {g.resolution_meter():.1f} m pixels;"
        f" parameters: {len(col.parameter_subset)}"
    )
    check = ground_grid(dem, box, 200, 99)
    true_ic = true_coordinates(col, check)
    print("check points seen:", [sum(x is not None for x in r) for r in true_ic])
    for nm in sys.argv[1:] or list(PARTS):
        try:
            PARTS[nm](col, dem, box, check, true_ic)
        except Exception as e:  # noqa: BLE001
            import traceback

            traceback.print_exc()
            print(f"   part {nm} stopped: {type(e).__name__}")

"""Step F4b.3: resampling and projection against a scene that is known.

Usage: py.sh python resample_truth.py [check ...]       (results on stdout)

The ground is a smooth function of latitude and longitude (a sum of plane
waves, 15 to 60 m long), so its value at any place is exact. A pushbroom
image ground connection (Kepler orbit, 0.5 m pixels, 257 x 256, a DEM of
constant height; with BH_RELIEF=1 the camera looks 15 degrees to the side
and the DEM has hills 16 m high and 80 to 150 m long) looks at it: the raw image holds the function at each
pixel's ground point, and a map image holds it at each map pixel's centre,
both made here from ground_coordinate alone.

Each class is then asked to turn one into the other, and its result is
compared with the function itself. From the differences a shift is fitted
(the difference is the gradient times the shift): a result that is right
has a shift near 0 and a residual of the size of the interpolation error.
A line per case:

  shift      the fitted shift, in pixels of the result (line, sample)
  rms        the residual after the shift, as a fraction of the scene's
             standard deviation, and before it
  cover      pixels with data, of those the independent computation says
             are inside the other image (missing: fill where there is
             data to give; extra: data where there is none)
  WRONG      a shift over 0.1 pixel, a residual over 3 percent, or pixels
             missing or extra beyond the edge row
"""

import os
import sys

import geocal
import numpy as np

LAT0, LON0 = -21.4822, 149.0195
H = 100.0


class Scene:
    def __init__(self, seed=3):
        r = np.random.default_rng(seed)
        n = 30
        wl = r.uniform(15, 60, n)
        ang = r.uniform(0, 2 * np.pi, n)
        self.kx = 2 * np.pi * np.cos(ang) / wl
        self.ky = 2 * np.pi * np.sin(ang) / wl
        self.ph = r.uniform(0, 2 * np.pi, n)
        self.norm = np.sqrt(n / 2)

    def value(self, lat, lon):
        x = (np.asarray(lon) - LON0) * 111319.5 * np.cos(np.radians(LAT0))
        y = (np.asarray(lat) - LAT0) * 110574.0
        t = x[..., None] * self.kx + y[..., None] * self.ky + self.ph
        return 15000 + 4000 * np.cos(t).sum(-1) / self.norm


SC = Scene()


def make_igc(dem=None, tilt=0.0):
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    ns = 256
    cam = geocal.QuaternionCamera(
        geocal.quat_rot("x", np.radians(tilt)),
        1,
        ns,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, ns / 2),
    )
    td = 7.5e-5
    tt = geocal.ConstantSpacingTimeTable(t, t + td * 256, td)
    ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    nl = tt.max_line + 1
    return geocal.IpiImageGroundConnection(
        ipi, dem or geocal.SimpleDem(H), geocal.MemoryRasterImage(nl, ns), "truth"
    )


def relief_igc():
    """The same connection looking 15 degrees to the side at a DEM with hills."""
    flat = make_igc(tilt=15.0)
    mi = flat.cover(geocal.cib01_mapinfo(2.0))
    mi = mi.subset(-150, -150, mi.number_x_pixel + 300, mi.number_y_pixel + 300)
    lat, lon = map_latlon(mi)
    x = (lon - lon[0, 0]) * 111319.5 * np.cos(np.radians(LAT0))
    y = (lat - lat[0, 0]) * 110574.0
    h = H + 4 * np.cos(2 * np.pi * x / 150) + 4 * np.cos(2 * np.pi * (x + y) / 80 + 1)
    dem = geocal.MemoryDem(geocal.SimpleDatum(0), mi)
    dem.set_elevation_data(h)
    return make_igc(dem, 15.0)


def raw_latlon(igc, sub=1, off=0.0):
    """Latitude and longitude of the ground point of the raw pixels."""
    nl, ns = igc.number_line, igc.number_sample
    lat = np.empty((len(range(0, nl, sub)), len(range(0, ns, sub))))
    lon = np.empty_like(lat)
    for a, ln in enumerate(range(0, nl, sub)):
        for b, sm in enumerate(range(0, ns, sub)):
            g = igc.ground_coordinate(geocal.ImageCoordinate(ln + off, sm + off))
            lat[a, b], lon[a, b] = g.latitude, g.longitude
    return lat, lon


def map_latlon(mi, dl=0.0, ds=0.0):
    """Latitude and longitude of the map pixel centres (moved by a part of a
    pixel if asked), from ground_coordinate at three corners: the map is
    geodetic, so they are linear."""
    g00 = mi.ground_coordinate(0, 0)
    g10 = mi.ground_coordinate(1, 0)
    g01 = mi.ground_coordinate(0, 1)
    ii, jj = np.meshgrid(
        np.arange(mi.number_y_pixel) + dl,
        np.arange(mi.number_x_pixel) + ds,
        indexing="ij",
    )
    lat = (
        g00.latitude
        + jj * (g10.latitude - g00.latitude)
        + ii * (g01.latitude - g00.latitude)
    )
    lon = (
        g00.longitude
        + jj * (g10.longitude - g00.longitude)
        + ii * (g01.longitude - g00.longitude)
    )
    return lat, lon


def image_of(v):
    img = geocal.MemoryRasterImage(v.shape[0], v.shape[1])
    img.write(0, 0, np.rint(v).astype(np.int32))
    return img


def map_image(mi):
    v = SC.value(*map_latlon(mi))
    img = geocal.MemoryRasterImage(mi)
    img.write(0, 0, np.rint(v).astype(np.int32))
    return img


def fit(obs, truth, gl, gs, good):
    """The shift (line, sample) that explains obs - truth, and the residuals."""
    d = (obs - truth)[good]
    a = np.stack([gl[good], gs[good], np.ones(d.size)], axis=1)
    sol, *_ = np.linalg.lstsq(a, d, rcond=None)
    res = d - a @ sol
    sd = truth[good].std()
    return (
        sol[0],
        sol[1],
        sol[2],
        np.sqrt((res**2).mean()) / sd,
        np.sqrt((d**2).mean()) / sd,
    )


def report(label, obs, latlon, should, fill=0.0, edge=1):
    """obs: the result. latlon(dl, ds): the place of its pixels moved by a
    part of a pixel. should: where the result should have data."""
    truth = SC.value(*latlon(0, 0))
    gl = SC.value(*latlon(0.5, 0)) - SC.value(*latlon(-0.5, 0))
    gs = SC.value(*latlon(0, 0.5)) - SC.value(*latlon(0, -0.5))
    has = obs != fill
    # Inside: not within `edge` pixels of where the data ends.
    inner = should.copy()
    for _ in range(edge):
        s = inner.copy()
        s[1:, :] &= inner[:-1, :]
        s[:-1, :] &= inner[1:, :]
        s[:, 1:] &= inner[:, :-1]
        s[:, :-1] &= inner[:, 1:]
        inner = s
    outer = should.copy()
    for _ in range(edge):
        s = outer.copy()
        s[1:, :] |= outer[:-1, :]
        s[:-1, :] |= outer[1:, :]
        s[:, 1:] |= outer[:, :-1]
        s[:, :-1] |= outer[:, 1:]
        outer = s
    missing = int((inner & ~has).sum())
    extra = int((has & ~outer).sum())
    good = has & inner
    if good.sum() < 100:
        print(f"{label}: only {int(good.sum())} pixels with data  WRONG")
        return
    sl, ss, off, rms, rms0 = fit(obs, truth, gl, gs, good)
    bad = []
    if abs(sl) > 0.1 or abs(ss) > 0.1:
        bad.append("shift")
    if rms > 0.03:
        bad.append("residual")
    if missing or extra:
        bad.append("cover")
    print(
        f"{label}: shift ({sl:+.3f}, {ss:+.3f}) offset {off:+.1f} rms {rms:.4f} (before {rms0:.4f})"
        f" cover {int(has.sum())}/{int(should.sum())} missing {missing} extra {extra}"
        + ("  WRONG: " + ", ".join(bad) if bad else ""),
        flush=True,
    )


def inside_image(igc, mi):
    """For each map pixel, is its ground point inside the raw image?"""
    lat, lon = map_latlon(mi)
    nl, ns = igc.number_line, igc.number_sample
    r = np.zeros(lat.shape, dtype=bool)
    for i in range(lat.shape[0]):
        for j in range(lat.shape[1]):
            try:
                ic = igc.image_coordinate(
                    igc.dem.surface_point(geocal.Geodetic(lat[i, j], lon[i, j]))
                )
            except RuntimeError:
                continue
            r[i, j] = 0 <= ic.line <= nl - 1 and 0 <= ic.sample <= ns - 1
    return r


def check_map_projected(igc, lat, lon):
    """IgcMapProjected: the raw image put on a map."""
    igc.image = image_of(SC.value(lat, lon))
    base = igc.cover(geocal.cib01_mapinfo(0.5))
    for res_name, mi in (
        ("0.5 m", base),
        ("1 m", base.scale(2, 2)),
        ("0.25 m", base.scale(0.5, 0.5).subset(100, 100, 300, 300)),
    ):
        should = inside_image(igc, mi)
        for gs, avg in ((1, 1), (4, 1), (1, -1), (10, -1)):
            for mem in (False, True):
                mp = geocal.IgcMapProjected(mi, igc, gs, avg, mem)
                obs = mp.read_double(0, 0, mp.number_line, mp.number_sample)
                report(
                    f"IgcMapProjected {res_name} grid {gs} avg {avg} memory {mem}",
                    obs,
                    lambda dl, ds, mi=mi: map_latlon(mi, dl, ds),
                    should,
                )
                if mem:
                    obs2 = mp.read_double_parallel(
                        0, 0, mp.number_line, mp.number_sample
                    )
                    if not np.array_equal(obs, obs2):
                        print(
                            "   read_double_parallel differs from read_double:"
                            f" {int((obs != obs2).sum())} pixels, max {np.abs(obs - obs2).max()}  WRONG"
                        )


def check_simulated(igc, lat, lon):
    """IgcSimulated and IgcSimulatedRayCaster: the map image seen in the raw image."""
    base = igc.cover(geocal.cib01_mapinfo(0.5))
    big = base.subset(-20, -20, base.number_x_pixel + 40, base.number_y_pixel + 40)
    moved = {}

    def ll(dl, ds):
        # The ground points of the raw pixels moved by a part of a pixel.
        if dl == 0 and ds == 0:
            return lat, lon
        if (dl, ds) not in moved:
            la = np.empty_like(lat)
            lo = np.empty_like(lon)
            for a in range(lat.shape[0]):
                for b in range(lat.shape[1]):
                    g = igc.ground_coordinate(geocal.ImageCoordinate(a + dl, b + ds))
                    la[a, b], lo[a, b] = g.latitude, g.longitude
            moved[(dl, ds)] = (la, lo)
        return moved[(dl, ds)]

    should = np.ones(lat.shape, dtype=bool)
    for name, mi in (
        ("0.5 m map", big),
        ("0.25 m map", big.scale(0.5, 0.5)),
        ("1 m map", big.scale(2, 2)),
    ):
        gimg = map_image(mi)
        for avg in (1, -1):
            for mem in (False, True):
                s = geocal.IgcSimulated(igc, gimg, avg, mem)
                obs = s.read_double(0, 0, s.number_line, s.number_sample)
                report(
                    f"IgcSimulated {name} avg {avg} memory {mem}",
                    obs,
                    ll,
                    should[: obs.shape[0]],
                )
        for nint in (1, 2):
            s = geocal.IgcSimulatedRayCaster(igc, gimg, nint)
            obs = s.read_double(0, 0, s.number_line, s.number_sample)
            report(
                f"IgcSimulatedRayCaster {name} steps {nint}",
                obs,
                ll,
                should[: obs.shape[0]],
            )


def check_reprojected(igc, lat, lon):
    """MapReprojectedImage: a map image put on another map."""
    base = igc.cover(geocal.cib01_mapinfo(0.5))
    gimg = map_image(base)
    nx, ny = base.number_x_pixel, base.number_y_pixel
    for name, mi in (
        ("the same map", base),
        ("a subset", base.subset(10, 20, 100, 120)),
        ("moved 0.3 pixel", base.subset(10.3, 20.3, 100, 120)),
        ("1 m", base.scale(2, 2)),
        ("0.25 m", base.scale(0.5, 0.5).subset(50, 50, 300, 300)),
        ("wider than the image", base.subset(-10, -10, nx + 20, ny + 20)),
    ):
        la, lo = map_latlon(mi)
        g00 = base.ground_coordinate(0, 0)
        g11 = base.ground_coordinate(nx - 1, ny - 1)
        should = (
            (la <= g00.latitude)
            & (la >= g11.latitude)
            & (lo >= g00.longitude)
            & (lo <= g11.longitude)
        )
        for avg in ((-1, -1), (1, 1)):
            try:
                r = geocal.MapReprojectedImage(gimg, mi, *avg)
                obs = r.read_double(0, 0, r.number_line, r.number_sample)
            except Exception as e:  # noqa: BLE001  every exception is a result
                print(
                    f"MapReprojectedImage {name} avg {avg}: {type(e).__name__}: {str(e).splitlines()[-1][:120]}"
                )
                continue
            report(
                f"MapReprojectedImage {name} avg {avg}",
                obs,
                lambda dl, ds, mi=mi: map_latlon(mi, dl, ds),
                should,
            )


def check_resampler(igc, lat, lon):
    """Resampler: a swath with a latitude and longitude per pixel put on a map."""
    base = igc.cover(geocal.cib01_mapinfo(0.5))
    data = SC.value(lat, lon)
    for name, mi in (
        ("0.5 m", base),
        ("1 m", base.scale(2, 2)),
        ("2 m", base.scale(4, 4)),
    ):
        should = inside_image(igc, mi)
        for nsub in (1, 2, 4):
            try:
                r = geocal.Resampler.create_from_lat_lon(lat, lon, mi, nsub)
                d = data[
                    r.swath_line_start : r.swath_line_start + r.swath_number_line,
                    r.swath_sample_start : r.swath_sample_start + r.swath_number_sample,
                ]
                obs = r.resample_field(d, 1.0, False, 0.0)
            except Exception as e:  # noqa: BLE001
                print(
                    f"Resampler {name} sub pixels {nsub}: {type(e).__name__}: {str(e).splitlines()[-1][:150]}"
                )
                continue
            report(
                f"Resampler {name} sub pixels {nsub}",
                obs,
                lambda dl, ds, mi=mi: map_latlon(mi, dl, ds),
                should,
                edge=2,
            )


def check_ray_caster(igc, lat, lon):
    """IgcRayCaster against ground_coordinate, and the ray caster projection."""
    for nint, res in ((1, 100), (2, 100), (1, 0.25)):
        rc = geocal.IgcRayCaster(igc, 1, 0, -1, nint, res)
        worst, n, shape = 0.0, 0, None
        ln = 0
        while not rc.last_position:
            p = rc.next_position()
            shape = p.shape
            ln = rc.current_position
            nsl, nss = p.shape[2], p.shape[3]
            for sm in (0, 100, 255):
                for a in range(nsl):
                    for b in range(nss):
                        ic = geocal.ImageCoordinate(
                            ln + (a + 0.5) / nsl - 0.5, sm + (b + 0.5) / nss - 0.5
                        )
                        g = igc.ground_coordinate(ic)
                        e = geocal.Ecr(g)
                        d = np.linalg.norm(p[0, sm, a, b, 0, :] - np.array(e.position))
                        worst = max(worst, d)
                        n += 1
        print(
            f"IgcRayCaster steps {nint} resolution {res}: {n} sub pixel positions, array {shape},"
            f" largest distance from ground_coordinate of the sub pixel centre {worst:.3f} m"
            + ("  WRONG" if worst > 0.1 else "")
        )
    igc.image = image_of(SC.value(lat, lon))
    base = igc.cover(geocal.cib01_mapinfo(0.5))
    for name, mi in (("0.5 m", base), ("1 m", base.scale(2, 2))):
        f = f"rc_{name.replace(' ', '').replace('.', '_')}.img"
        for x in (f, f + ".aux.xml"):
            if os.path.exists(x):
                os.remove(x)
        try:
            geocal.ray_caster_project(f, igc, mi)
            obs = geocal.GdalRasterImage(f).read_double(
                0, 0, mi.number_y_pixel, mi.number_x_pixel
            )
        except Exception as e:  # noqa: BLE001
            print(
                f"ray_caster_project {name}: {type(e).__name__}: {str(e).splitlines()[-1][:150]}"
            )
            continue
        report(
            f"ray_caster_project {name}",
            obs,
            lambda dl, ds, mi=mi: map_latlon(mi, dl, ds),
            inside_image(igc, mi),
            edge=2,
        )


CHECKS = {
    "map_projected": check_map_projected,
    "simulated": check_simulated,
    "reprojected": check_reprojected,
    "resampler": check_resampler,
    "ray_caster": check_ray_caster,
}

if __name__ == "__main__":
    igc = relief_igc() if os.environ.get("BH_RELIEF") else make_igc()
    lat, lon = raw_latlon(igc)
    print(
        f"raw image {igc.number_line} x {igc.number_sample}, {igc.resolution_meter():.3f} m;"
        f" scene standard deviation {SC.value(lat, lon).std():.0f}"
    )
    for nm in sys.argv[1:] or list(CHECKS):
        print(f"== {nm}", flush=True)
        try:
            CHECKS[nm](igc, lat, lon)
        except Exception as e:  # noqa: BLE001
            import traceback

            traceback.print_exc()
            print(f"   the check stopped: {type(e).__name__}")

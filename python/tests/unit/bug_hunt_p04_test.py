# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P4: edges and pixel
# conventions (D2: pixel i covers [i - 0.5, i + 0.5); a point read is valid at
# every centre 0 to n - 1; an area covers -0.5 to n - 0.5): findings 60, 95, 100,
# 96, 58, 119, 156, 122 (D2b: corners at the centres of the corner pixels), 90,
# 123, 102 (K4 and K7), 61, 63, 101 (D7c: raise), 48, 133, 120, 174, 171. Each
# test is a strict xfail until the fix of its finding removes the mark, in the
# same commit. The finder's programs are in script/bug_hunt/findings and
# script/bug_hunt/candidates.
import math

import numpy as np
import pytest

import geocal
from geocal import (
    AttCsattb,
    CcorrMatcher,
    GdalRasterImage,
    Geodetic,
    GeodeticConverter,
    GroundMaskImage,
    ImageCoordinate,
    KeplerOrbit,
    MapInfo,
    MapReprojectedImage,
    MemoryDem,
    MemoryRasterImage,
    OgrCoordinate,
    PosCsephb,
    SimpleDatum,
    Time,
)

TM = Time.parse_time("2015-02-03T10:00:00Z")

# --- 60: interpolate and the resamplers at the last centre ---


def sevens(n=10):
    mi = MapInfo(GeodeticConverter(), -118.0, 35.0, -117.9, 34.9, n, n)
    m = MemoryRasterImage(mi)
    m.write(0, 0, np.full((n, n), 7, dtype=np.int32))
    return m, mi


@pytest.mark.xfail(
    strict=True, reason="finding 60: interpolate refuses the last pixel centre"
)
def test_f60_interpolate_last_centre():
    m, _ = sevens()
    assert m.interpolate(9.0, 9.0) == pytest.approx(7.0)
    assert m.interpolate(0.0, 9.0) == pytest.approx(7.0)
    assert m.interpolate(9.0, 0.0) == pytest.approx(7.0)


@pytest.mark.xfail(
    strict=True,
    reason="finding 60: MapReprojectedImage onto its own map loses the edges",
)
def test_f60_map_reprojected_onto_own_map():
    m, mi = sevens()
    d = np.array(MapReprojectedImage(m, mi).read_double(0, 0, 10, 10))
    assert np.all(d == 7)


@pytest.mark.xfail(
    strict=True,
    reason="finding 60: MapReprojectedImage at twice the resolution loses the border",
)
def test_f60_map_reprojected_double_resolution():
    # The outer half of an edge pixel is inside the image (D2)
    m, _ = sevens()
    mi2 = MapInfo(GeodeticConverter(), -118.0, 35.0, -117.9, 34.9, 20, 20)
    d = np.array(MapReprojectedImage(m, mi2).read_double(0, 0, 20, 20))
    assert np.all(d == 7)


# --- 95: DemMapInfo gradient at the last row and column ---

NX, NY = 12, 10


def plane_dem(error=True):
    mi = MapInfo(GeodeticConverter(), 10.0, 20.0, 10.012, 19.99, NX, NY)
    yy, xx = np.mgrid[0:NY, 0:NX].astype(float)
    d = MemoryDem(SimpleDatum(), mi, error)
    d.elevation_data = 10.0 * xx + 7.0 * yy
    return d, mi


@pytest.mark.xfail(
    strict=True, reason="finding 95: gradient is half the slope one in from the end"
)
def test_f95_gradient_second_to_last_column_and_row():
    d, _ = plane_dem()
    gx, gy = d.gradient(5, 5)
    ratio_x = d.gradient(5, NX - 2)[0] / gx
    ratio_y = d.gradient(NY - 2, 5)[1] / gy
    assert ratio_x == pytest.approx(1.0, abs=1e-6)
    assert ratio_y == pytest.approx(1.0, abs=1e-6)


@pytest.mark.xfail(
    strict=True, reason="finding 95: gradient at the last column and row is refused"
)
def test_f95_gradient_last_column_and_row():
    d, _ = plane_dem()
    # The same one sided handling as the first column and row
    g_first = d.gradient(5, 0)[0]
    g_last = d.gradient(5, NX - 1)[0]
    assert g_last == pytest.approx(g_first, rel=1e-6)
    g_first = d.gradient(0, 5)[1]
    g_last = d.gradient(NY - 1, 5)[1]
    assert g_last == pytest.approx(g_first, rel=1e-6)


@pytest.mark.xfail(
    strict=True, reason="finding 95: the height at the edge centres is refused"
)
def test_f95_height_at_edge_centres():
    # A point read is valid at every centre, 0 to n - 1 (D2): the first and last
    # rows (and columns) raise now
    d, mi = plane_dem()
    for y in range(NY):
        for x in (0, NX - 1):
            gc = mi.ground_coordinate(float(x), float(y))
            assert d.height_reference_surface(gc) == pytest.approx(
                10.0 * x + 7.0 * y, abs=1e-6
            )
    for x in range(NX):
        for y in (0, NY - 1):
            gc = mi.ground_coordinate(float(x), float(y))
            assert d.height_reference_surface(gc) == pytest.approx(
                10.0 * x + 7.0 * y, abs=1e-6
            )


# --- 96: slope_and_aspect interpolates the vector, not the angle ---


def circular_diff(a, b):
    return abs((a - b + 180.0) % 360.0 - 180.0)


@pytest.mark.xfail(
    strict=True, reason="finding 96: the aspect is interpolated through south"
)
def test_f96_aspect_across_north():
    mi = MapInfo(GeodeticConverter(), 10.0, 20.0, 10.012, 19.99, NX, NY)
    yy, xx = np.mgrid[0:NY, 0:NX].astype(float)
    # A ridge running north-south, falling to the north; crest at x = 5.5
    d = MemoryDem(SimpleDatum(), mi, True)
    d.elevation_data = -100.0 * np.abs(xx - 5.5) + 9.0 * yy
    assert circular_diff(d.aspect(5, 5), d.aspect(5, 6)) > 100  # either side
    _, a = d.slope_and_aspect(mi.ground_coordinate(5.5, 5.0))
    assert circular_diff(a, 0.0) < 1.0


# --- 100: GroundMaskImage at the edges ---


def all_masked_image(n=10):
    mi = MapInfo(GeodeticConverter(), 10.0, 20.0, 10.01, 19.99, n, n)
    img = MemoryRasterImage(mi)
    img.write(0, 0, np.zeros((n, n), dtype=np.int32))
    return img, mi


@pytest.mark.xfail(
    strict=True, reason="finding 100: GroundMaskImage doesn't mask the border"
)
# (0.3 and 8.0 are right today)
@pytest.mark.parametrize("c", [-0.3, 0.0, 9.0, 9.3])
def test_f100_mask_at_edges(c):
    img, mi = all_masked_image()
    m = GroundMaskImage(img, 0)
    assert m.mask(mi.ground_coordinate(c, c))  # inside: -0.5 <= c < 9.5


@pytest.mark.xfail(
    strict=True, reason="finding 100: region_masked over the border pixels is False"
)
def test_f100_region_masked_at_edges():
    img, mi = all_masked_image()
    n = 10
    m = GroundMaskImage(img, 0)
    assert m.region_masked(mi.ground_coordinate(0, 0), mi.ground_coordinate(1, 1))
    assert m.region_masked(
        mi.ground_coordinate(n - 2, n - 2), mi.ground_coordinate(n - 1, n - 1)
    )


# --- 58: intersection and map_union with another pixel size ---


@pytest.mark.xfail(
    strict=True, reason="finding 58: intersection a pixel off for a coarser map"
)
def test_f58_intersection_half_resolution():
    a = MapInfo(GeodeticConverter(), -118.0, 35.0, -117.0, 34.0, 100, 100)
    b = MapInfo(GeodeticConverter(), -118.0, 35.0, -117.0, 34.0, 50, 50)
    i = a.intersection(b)
    assert (i.number_x_pixel, i.number_y_pixel) == (100, 100)
    assert i.ulc_x == pytest.approx(-118.0)
    assert i.ulc_y == pytest.approx(35.0)


@pytest.mark.xfail(
    strict=True, reason="finding 58: map_union a pixel off for a coarser map"
)
def test_f58_map_union_half_resolution():
    a = MapInfo(GeodeticConverter(), -118.0, 35.0, -117.0, 34.0, 100, 100)
    b = MapInfo(GeodeticConverter(), -118.0, 35.0, -117.0, 34.0, 50, 50)
    u = a.map_union(b)
    assert (u.number_x_pixel, u.number_y_pixel) == (100, 100)
    assert u.ulc_x == pytest.approx(-118.0)
    assert u.ulc_y == pytest.approx(35.0)


# --- 119: MagnifyReplicate and MagnifyBilinear leave the input's map alone ---

NL, NS = 11, 13


def raw_image():
    mi = MapInfo(GeodeticConverter(), 10.0, 20.0, 10.013, 19.989, NS, NL)
    raw = MemoryRasterImage(mi)
    ln, sm = np.meshgrid(np.arange(NL), np.arange(NS), indexing="ij")
    raw.write(0, 0, (ln * 100 + sm).astype(np.int32))
    return raw, mi


@pytest.mark.xfail(
    strict=True, reason="finding 119: MagnifyReplicate changes its input's map"
)
def test_f119_magnify_replicate_keeps_input_map():
    raw, mi = raw_image()
    t0 = np.array(mi.transform, copy=True)
    geocal.MagnifyReplicate(raw, 2)
    assert np.array_equal(raw.map_info.transform, t0)


@pytest.mark.xfail(
    strict=True, reason="finding 119: MagnifyBilinear changes its input's map"
)
def test_f119_magnify_bilinear_keeps_input_map():
    raw, mi = raw_image()
    t0 = np.array(mi.transform, copy=True)
    geocal.MagnifyBilinear(raw, 2)
    assert np.array_equal(raw.map_info.transform, t0)


@pytest.mark.xfail(
    strict=True, reason="finding 119: MagnifyReplicate's own map is off by a part"
)
@pytest.mark.parametrize("m", [2, 4])
def test_f119_magnify_replicate_own_map(m):
    raw, _ = raw_image()
    _, mi0 = raw_image()  # the same map, a separate object
    img = geocal.MagnifyReplicate(raw, m)
    # Pixel k copies raw pixel k // m, so its centre is at raw (k + 0.5) / m - 0.5
    x, y = mi0.coordinate(img.map_info.ground_coordinate(0, 0))
    assert y == pytest.approx(0.5 / m - 0.5, abs=1e-6)
    assert x == pytest.approx(0.5 / m - 0.5, abs=1e-6)


# --- 156: Ipi.image_coordinate at the sample edges ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 156: Ipi.image_coordinate pixel edges shifted half a pixel",
)
def test_f156_ipi_image_coordinate_sample_edges():
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        100,
        2e-3,
        2e-3,
        700.0,
        geocal.FrameCoordinate(0, 50),
    )
    tt = geocal.ConstantSpacingTimeTable(TM, TM + 1.0, 3e-4)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)

    def ok(s):
        gc = igc.ground_coordinate(ImageCoordinate(500, s))
        return ipi.image_coordinate(gc)[1]

    # Pixel 0 covers -0.5 to 0.5, the last pixel 99 covers 98.5 to 99.5
    for s in (-0.4, 0.0, 0.3, 98.7, 99.4):
        assert ok(s), f"sample {s} is inside"
    for s in (-0.6, 99.6):
        assert not ok(s), f"sample {s} is outside"


# --- 122: NITF corners written and read at the same place (D2b) ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 122: NITF corners written at outer corners, read as centres",
)
def test_f122_nitf_corner_round_trip():
    nl, ns = 20, 30
    rpc = geocal.Rpc()
    rpc.rpc_type = geocal.Rpc.RPC_B
    rpc.line_offset, rpc.line_scale = 10, 10
    rpc.sample_offset, rpc.sample_scale = 15, 15
    rpc.latitude_offset, rpc.latitude_scale = 20.0, 0.01
    rpc.longitude_offset, rpc.longitude_scale = 10.0, 0.015
    rpc.height_offset, rpc.height_scale = 0, 100
    den = [0.0] * 20
    den[0] = 1.0
    ln_num = [0.0] * 20
    ln_num[2] = -1.0  # line from latitude
    sm_num = [0.0] * 20
    sm_num[1] = 1.0  # sample from longitude
    rpc.line_numerator, rpc.line_denominator = ln_num, den
    rpc.sample_numerator, rpc.sample_denominator = sm_num, den
    f = GdalRasterImage("", "MEM", nl, ns, 1, GdalRasterImage.Byte)
    f.set_rpc(rpc)
    mi = f.map_info_from_nitf_corner()
    dem = geocal.SimpleDem(0)
    worst = 0.0
    for ln, sm in ((0, 0), (0, ns - 1), (nl - 1, 0), (nl - 1, ns - 1)):
        g = rpc.ground_coordinate(ImageCoordinate(ln, sm), dem)
        m = mi.ground_coordinate(sm, ln)
        worst = max(
            worst,
            abs(m.latitude - g.latitude) / 0.001,
            abs(m.longitude - g.longitude) / 0.001,
        )
    assert worst < 0.01, f"largest difference {worst:.3f} pixel"


# --- 90: CcorrMatcher's search range and fractional reference location ---


def shifted_pair(dl, ds, size=200):
    rng = np.random.default_rng(1)
    base = rng.integers(0, 2000, size=(size, size))
    ref = MemoryRasterImage(size, size)
    new = MemoryRasterImage(size, size)
    ref.write(0, 0, base.astype(np.int32))
    new.write(0, 0, np.roll(base, (dl, ds), axis=(0, 1)).astype(np.int32))
    return ref, new


@pytest.mark.xfail(
    strict=True, reason="finding 90: CcorrMatcher never tries the last search offset"
)
@pytest.mark.parametrize("dl,ds", [(0, 14), (14, 0)])
def test_f90_ccorr_matcher_search_range(dl, ds):
    # The default search is 14 pixels either side of the guess (the other
    # two sides, -14, are right today)
    ref, new = shifted_pair(dl, ds)
    ic, _, _, ok, diag = CcorrMatcher().match(
        ref, new, ImageCoordinate(100, 100), ImageCoordinate(100, 100)
    )
    assert ok, diag
    assert ic.line == pytest.approx(100 + dl, abs=0.5)
    assert ic.sample == pytest.approx(100 + ds, abs=0.5)


@pytest.mark.xfail(
    strict=True, reason="finding 90: CcorrMatcher truncates the reference location"
)
def test_f90_ccorr_matcher_fractional_reference_location():
    ref, new = shifted_pair(2, 3)
    ic, _, _, ok, diag = CcorrMatcher().match(
        ref, new, ImageCoordinate(100.7, 100.7), ImageCoordinate(103, 103)
    )
    assert ok, diag
    # The result is at the fractional place (or reports its offset in the sigma)
    assert abs(ic.line - 102.7) < 0.3
    assert abs(ic.sample - 103.7) < 0.3


# --- 123: RayCasterResampler with Start_sample not 0 ---


def ray_caster_igc(ns=256):
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        ns,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, ns / 2),
    )
    td = 7.5e-5
    tt = geocal.ConstantSpacingTimeTable(TM, TM + td * 256, td)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    nl = tt.max_line + 1
    igc = geocal.IpiImageGroundConnection(
        ipi, geocal.SimpleDem(100.0), MemoryRasterImage(nl, ns), "truth"
    )
    img = MemoryRasterImage(nl, ns)
    img.write(0, 0, np.tile(np.arange(ns) * 10, (nl, 1)).astype(np.int32))
    igc.image = img
    return igc


@pytest.mark.xfail(
    strict=True, reason="finding 123: RayCasterResampler ignores Start_sample"
)
@pytest.mark.parametrize("which", ["final_rad_step", "final_rad_step_double"])
def test_f123_ray_caster_resampler_start_sample(which):
    igc = ray_caster_igc()
    nl = igc.number_line
    mi = igc.cover(geocal.cib01_mapinfo(1.0))
    start, num = 100, 50
    rc = geocal.IgcRayCaster(igc, 1, 0, -1, 1, 1.0, 10e3, start, num)
    rs = geocal.RayCasterResampler(rc, mi)
    cast = np.zeros(
        (nl, rc.shape(1), rc.shape(2), rc.shape(3), rc.shape(4), 2), np.int32
    )
    rs.ray_cast_step(cast)
    dt = np.int32 if which == "final_rad_step" else np.float64
    rad = np.zeros((mi.number_y_pixel, mi.number_x_pixel), dt)
    cnt = np.zeros(rad.shape, np.int32)
    getattr(rs, which)(igc.image, cast, rad, cnt)
    diff = []
    for y, x in zip(*np.nonzero(cnt)):
        try:
            ic = igc.image_coordinate(mi.ground_coordinate(float(x), float(y)))
        except RuntimeError:
            continue
        diff.append(rad[y, x] / 10.0 - ic.sample)
    assert len(diff) > 100
    # The value is the radiance of the sample that sees the point (10 * sample)
    assert abs(np.mean(diff)) < 2


# --- 102: K4 (QuickBirdTimeTable edges) and K7 (the resampler at a half pixel) ---


@pytest.mark.xfail(
    strict=True, reason="finding 102 (K4): QuickBirdTimeTable.time refuses line -0.3"
)
def test_f102_quickbird_time_table_first_pixel(unit_test_data):
    qb = geocal.QuickBirdTimeTable(
        str(unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001.IMD")
    )
    # Pixel 0 covers lines -0.5 to 0.5: a time is given for line -0.3
    t, _ = qb.time(ImageCoordinate(-0.3, 10))
    t0, _ = qb.time(ImageCoordinate(0.0, 10))
    dt = (qb.max_time - qb.min_time) / (qb.max_line - qb.min_line)
    assert t - t0 == pytest.approx(-0.3 * dt, abs=1e-9)


@pytest.mark.xfail(
    strict=True,
    reason="finding 102 (K7): the Resampler fills where determine_range says outside",
)
@pytest.mark.parametrize("nx,lon0", [(10, -3.0), (9, 9.0)])
def test_f102_resampler_half_pixel_matches_determine_range(nx, lon0):
    mi = MapInfo(GeodeticConverter(), 0.0, 10.0, float(nx), 0.0, nx, 10)
    lon = np.tile(lon0 + np.arange(4.0), (4, 1))
    lat = np.tile((8.5 - np.arange(4.0))[:, None], (1, 4))
    r = geocal.Resampler(lon, lat, mi, 1, True)
    data = 100.0 + np.arange(16.0).reshape(4, 4)
    out = r.resample_field(data, 1.0, False, -1.0)
    filled = np.argwhere(out != -1.0)
    ls, le, ss, se = geocal.Resampler.determine_range(lon, lat, mi, 1)
    # The two rules agree on whether any of the swath is in the map
    assert (len(filled) > 0) == (le >= ls and se >= ss)


# --- 61: to_utm at longitude 180 ---


@pytest.mark.xfail(strict=True, reason="finding 61: to_utm(180) gives zone 0")
def test_f61_to_utm_date_line():
    assert OgrCoordinate.to_utm(Geodetic(10.0, 179.9)).utm_zone == 60
    assert OgrCoordinate.to_utm(Geodetic(10.0, -180.0)).utm_zone == 1
    assert OgrCoordinate.to_utm(Geodetic(10.0, 180.0)).utm_zone == 60


# --- 63: nearest neighbour interpolation of PosCsephb and AttCsattb ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 63: PosCsephb nearest neighbour takes the sample before",
)
def test_f63_pos_csephb_nearest_neighbor():
    pos = np.array([[k * 1000.0, 0.0, 7e6] for k in range(5)])
    p = PosCsephb(pos, TM, 1.0, True, PosCsephb.NEAREST_NEIGHBOR)
    assert np.array(p.pos_vel(TM + 0.9))[0] == pytest.approx(1000.0)
    assert np.array(p.pos_vel(TM + 0.1))[0] == pytest.approx(0.0)
    assert np.array(p.pos_vel(p.max_time))[0] == pytest.approx(4000.0)


@pytest.mark.xfail(
    strict=True,
    reason="finding 63: AttCsattb nearest neighbour takes the sample before",
)
def test_f63_att_csattb_nearest_neighbor():
    orb = KeplerOrbit(TM, TM + 100.0)
    a = AttCsattb(orb, 10.0, AttCsattb.NEAREST_NEIGHBOR, AttCsattb.LAGRANGE_3)
    # 9 s after the sample at 0 s the sample at 10 s is the nearest
    q9 = a.att_q(TM + 9.0)
    q10 = orb.orbit_data(TM + 10.0).sc_to_ci
    q0 = orb.orbit_data(TM).sc_to_ci

    def d(q1, q2):
        a1 = np.array(
            [q1.R_component_1, q1.R_component_2, q1.R_component_3, q1.R_component_4]
        )
        a2 = np.array(
            [q2.R_component_1, q2.R_component_2, q2.R_component_3, q2.R_component_4]
        )
        return 2 * math.acos(min(1.0, abs(float(np.dot(a1, a2)))))

    assert d(q9, q10) < d(q9, q0)
    assert d(q9, q10) < 1e-9


# --- 101: change_to_geodetic360 across 0 raises (D7c) ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 101: change_to_geodetic360 moves half of a map across 0",
)
def test_f101_change_to_geodetic360_across_zero():
    mi = MapInfo(GeodeticConverter(), -10.0, 10.0, 10.0, 0.0, 20, 10)
    with pytest.raises((RuntimeError, ValueError)):
        mi.change_to_geodetic360()


# --- 48, 133: DatumGeoid96 at the date line and the poles ---


@pytest.mark.xfail(
    strict=True, reason="finding 48: DatumGeoid96 has a step at the date line"
)
def test_f48_geoid96_date_line():
    d = geocal.DatumGeoid96()
    for lat in (34.2, 0.0):
        u180 = d.undulation(Geodetic(lat, 180.0))
        um180 = d.undulation(Geodetic(lat, -180.0))
        assert u180 == pytest.approx(um180, abs=1e-6)
        # The grid is continuous across the wrap
        assert d.undulation(Geodetic(lat, 179.99)) == pytest.approx(u180, abs=0.03)
        assert d.undulation(Geodetic(lat, -179.99)) == pytest.approx(u180, abs=0.03)


@pytest.mark.xfail(
    strict=True, reason="finding 133: DatumGeoid96 raises within 0.024 degree of a pole"
)
@pytest.mark.parametrize(
    "lat,expect", [(90, 13.61), (89.99, 13.61), (-90, -29.53), (-89.99, -29.53)]
)
def test_f133_geoid96_poles(lat, expect):
    d = geocal.DatumGeoid96()
    assert d.undulation(Geodetic(lat, 10.0)) == pytest.approx(expect, abs=0.3)


# --- 120: overview(n) has its own map ---


@pytest.mark.xfail(
    strict=True, reason="finding 120: overview(n) has the full resolution map"
)
def test_f120_overview_map(isolated_dir):
    gdal = pytest.importorskip("osgeo.gdal")
    nl, ns = 400, 600
    mi = MapInfo(GeodeticConverter(), 10.0, 20.0, 10.6, 19.6, ns, nl)
    f = GdalRasterImage("f120.tif", "GTiff", mi, 1, GdalRasterImage.Int16)
    ln, sm = np.meshgrid(np.arange(nl), np.arange(ns), indexing="ij")
    f.write(0, 0, (ln + sm).astype(np.int32))
    f.close()
    ds = gdal.Open("f120.tif", gdal.GA_Update)
    ds.BuildOverviews("AVERAGE", [2, 4])
    ds = None
    img = GdalRasterImage("f120.tif")
    for n in (200, 100):
        ov = img.overview(n)
        fac = img.number_sample // ov.number_sample
        assert fac in (2, 4)
        k, j = ov.number_line - 1, ov.number_sample - 1
        t = img.ground_coordinate(
            ImageCoordinate((k + 0.5) * fac - 0.5, (j + 0.5) * fac - 0.5)
        )
        g = ov.ground_coordinate(ImageCoordinate(k, j))
        assert g.latitude == pytest.approx(t.latitude, abs=1e-9)
        assert g.longitude == pytest.approx(t.longitude, abs=1e-9)


# --- 174: footprint_geometry is the image's corners ---


def envelope(g):
    e = g.GetEnvelope()  # minx, maxx, miny, maxy
    return np.array(e)


@pytest.mark.xfail(
    strict=True,
    reason="finding 174: RasterImage.footprint_geometry is half a pixel off",
)
def test_f174_raster_image_footprint():
    mi = MapInfo(GeodeticConverter(), 10, 20, 11, 19, 10, 10)
    img = MemoryRasterImage(mi)
    assert np.allclose(envelope(img.footprint_geometry()), [10, 11, 19, 20], atol=1e-9)


@pytest.mark.xfail(
    strict=True,
    reason="finding 174: ImageGroundConnection.footprint_geometry is half a pixel off",
)
def test_f174_igc_footprint():
    mi = MapInfo(GeodeticConverter(), 10, 20, 11, 19, 10, 10)
    igc = geocal.MapInfoImageGroundConnection(MemoryRasterImage(mi), geocal.SimpleDem())
    assert np.allclose(envelope(igc.footprint_geometry()), [10, 11, 19, 20], atol=1e-9)


@pytest.mark.xfail(
    strict=True,
    reason="finding 174: footprint_geometry of a connection with no image raises",
)
def test_f174_igc_without_image_footprint():
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, 128),
    )
    tt = geocal.ConstantSpacingTimeTable(TM, TM + 7.5e-5 * 256, 7.5e-5)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
    e = envelope(igc.footprint_geometry())
    assert np.all(np.isfinite(e))
    assert e[1] > e[0] and e[3] > e[2]


# --- 171: OrbitDes Lagrange windows shift at the ends ---


@pytest.mark.xfail(
    strict=True,
    reason="finding 171: Lagrange interpolation clips its window at the ends",
)
def test_f171_pos_csephb_lagrange_ends():
    orb = KeplerOrbit(TM, TM + 600)
    p = PosCsephb(orb, 10.0, PosCsephb.LAGRANGE, PosCsephb.LAGRANGE_3)

    def err(t0):
        e = 0.0
        for f in np.linspace(0.05, 0.95, 19):
            tm = TM + t0 + f * 10.0
            pv = np.array(p.pos_vel(tm))
            e = max(
                e,
                float(
                    np.linalg.norm(
                        pv[:3] - np.array(orb.orbit_data(tm).position_ci.position)
                    )
                ),
            )
        return e

    assert err(300.0) < 0.01  # the middle is right (the control)
    assert err(0.0) < 0.02
    assert err(590.0) < 0.02

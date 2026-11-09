import numpy as np
import pytest
from fixtures.require_check import require_serialize, require_vicar
from fixtures.run_bin_program import run_bin

import geocal

NLINE = 100
RES_DEG = 0.002


def make_igc():
    """Small pushbroom IGC with a image that is a ramp in the sample
    direction, so projecting it gives something we can recognize."""
    tmin = geocal.Time.parse_time("2003-01-01T11:00:00Z")
    tmax = tmin + (NLINE - 1) * 40.8e-3
    cam = geocal.SimpleCamera(
        58 * geocal.deg_to_rad,
        -2.7 * geocal.deg_to_rad,
        0,
        123.8e-3,
        18e-6,
        21e-6,
        1,
        10,
    )
    tt = geocal.ConstantSpacingTimeTable(tmin, tmax)
    ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tmin, tmax, tt)
    img = geocal.MemoryRasterImage(NLINE, cam.number_sample(0), 0)
    img.write(0, 0, np.tile(np.arange(10, dtype=np.int32) * 10 + 5, (NLINE, 1)))
    return geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), img)


def make_map_info(igc):
    lons = []
    lats = []
    for ln in (0, NLINE - 1):
        for s in (0, 9):
            g = igc.ground_coordinate(geocal.ImageCoordinate(ln, s))
            lons.append(g.longitude)
            lats.append(g.latitude)
    m = 10 * RES_DEG
    ulx, uly = min(lons) - m, max(lats) + m
    lrx, lry = max(lons) + m, min(lats) - m
    nx = int(np.ceil((lrx - ulx) / RES_DEG))
    ny = int(np.ceil((uly - lry) / RES_DEG))
    return geocal.MapInfo(
        geocal.GeodeticConverter(),
        ulx,
        uly,
        ulx + nx * RES_DEG,
        uly - ny * RES_DEG,
        nx,
        ny,
    )


@pytest.fixture
def raycast_data(isolated_dir):
    igc = make_igc()
    mi = make_map_info(igc)
    geocal.write_shelve("sqlite_shelf.db:igc", igc)
    geocal.write_shelve("sqlite_shelf.db:mi", mi)
    return igc, mi


def check_projection(fname, igc, mi, shape=None):
    """The ramp image is 5 to 95, so the resampled values are in this range,
    and the value at a location is that of its sample in the image"""
    res = np.asarray(geocal.mmap_file(fname))
    if shape is None:
        shape = (mi.number_y_pixel, mi.number_x_pixel)
    assert res.shape == shape
    nonzero = res != 0
    # Most of the swath is imaged, we have margin around it.
    assert nonzero.sum() > 0.2 * res.size
    assert nonzero.sum() < res.size
    assert res[nonzero].min() >= 5 - 1e-6
    assert res[nonzero].max() <= 95 + 1e-6
    # Check pixels across the swath
    for s in (1, 4, 8):
        g = igc.ground_coordinate(geocal.ImageCoordinate(NLINE // 2, s))
        x, y = mi.coordinate(geocal.Geodetic(g.latitude, g.longitude))
        v = res[int(round(y)), int(round(x))]
        assert abs(float(v) - (s * 10 + 5)) <= 25
    return res


@require_serialize
@require_vicar
def test_igc_raycast_project(raycast_data):
    igc, mi = raycast_data
    run_bin(
        "igc_raycast_project",
        "--map-info=sqlite_shelf.db:mi",
        "sqlite_shelf.db:igc",
        "out.img",
    )
    check_projection("out.img", igc, mi)


@require_serialize
@require_vicar
def test_igc_raycast_project_options(raycast_data):
    """Other data type, subpixels, multiple processes and tile size"""
    igc, mi = raycast_data
    run_bin(
        "igc_raycast_project",
        "--map-info=sqlite_shelf.db:mi",
        "--vicar-type=REAL",
        "--number-sub-line=2",
        "--number-sub-sample=2",
        "--number-process=2",
        "--process-number-line=50",
        "--verbose",
        "sqlite_shelf.db:igc",
        "out.img",
    )
    res = check_projection("out.img", igc, mi)
    assert res.dtype == np.float32
    # Float output is an average, it isn't generally an integer
    assert np.any(res[res != 0] != np.round(res[res != 0]))


@require_serialize
@require_vicar
def test_igc_raycast_project_default_map(raycast_data):
    """Without a map info we cover the igc on the CIB-01 grid"""
    igc, _ = raycast_data
    run_bin(
        "igc_raycast_project",
        "--resolution=200",
        "sqlite_shelf.db:igc",
        "out.img",
    )
    out = geocal.VicarLiteRasterImage("out.img")
    assert out.map_info.resolution_meter == pytest.approx(200, rel=0.02)
    # All the corners of the igc are inside the projected area
    for ln in (0, NLINE - 1):
        for s in (0, 9):
            pt = out.coordinate(igc.ground_coordinate(geocal.ImageCoordinate(ln, s)))
            assert 0 <= pt.line < out.number_line
            assert 0 <= pt.sample < out.number_sample
    res = check_projection(
        "out.img", igc, out.map_info, shape=(out.number_line, out.number_sample)
    )
    # The swath is tilted relative to the map, so only part is filled
    assert (res != 0).sum() > 0.25 * res.size


@require_serialize
def test_igc_raycast_project_bad_type(raycast_data):
    r = run_bin(
        "igc_raycast_project",
        "--map-info=sqlite_shelf.db:mi",
        "--vicar-type=BOGUS",
        "sqlite_shelf.db:igc",
        "out.img",
        check=False,
    )
    assert r.returncode != 0
    assert "Unknown vicar type" in r.stderr

import numpy as np
import pytest
from fixtures.require_check import require_vicar

from geocal import (
    ConstantSpacingTimeTable,
    Geodetic,
    GeodeticConverter,
    ImageCoordinate,
    Ipi,
    IpiImageGroundConnection,
    KeplerOrbit,
    MapInfo,
    MemoryRasterImage,
    SimpleCamera,
    SimpleDem,
    ThreadPool,
    Time,
    deg_to_rad,
    mmap_file,
    ray_caster_project,
)

NLINE = 100
RES_DEG = 0.002


def make_igc():
    tmin = Time.parse_time("2003-01-01T11:00:00Z")
    tmax = tmin + (NLINE - 1) * 40.8e-3
    orb = KeplerOrbit()
    cam = SimpleCamera(
        58 * deg_to_rad,
        -2.7 * deg_to_rad,
        0,
        123.8e-3,
        18e-6,
        21e-6,
        1,
        10,
    )
    tt = ConstantSpacingTimeTable(tmin, tmax)
    ipi = Ipi(orb, cam, 0, tmin, tmax, tt)
    img = MemoryRasterImage(NLINE, cam.number_sample(0), 0)
    # Image is a simple ramp in the sample direction, so projecting it
    # gives something we can recognize.
    img.write(
        0,
        0,
        np.tile(np.arange(10, dtype=np.int32) * 10 + 5, (NLINE, 1)),
    )
    return IpiImageGroundConnection(ipi, SimpleDem(), img)


def make_map_info(igc):
    lons = []
    lats = []
    for ln in (0, NLINE - 1):
        for s in (0, 9):
            g = igc.ground_coordinate(ImageCoordinate(ln, s))
            lons.append(g.longitude)
            lats.append(g.latitude)
    m = 10 * RES_DEG
    ulx, uly = min(lons) - m, max(lats) + m
    lrx, lry = max(lons) + m, min(lats) - m
    nx = int(np.ceil((lrx - ulx) / RES_DEG))
    ny = int(np.ceil((uly - lry) / RES_DEG))
    return MapInfo(
        GeodeticConverter(), ulx, uly, ulx + nx * RES_DEG, uly - ny * RES_DEG, nx, ny
    )


class SerialPool:
    """Stand in for multiprocessing.Pool, runs in this process."""

    def map(self, f, it):
        return [f(i) for i in it]


@pytest.fixture(scope="module")
def igc_mi():
    igc = make_igc()
    return igc, make_map_info(igc)


def check_projection(fname, igc, mi, dtype):
    res = mmap_file(fname)
    assert res.shape == (mi.number_y_pixel, mi.number_x_pixel)
    nonzero = res != 0
    # Most of the swath is imaged, we have margin around it.
    assert nonzero.sum() > 1000
    assert nonzero.sum() < res.size
    # Image data is in the range 5..95, so the projection should be too (the
    # resampling average only uses values from the image).
    assert res[nonzero].min() >= 5 - 1e-6
    assert res[nonzero].max() <= 95 + 1e-6
    # A pixel at the image center maps to the right place and has a value
    # near the corresponding image value
    s = 4
    ln = NLINE // 2
    g = igc.ground_coordinate(ImageCoordinate(ln, s))
    x, y = mi.coordinate(Geodetic(g.latitude, g.longitude))
    v = res[int(round(y)), int(round(x))]
    assert abs(float(v) - (s * 10 + 5)) <= 25
    return res


@require_vicar
@pytest.mark.parametrize("dtype", [np.int16, np.float32])
def test_ray_caster_project_memory(isolated_dir, igc_mi, dtype):
    igc, mi = igc_mi
    ray_caster_project("out.img", igc, mi, dtype=dtype)
    check_projection("out.img", igc, mi, dtype)


@require_vicar
def test_ray_caster_project_mmap_and_subpixel(isolated_dir, igc_mi):
    igc, mi = igc_mi
    ray_caster_project("out1.img", igc, mi, mmap_scratch=True)
    ray_caster_project("out2.img", igc, mi, nsub_line=2, nsub_sample=2)
    r1 = check_projection("out1.img", igc, mi, np.int16)
    r2 = check_projection("out2.img", igc, mi, np.int16)
    # Same coverage regardless of the subpixel count, to within edge pixels
    assert abs(int((r1 != 0).sum()) - int((r2 != 0).sum())) < 0.05 * r1.size


@require_vicar
def test_ray_caster_project_pool(isolated_dir, igc_mi):
    igc, mi = igc_mi
    ray_caster_project("out1.img", igc, mi, mmap_scratch=True, nline_process=30)
    ray_caster_project("out2.img", igc, mi, pool=SerialPool(), nline_process=30)
    r1 = mmap_file("out1.img")
    r2 = mmap_file("out2.img")
    assert np.array_equal(np.asarray(r1), np.asarray(r2))


@require_vicar
def test_ray_caster_project_threads(isolated_dir, igc_mi):
    # Cast in parts in geocal's ThreadPool: the same projection as a
    # serial cast, except a ray near a map pixel edge may land one pixel
    # over (each part starts its own intersection guesses).
    igc, mi = igc_mi
    tp = ThreadPool.thread_pool()
    nthread = tp.number_thread
    tp.number_thread = 4
    try:
        nserial = ThreadPool.serial_run_count()
        ray_caster_project("out1.img", igc, mi)
        ray_caster_project("out2.img", igc, mi, number_task=4)
        assert ThreadPool.serial_run_count() == nserial
    finally:
        tp.number_thread = nthread
    r1 = check_projection("out1.img", igc, mi, np.int16)
    r2 = check_projection("out2.img", igc, mi, np.int16)
    assert int((r1 != r2).sum()) <= 0.02 * r1.size

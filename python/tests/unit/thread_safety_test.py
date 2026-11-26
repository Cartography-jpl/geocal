"""The opt-in thread safety marking (Phase 8 step 8.6): a python subclass
of a geocal class is never thread safe, so threaded C++ algorithms given
one run serially and never call python from a worker thread."""

import numpy as np

import geocal
from geocal import (
    Camera,
    GenericObject,
    KeplerOrbit,
    Orbit,
    ThreadPool,
    ThreadSafety,
    Time,
    thread_safety,
    thread_unsafe_reason,
)


class PyCamera(Camera):
    def __init__(self) -> None:
        super().__init__()

    def number_line(self, band: int) -> int:
        return 10

    def number_sample(self, band: int) -> int:
        return 20


class PyOrbit(Orbit):
    def __init__(self) -> None:
        tm = Time.time_j2000(100.0)
        super().__init__(tm, tm + 10)


def test_enum():
    levels = {
        ThreadSafety.NOT_THREAD_SAFE,
        ThreadSafety.COPYABLE,
        ThreadSafety.THREAD_SAFE,
    }
    assert len(levels) == 3


def test_python_subclass_not_thread_safe():
    for obj in (PyCamera(), PyOrbit()):
        assert thread_safety(obj) == ThreadSafety.NOT_THREAD_SAFE
        assert "isn't marked thread safe" in thread_unsafe_reason(obj)


def _safe_orbit(toff: float = 0.0) -> "geocal.OrbitQuaternionList":
    t0 = Time.time_pgs(173357492.32 + toff)
    korb = geocal.KeplerOrbit(t0, t0 + 100)
    return geocal.OrbitQuaternionList(
        [korb.orbit_data(t0 + 10.0 * i) for i in range(11)]
    )


def _safe_camera() -> "geocal.CameraRadialDistortion":
    return geocal.CameraRadialDistortion(
        geocal.Quaternion_double(1, 0, 0, 0),
        np.array([1e-5, 1e-8]),
        1,
        5000,
        7e-3,
        7e-3,
        352.9,
        geocal.FrameCoordinate(0, 2500),
    )


def _marked_objects() -> list[geocal.GenericObject]:
    orb = _safe_orbit()
    t = orb.min_time + 10
    pl = [
        geocal.PiecewiseLinear([t, t + 10, t + 20], np.array([0, 0], dtype=np.int32))
        for _ in range(3)
    ]
    corb = geocal.CombineOrbit()
    corb.add_orbit(_safe_orbit())
    corb.add_orbit(_safe_orbit(200.0))
    ipi = geocal.Ipi(orb, _safe_camera(), 0, orb.min_time, orb.max_time)
    ipi.refraction = geocal.RefractionMsp()
    ogr = geocal.OgrWrapper.from_epsg(32612)
    conv = geocal.OgrCoordinateConverter(ogr)
    t0 = Time.time_pgs(173357492.32)
    korb = KeplerOrbit(t0, t0 + 100)
    img = geocal.MemoryRasterImage(10, 10)
    mb = geocal.RasterImageMultiBandVariable()
    mb.add_raster_image(img)
    od_igc = geocal.OrbitDataImageGroundConnection(
        korb.orbit_data(t0 + 10),
        geocal.SimpleCamera(),
        geocal.SimpleDem(),
        img,
        "test",
        geocal.RefractionMsp(),
        geocal.VelocityAberrationExact(),
    )
    return [
        orb,
        geocal.OrbitQuaternionListOffset(orb, np.array([1.0, 2.0, 3.0])),
        geocal.OrbitOffsetCorrection(orb),
        pl[0],
        geocal.OrbitPiecewiseCorrection(orb, *pl),
        corb,
        geocal.TleOrbit(
            "1 25544U 98067A   08264.51782528 -.00002182  00000-0 -11606-4 0  2927\n"
            "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537"
        ),
        ipi,
        _safe_camera(),
        geocal.GlasGfmCamera(),
        geocal.RefractionMsp(),
        ogr,
        conv,
        geocal.MapInfo(conv, 500000, 4000000, 501000, 3999000, 100, 100),
        # Group 3
        korb,
        korb.orbit_data(t0),
        geocal.SimpleCamera(),
        geocal.QuaternionCamera(
            geocal.Quaternion_double(1, 0, 0, 0),
            100,
            200,
            7e-3,
            8e-3,
            123.8,
            geocal.FrameCoordinate(50, 100),
        ),
        geocal.SimpleDem(),
        geocal.SimpleDatum(),
        img,
        mb,
        geocal.CombinedImageMask(),
        geocal.CombinedGroundMask(),
        geocal.GeodeticConverter(),
        geocal.Geodetic360Converter(),
        geocal.GeodeticRadianConverter(),
        geocal.GeodeticRadian2piConverter(),
        geocal.ConstantSpacingTimeTable(t0, t0 + 10),
        geocal.VelocityAberrationExact(),
        od_igc,
        geocal.ImageGroundConnectionCopy(od_igc),
        geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), img),
    ]


def test_marked_classes():
    # Made from python, so this also checks none of them has become a
    # trampoline type (which is never thread safe).
    for obj in _marked_objects():
        assert thread_safety(obj) == ThreadSafety.THREAD_SAFE, (
            f"{type(obj).__name__}: {thread_unsafe_reason(obj)}"
        )
        assert thread_unsafe_reason(obj) == ""


class _PythonIgc(geocal.ImageGroundConnection):
    """A python subclass, which is never thread safe."""

    def __init__(self) -> None:
        super().__init__(
            geocal.SimpleDem(), geocal.MemoryRasterImage(10, 10), None, "t"
        )


def test_unmarked_member():
    igc = geocal.ImageGroundConnectionCopy(_PythonIgc())
    assert thread_safety(igc) == ThreadSafety.NOT_THREAD_SAFE
    reason = thread_unsafe_reason(igc)
    assert "reached through GeoCal::ImageGroundConnectionCopy ->" in reason


def test_unmarked_class():
    assert thread_safety(_PythonIgc()) == ThreadSafety.NOT_THREAD_SAFE
    assert thread_safety(GenericObject()) == ThreadSafety.NOT_THREAD_SAFE


def test_serial_run_count():
    assert ThreadPool.serial_run_count() >= 0


class _DelegatingIgc(geocal.ImageGroundConnection):
    """A python subclass that does what a C++ IGC does, so a threaded
    algorithm given it should run serially and give the same answer."""

    def __init__(self, igc: geocal.ImageGroundConnection) -> None:
        super().__init__(igc.dem, igc.image, None, "python")
        self.igc = igc

    def image_coordinate(self, gc: geocal.GroundCoordinate) -> geocal.ImageCoordinate:
        return self.igc.image_coordinate(gc)

    def image_coordinate_with_status(
        self, gc: geocal.GroundCoordinate
    ) -> tuple[geocal.ImageCoordinate, bool]:
        return self.igc.image_coordinate_with_status(gc)

    def ground_coordinate_dem(
        self, ic: geocal.ImageCoordinate, dem: geocal.Dem
    ) -> geocal.GroundCoordinate:
        return self.igc.ground_coordinate_dem(ic, dem)


def test_igc_map_projected_parallel():
    # The 8.6 proof: read_double_parallel uses threads for a C++ graph of
    # marked classes, and runs serially (same answer) for a python IGC.
    n = 100
    t0 = Time.time_pgs(173357492.32)
    korb = KeplerOrbit(t0, t0 + 100)
    img = geocal.MemoryRasterImage(n, n)
    for i in range(n):
        for j in range(n):
            img.write(i, j, 3 * i + 2 * j)
    cam = geocal.SimpleCamera(0, 0, 0, 123.8e-3, 18e-6, 18e-6, n, n)
    igc = geocal.OrbitDataImageGroundConnection(
        korb.orbit_data(t0 + 10), cam, geocal.SimpleDem(), img
    )
    c = geocal.Geodetic(igc.ground_coordinate(geocal.ImageCoordinate(n / 2, n / 2)))
    deg = igc.resolution_meter(geocal.ImageCoordinate(n / 2, n / 2)) / 111e3
    nmap = 120
    mi = geocal.MapInfo(
        geocal.GeodeticConverter(),
        c.longitude - nmap / 2 * deg,
        c.latitude + nmap / 2 * deg,
        c.longitude + nmap / 2 * deg,
        c.latitude - nmap / 2 * deg,
        nmap,
        nmap,
    )
    mp = geocal.IgcMapProjected(mi, igc, 3, 1)
    d = mp.read_double(0, 0, nmap, nmap)
    # Four threads, so the serial run count shows which read used them.
    tp = ThreadPool.thread_pool()
    nthread = tp.number_thread
    tp.number_thread = 4
    try:
        nserial = ThreadPool.serial_run_count()
        assert np.array_equal(mp.read_double_parallel(0, 0, nmap, nmap), d)
        assert ThreadPool.serial_run_count() == nserial
        mp_py = geocal.IgcMapProjected(mi, _DelegatingIgc(igc), 3, 1)
        assert np.array_equal(mp_py.read_double_parallel(0, 0, nmap, nmap), d)
        assert ThreadPool.serial_run_count() == nserial + 1
    finally:
        tp.number_thread = nthread

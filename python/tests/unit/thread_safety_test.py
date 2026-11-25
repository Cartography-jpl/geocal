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
    assert ThreadSafety.NOT_THREAD_SAFE != ThreadSafety.THREAD_SAFE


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
    ]


def test_marked_classes():
    # Made from python, so this also checks none of them has become a
    # trampoline type (which is never thread safe).
    for obj in _marked_objects():
        assert thread_safety(obj) == ThreadSafety.THREAD_SAFE, (
            f"{type(obj).__name__}: {thread_unsafe_reason(obj)}"
        )
        assert thread_unsafe_reason(obj) == ""


def test_unmarked_member():
    orb = _safe_orbit()
    ipi = geocal.Ipi(orb, _safe_camera(), 0, orb.min_time, orb.max_time)
    igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
    assert thread_safety(igc) == ThreadSafety.NOT_THREAD_SAFE
    # Its DEM and its default (empty) ground mask aren't marked yet.
    reason = thread_unsafe_reason(igc)
    assert "reached through GeoCal::IpiImageGroundConnection ->" in reason
    assert "SimpleDem" in reason or "CombinedGroundMask" in reason


def test_unmarked_class():
    # Nothing is marked yet in 8.6 group 1. When KeplerOrbit is marked
    # (group 3) this becomes the check that it is.
    orb = KeplerOrbit()
    assert thread_safety(orb) == ThreadSafety.NOT_THREAD_SAFE
    assert "KeplerOrbit" in thread_unsafe_reason(orb)
    assert thread_safety(GenericObject()) == ThreadSafety.NOT_THREAD_SAFE


def test_serial_run_count():
    assert ThreadPool.serial_run_count() >= 0

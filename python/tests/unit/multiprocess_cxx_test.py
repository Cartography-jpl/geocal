# C++ objects through multiprocessing, which pickles the arguments and the
# results. geocal uses this in production (parallel_process.py, the
# igc_collection and dem_generate pools). Phase 6 of
# claude_notes/cpp_modernization_and_library_plan.md: the nanobind pickling
# (__reduce__ with the Boost archive) in both start methods.
import multiprocessing

import pytest
from fixtures.director_golden import GoldenPythonOrbit
from fixtures.require_check import require_serialize

import geocal


def _make_igc():
    orb = geocal.KeplerOrbit()
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        100,
        100,
        2e-3,
        2e-3,
        700.0,
        geocal.FrameCoordinate(50, 50),
    )
    tm = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    tt = geocal.ConstantSpacingTimeTable(tm, tm + 1.0, 0.01)
    ipi = geocal.Ipi(orb, cam, 0, tt.min_time, tt.max_time, tt)
    return geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)


def _work(obj):
    """Something computed from obj in the worker."""
    if isinstance(obj, geocal.IpiImageGroundConnection):
        gc = obj.ground_coordinate(geocal.ImageCoordinate(10.0, 20.0))
        return round(gc.latitude, 9), round(gc.longitude, 9)
    # A time the orbit covers, where SPICE has the earth orientation
    if isinstance(obj, geocal.KeplerOrbit):
        t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    else:
        t = obj.min_time + 10.0
    return tuple(round(v, 3) for v in obj.position_cf(t).position)


def _return_object(i):
    """A C++ object made in the worker, sent back."""
    return geocal.SimpleDem(float(i))


@require_serialize
@pytest.mark.parametrize("method", ["fork", "spawn"])
def test_multiprocessing_cxx(method):
    # A C++ object, one holding others, and a python subclass of a C++
    # class (a director)
    jobs = [geocal.KeplerOrbit(), _make_igc(), GoldenPythonOrbit(2.0)]
    expect = [_work(j) for j in jobs]
    with multiprocessing.get_context(method).Pool(2) as pool:
        res = pool.map(_work, jobs)
    assert res == expect


@require_serialize
def test_multiprocessing_return():
    with multiprocessing.get_context("spawn").Pool(2) as pool:
        res = pool.map(_return_object, [1, 2])
    assert [type(r) for r in res] == [geocal.SimpleDem] * 2
    assert [r.h for r in res] == [1.0, 2.0]

"""The opt-in thread safety marking (Phase 8 step 8.6): a python subclass
of a geocal class is never thread safe, so threaded C++ algorithms given
one run serially and never call python from a worker thread."""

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


def test_unmarked_class():
    # Nothing is marked yet in 8.6 group 1. When KeplerOrbit is marked
    # (group 3) this becomes the check that it is.
    orb = KeplerOrbit()
    assert thread_safety(orb) == ThreadSafety.NOT_THREAD_SAFE
    assert "KeplerOrbit" in thread_unsafe_reason(orb)
    assert thread_safety(GenericObject()) == ThreadSafety.NOT_THREAD_SAFE


def test_serial_run_count():
    assert ThreadPool.serial_run_count() >= 0

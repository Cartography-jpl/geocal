"""Python subclass used by the golden shelves that hold a python director
object (unit_test_data/golden/python/director_python_*, see
tests/unit/golden_shelve_test.py). Those files were written with the SWIG
bindings, and later bindings (nanobind, Phase 6 of
claude_documents/cpp_modernization_and_library_plan.md) must still read
them. The class has to stay importable under this name, and its pickled
state (the attributes set in __init__) must stay readable."""

from __future__ import annotations

from geocal import KeplerOrbit, Orbit, OrbitData, Time


class GoldenPythonOrbit(Orbit):
    def __init__(self, scale: float = 1.0) -> None:
        tm = Time.time_j2000(100.0)
        super().__init__(tm, tm + 1000)
        self.korb = KeplerOrbit()
        self.scale = scale

    def orbit_data(self, T: Time) -> OrbitData:
        # Use the Kepler orbit at a scaled time, so the python state
        # (scale) matters for the result. (A TimeWithDerivative is passed
        # straight through.)
        if not isinstance(T, Time):
            return self.korb.orbit_data(T)
        return self.korb.orbit_data(self.min_time + (T - self.min_time) * self.scale)

    def desc(self) -> str:
        return f"GoldenPythonOrbit scale {self.scale}"

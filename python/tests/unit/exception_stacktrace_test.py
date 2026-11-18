"""The stack trace of a GeoCal::Exception through a python subclass (Phase 1
item 6 of claude_notes/cpp_modernization_and_library_plan.md, left for
Phase 6)."""

import os
import subprocess
import sys

_TRACE_SCRIPT = """
from geocal import KeplerOrbit, Orbit, OrbitTimeShift, Time

class Sub(Orbit):
    def __init__(self):
        tm = Time.time_j2000(100.0)
        super().__init__(tm, tm + 1000)
        self.korb = KeplerOrbit(tm, tm + 1000)
        self.trace = None

    def orbit_data(self, T):
        try:
            # Out of range, a GeoCal::Exception
            self.korb.orbit_data(self.korb.max_time + 1e6)
        except RuntimeError as e:
            self.trace = e.cpp_exception.stacktrace()
        return self.korb.orbit_data(T)

s = Sub()
# C++ (OrbitTimeShift) calls the python override
OrbitTimeShift(s, 1.0).orbit_data(s.min_time + 10)
print(s.trace)
"""


def test_stacktrace_through_python_subclass():
    """A trace taken in C++ code called from a python override of a C++
    method has the frames on both sides: where the exception was made,
    and the C++ function that called the override. Run in a subprocess:
    the first trace loads the debug information of every library in the
    process, and that shouldn't stay in the pytest worker."""
    env = os.environ | {"PYTHONPATH": os.pathsep.join(sys.path)}
    r = subprocess.run(
        [sys.executable, "-c", _TRACE_SCRIPT],
        capture_output=True,
        text=True,
        env=env,
        check=True,
    )
    lines = r.stdout.splitlines()
    assert lines[0].startswith(" 0# ")
    # A frame in the python interpreter, whatever its debug information.
    assert any("PyEval" in ln or "python" in ln for ln in lines)
    if not any("GeoCal::" in ln for ln in lines):
        # No function names (the Boost.Stacktrace fallback without
        # exported names)
        return
    assert any("KeplerOrbit::orbit_data" in ln for ln in lines)
    assert any("OrbitTimeShift::orbit_data" in ln for ln in lines)
